#ifndef VIDEO_DECODER_H
#define VIDEO_DECODER_H

#include <string>
#include <vector>
#include <memory>
#include <atomic>
#include <mutex>
#include <queue>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
}

// =============================================================================
// RAII Deleters for FFmpeg Resources
// =============================================================================

struct AVFormatContextDeleter {
    void operator()(AVFormatContext* ctx) const {
        if (ctx) avformat_close_input(&ctx);
    }
};

struct AVCodecContextDeleter {
    void operator()(AVCodecContext* ctx) const {
        if (ctx) avcodec_free_context(&ctx);
    }
};

struct AVFrameDeleter {
    void operator()(AVFrame* frame) const {
        if (frame) av_frame_free(&frame);
    }
};

struct AVPacketDeleter {
    void operator()(AVPacket* pkt) const {
        if (pkt) av_packet_free(&pkt);
    }
};

struct SwsContextDeleter {
    void operator()(SwsContext* ctx) const {
        if (ctx) sws_freeContext(ctx);
    }
};

struct SwrContextDeleter {
    void operator()(SwrContext* ctx) const {
        if (ctx) swr_free(&ctx);
    }
};

struct AVBufferDeleter {
    void operator()(uint8_t* buf) const {
        if (buf) av_free(buf);
    }
};

// Type aliases for RAII pointers
using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;
using AVCodecContextPtr = std::unique_ptr<AVCodecContext, AVCodecContextDeleter>;
using AVFramePtr = std::unique_ptr<AVFrame, AVFrameDeleter>;
using AVPacketPtr = std::unique_ptr<AVPacket, AVPacketDeleter>;
using SwsContextPtr = std::unique_ptr<SwsContext, SwsContextDeleter>;
using SwrContextPtr = std::unique_ptr<SwrContext, SwrContextDeleter>;
using AVBufferPtr = std::unique_ptr<uint8_t, AVBufferDeleter>;

namespace Service {

/**
 * @brief Video frame data in RGB format for OpenGL rendering
 */
struct VideoFrame {
    std::vector<uint8_t> data;
    int width = 0;
    int height = 0;
    double pts = 0.0; // Presentation timestamp in seconds
};

/**
 * @brief Audio frame data for playback
 */
struct AudioFrame {
    std::vector<uint8_t> data;
    int sampleRate = 44100;
    int channels = 2;
    int samples = 0;
    double pts = 0.0;
};

/**
 * @brief Video decoder using FFmpeg with audio support
 */
class VideoDecoder {
public:
    VideoDecoder();
    ~VideoDecoder();

    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    bool open(const std::string& filePath);
    void close();
    bool isOpen() const;

    bool getNextFrame(VideoFrame& frame);
    bool getNextAudioFrame(AudioFrame& audioFrame);
    bool hasAudio() const;

    int getWidth() const;
    int getHeight() const;
    double getDuration() const;
    double getFrameRate() const;
    bool seek(double seconds);

    // Audio info
    int getAudioSampleRate() const;
    int getAudioChannels() const;

private:
    AVFormatContextPtr formatContext_;
    
    // Video
    AVCodecContextPtr videoCodecContext_;
    SwsContextPtr swsContext_;
    AVFramePtr videoFrame_;
    AVFramePtr frameRGB_;
    AVBufferPtr rgbBuffer_;
    int videoStreamIndex_ = -1;
    
    // Audio
    AVCodecContextPtr audioCodecContext_;
    SwrContextPtr swrContext_;
    AVFramePtr audioFrame_;
    int audioStreamIndex_ = -1;
    int audioSampleRate_ = 44100;
    int audioChannels_ = 2;
    
    AVPacketPtr packet_;

    int width_ = 0;
    int height_ = 0;
    double duration_ = 0.0;
    double frameRate_ = 0.0;
    double videoTimeBase_ = 0.0;
    double audioTimeBase_ = 0.0;

    std::atomic<bool> isOpen_{false};
    mutable std::mutex mutex_;
    
    // Audio frame queue for buffering
    std::queue<AudioFrame> audioQueue_;
    std::mutex audioQueueMutex_;
};

} // namespace Service

#endif // VIDEO_DECODER_H

