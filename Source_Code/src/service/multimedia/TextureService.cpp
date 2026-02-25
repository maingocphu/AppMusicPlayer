#include "include/service/multimedia/TextureService.h"
#include "include/utils/Logger.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
}

#include <GL/gl.h>
#include <vector>

namespace Service {

// Helper struct for memory reading
struct BufferData {
    const uint8_t* ptr;
    size_t size;
};

// Helper read function for AVIO
/**
 * @brief Custom read callback for FFmpeg AVIOContext.
 * Reads data from a memory buffer instead of a file.
 */
static int read_packet(void* opaque, uint8_t* buf, int buf_size) {
    BufferData* bd = (BufferData*)opaque;
    int len = buf_size;
    if (bd->size < (size_t)len)
        len = bd->size;
    if (len == 0)
        return AVERROR_EOF;
    
    memcpy(buf, bd->ptr, len);
    bd->ptr += len;
    bd->size -= len;
    return len;
}

TextureService::TextureService() {
    Logger::getInstance().log(Logger::Level::INFO, "TextureService created");
}

TextureService::~TextureService() {
    shutdown();
    Logger::getInstance().log(Logger::Level::INFO, "TextureService destroyed");
}

bool TextureService::initialize() {
    Logger::getInstance().log(Logger::Level::INFO, "TextureService initialized");
    return true;
}

void TextureService::shutdown() {
    // Cleanup if needed
}

/**
 * @brief Create an OpenGL texture from raw image data.
 * 
 * Uses FFmpeg to decode the image data (PNG, JPG, etc.) into an RGBA frame,
 * then uploads it to the GPU as an OpenGL texture.
 * 
 * @param data Pointer to the raw image data.
 * @param size Size of the data in bytes.
 * @return OpenGL texture ID (0 on failure).
 */
unsigned int TextureService::createTextureFromData(const uint8_t* data, size_t size) {
    if (!data || size == 0) return 0;

    // 1. Setup AVIOContext for memory reading
    BufferData bd = {data, size};
    
    // Allocate buffer for AVIO
    const int avio_ctx_buffer_size = 4096;
    uint8_t* avio_ctx_buffer = (uint8_t*)av_malloc(avio_ctx_buffer_size);
    if (!avio_ctx_buffer) return 0;

    AVIOContext* avio_ctx = avio_alloc_context(
        avio_ctx_buffer, avio_ctx_buffer_size,
        0, &bd, &read_packet, nullptr, nullptr
    );
    
    if (!avio_ctx) {
        av_free(avio_ctx_buffer);
        return 0;
    }

    // 2. Open Format Context
    AVFormatContext* fmt_ctx = avformat_alloc_context();
    fmt_ctx->pb = avio_ctx;
    
    if (avformat_open_input(&fmt_ctx, nullptr, nullptr, nullptr) < 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "TextureService: Failed to open image input");
        av_free(avio_ctx->buffer);
        av_free(avio_ctx);
        return 0;
    }

    if (avformat_find_stream_info(fmt_ctx, nullptr) < 0) {
        avformat_close_input(&fmt_ctx);
        av_free(avio_ctx->buffer);
        av_free(avio_ctx);
        return 0;
    }

    // 3. Find Codes
    int stream_idx = -1;
    for (unsigned int i = 0; i < fmt_ctx->nb_streams; i++) {
        if (fmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            stream_idx = i;
            break;
        }
    }

    if (stream_idx == -1) {
        avformat_close_input(&fmt_ctx);
        av_free(avio_ctx->buffer);
        av_free(avio_ctx);
        return 0;
    }

    AVCodecParameters* codecpar = fmt_ctx->streams[stream_idx]->codecpar;
    const AVCodec* codec = avcodec_find_decoder(codecpar->codec_id);
    AVCodecContext* codec_ctx = avcodec_alloc_context3(codec);
    
    avcodec_parameters_to_context(codec_ctx, codecpar);
    
    if (avcodec_open2(codec_ctx, codec, nullptr) < 0) {
        avcodec_free_context(&codec_ctx);
        avformat_close_input(&fmt_ctx);
        av_free(avio_ctx->buffer);
        av_free(avio_ctx);
        return 0;
    }

    // 4. Decode
    AVFrame* frame = av_frame_alloc();
    AVFrame* frameRGB = av_frame_alloc();
    AVPacket* packet = av_packet_alloc();
    GLuint textureId = 0;

    while (av_read_frame(fmt_ctx, packet) >= 0) {
        if (packet->stream_index == stream_idx) {
            if (avcodec_send_packet(codec_ctx, packet) == 0) {
                if (avcodec_receive_frame(codec_ctx, frame) == 0) {
                    // Got frame!
                    
                    // 5. Convert to RGBA
                    int width = frame->width;
                    int height = frame->height;
                    
                    int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGBA, width, height, 1);
                    uint8_t* buffer = (uint8_t*)av_malloc(numBytes);
                    
                    av_image_fill_arrays(frameRGB->data, frameRGB->linesize, buffer,
                                         AV_PIX_FMT_RGBA, width, height, 1);
                    
                    SwsContext* sws_ctx = sws_getContext(
                        width, height, codec_ctx->pix_fmt,
                        width, height, AV_PIX_FMT_RGBA,
                        SWS_BILINEAR, nullptr, nullptr, nullptr
                    );
                    
                    sws_scale(sws_ctx, frame->data, frame->linesize, 0, height,
                              frameRGB->data, frameRGB->linesize);

                    // 6. OpenGL Upload
                    glGenTextures(1, &textureId);
                    glBindTexture(GL_TEXTURE_2D, textureId);
                    
                    // Setup filtering
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                    
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, 
                                 GL_RGBA, GL_UNSIGNED_BYTE, frameRGB->data[0]);

                    // Cleanup convert
                    sws_freeContext(sws_ctx);
                    av_free(buffer);
                    break; // Only one frame needed
                }
            }
        }
        av_packet_unref(packet);
    }

    // 7. Cleanup
    av_packet_free(&packet);
    av_frame_free(&frameRGB);
    av_frame_free(&frame);
    avcodec_free_context(&codec_ctx);
    avformat_close_input(&fmt_ctx);
    if (avio_ctx) {
        av_free(avio_ctx->buffer);
        av_free(avio_ctx);
    }

    if (textureId != 0) {
       Logger::getInstance().log(Logger::Level::DEBUG, "TextureService: Loaded texture ID " + std::to_string(textureId));
    } else {
       Logger::getInstance().log(Logger::Level::WARNING, "TextureService: Failed to decode image.");
    }

    return textureId;
}

} // namespace Service
