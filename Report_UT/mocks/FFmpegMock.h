#ifndef MOCK_FFMPEG_H
#define MOCK_FFMPEG_H

#include "gmock/gmock.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <libswresample/swresample.h>
}

// Mock Class Definition
class MockFFmpeg {
public:
    virtual ~MockFFmpeg() = default;

    // libavformat
    MOCK_METHOD(int, avformat_open_input, (AVFormatContext **ps, const char *url, const AVInputFormat *fmt, AVDictionary **options));
    MOCK_METHOD(int, avformat_find_stream_info, (AVFormatContext *ic, AVDictionary **options));
    MOCK_METHOD(void, avformat_close_input, (AVFormatContext **s));
    MOCK_METHOD(int, av_read_frame, (AVFormatContext *s, AVPacket *pkt));
    MOCK_METHOD(int, av_seek_frame, (AVFormatContext *s, int stream_index, int64_t timestamp, int flags));
    MOCK_METHOD(AVFormatContext*, avformat_alloc_context, ()); // Added for TextureService
    MOCK_METHOD(AVIOContext*, avio_alloc_context, (unsigned char *buffer, int buffer_size, int write_flag, void *opaque,
                                                   int (*read_packet)(void *opaque, uint8_t *buf, int buf_size),
                                                   int (*write_packet)(void *opaque, uint8_t *buf, int buf_size),
                                                   int64_t (*seek)(void *opaque, int64_t offset, int whence))); // Added for TextureService

    // libavcodec
    MOCK_METHOD(const AVCodec*, avcodec_find_decoder, (enum AVCodecID id));
    MOCK_METHOD(AVCodecContext*, avcodec_alloc_context3, (const AVCodec *codec));
    MOCK_METHOD(int, avcodec_parameters_to_context, (AVCodecContext *codec, const AVCodecParameters *par));
    MOCK_METHOD(int, avcodec_open2, (AVCodecContext *avctx, const AVCodec *codec, AVDictionary **options));
    MOCK_METHOD(int, avcodec_send_packet, (AVCodecContext *avctx, const AVPacket *avpkt));
    MOCK_METHOD(int, avcodec_receive_frame, (AVCodecContext *avctx, AVFrame *frame));
    MOCK_METHOD(void, avcodec_flush_buffers, (AVCodecContext *avctx));
    MOCK_METHOD(void, avcodec_free_context, (AVCodecContext **avctx));

    // libavutil
    MOCK_METHOD(AVFrame*, av_frame_alloc, ());
    MOCK_METHOD(void, av_frame_free, (AVFrame **frame));
    MOCK_METHOD(AVPacket*, av_packet_alloc, ());
    MOCK_METHOD(void, av_packet_free, (AVPacket **pkt));
    MOCK_METHOD(void, av_packet_unref, (AVPacket *pkt));
    MOCK_METHOD(void*, av_malloc, (size_t size));
    MOCK_METHOD(void, av_free, (void *ptr));
    MOCK_METHOD(int, av_image_get_buffer_size, (enum AVPixelFormat pix_fmt, int width, int height, int align));
    MOCK_METHOD(int, av_image_fill_arrays, (uint8_t *dst_data[4], int dst_linesize[4], const uint8_t *src,
                                            enum AVPixelFormat pix_fmt, int width, int height, int align));
    
    // libswscale
    MOCK_METHOD(SwsContext*, sws_getContext, (int srcW, int srcH, enum AVPixelFormat srcFormat,
                                              int dstW, int dstH, enum AVPixelFormat dstFormat,
                                              int flags, SwsFilter *srcFilter,
                                              SwsFilter *dstFilter, const double *param));
    MOCK_METHOD(void, sws_freeContext, (SwsContext *swsContext));
    MOCK_METHOD(int, sws_scale, (SwsContext *c, const uint8_t *const srcSlice[],
                                 const int srcStride[], int srcSliceY, int srcSliceH,
                                 uint8_t *const dst[], const int dstStride[]));

    // libswresample
    MOCK_METHOD(SwrContext*, swr_alloc, ());
    MOCK_METHOD(int, swr_alloc_set_opts2, (struct SwrContext **ps, const AVChannelLayout *out_ch_layout, 
                                           enum AVSampleFormat out_sample_fmt, int out_sample_rate,
                                           const AVChannelLayout *in_ch_layout, enum AVSampleFormat in_sample_fmt, 
                                           int in_sample_rate, int log_offset, void *log_ctx));
    MOCK_METHOD(int, swr_init, (struct SwrContext *s));
    MOCK_METHOD(void, swr_free, (struct SwrContext **s));
    MOCK_METHOD(int, swr_convert, (struct SwrContext *s, uint8_t **out, int out_count,
                                   const uint8_t **in, int in_count));
    MOCK_METHOD(int64_t, swr_get_delay, (struct SwrContext *s, int64_t base));
    MOCK_METHOD(int64_t, av_rescale_rnd, (int64_t a, int64_t b, int64_t c, enum AVRounding rnd));
};

extern MockFFmpeg* g_mockFFmpeg;

#endif // MOCK_FFMPEG_H
