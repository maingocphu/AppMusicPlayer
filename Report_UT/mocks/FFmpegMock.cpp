#include "FFmpegMock.h"

MockFFmpeg* g_mockFFmpeg = nullptr;

extern "C" {

// libavformat
int avformat_open_input(AVFormatContext **ps, const char *url, const AVInputFormat *fmt, AVDictionary **options) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avformat_open_input(ps, url, fmt, options);
    return -1;
}

int avformat_find_stream_info(AVFormatContext *ic, AVDictionary **options) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avformat_find_stream_info(ic, options);
    return -1;
}

void avformat_close_input(AVFormatContext **s) {
    if (g_mockFFmpeg) g_mockFFmpeg->avformat_close_input(s);
}

int av_read_frame(AVFormatContext *s, AVPacket *pkt) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_read_frame(s, pkt);
    return -1;
}

int av_seek_frame(AVFormatContext *s, int stream_index, int64_t timestamp, int flags) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_seek_frame(s, stream_index, timestamp, flags);
    return -1;
}

AVFormatContext* avformat_alloc_context(void) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avformat_alloc_context();
    return nullptr;
}

AVIOContext* avio_alloc_context(unsigned char *buffer, int buffer_size, int write_flag, void *opaque,
                                int (*read_packet)(void *opaque, uint8_t *buf, int buf_size),
                                int (*write_packet)(void *opaque, uint8_t *buf, int buf_size),
                                int64_t (*seek)(void *opaque, int64_t offset, int whence)) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avio_alloc_context(buffer, buffer_size, write_flag, opaque, read_packet, write_packet, seek);
    return nullptr;
}

// libavcodec
const AVCodec* avcodec_find_decoder(enum AVCodecID id) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_find_decoder(id);
    return nullptr;
}

AVCodecContext* avcodec_alloc_context3(const AVCodec *codec) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_alloc_context3(codec);
    return nullptr;
}

int avcodec_parameters_to_context(AVCodecContext *codec, const AVCodecParameters *par) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_parameters_to_context(codec, par);
    return -1;
}

int avcodec_open2(AVCodecContext *avctx, const AVCodec *codec, AVDictionary **options) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_open2(avctx, codec, options);
    return -1;
}

int avcodec_send_packet(AVCodecContext *avctx, const AVPacket *avpkt) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_send_packet(avctx, avpkt);
    return -1;
}

int avcodec_receive_frame(AVCodecContext *avctx, AVFrame *frame) {
    if (g_mockFFmpeg) return g_mockFFmpeg->avcodec_receive_frame(avctx, frame);
    return -1;
}

void avcodec_flush_buffers(AVCodecContext *avctx) {
    if (g_mockFFmpeg) g_mockFFmpeg->avcodec_flush_buffers(avctx);
}

void avcodec_free_context(AVCodecContext **avctx) {
    if (g_mockFFmpeg) g_mockFFmpeg->avcodec_free_context(avctx);
}

// libavutil
AVFrame* av_frame_alloc(void) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_frame_alloc();
    return nullptr;
}

void av_frame_free(AVFrame **frame) {
    if (g_mockFFmpeg) g_mockFFmpeg->av_frame_free(frame);
}

AVPacket* av_packet_alloc(void) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_packet_alloc();
    return nullptr;
}

void av_packet_free(AVPacket **pkt) {
    if (g_mockFFmpeg) g_mockFFmpeg->av_packet_free(pkt);
}

void av_packet_unref(AVPacket *pkt) {
    if (g_mockFFmpeg) g_mockFFmpeg->av_packet_unref(pkt);
}

void* av_malloc(size_t size) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_malloc(size);
    return nullptr;
}

void av_free(void *ptr) {
    if (g_mockFFmpeg) g_mockFFmpeg->av_free(ptr);
}

int av_image_get_buffer_size(enum AVPixelFormat pix_fmt, int width, int height, int align) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_image_get_buffer_size(pix_fmt, width, height, align);
    return 0;
}

int av_image_fill_arrays(uint8_t *dst_data[4], int dst_linesize[4], const uint8_t *src,
                               enum AVPixelFormat pix_fmt, int width, int height, int align) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_image_fill_arrays(dst_data, dst_linesize, src, pix_fmt, width, height, align);
    return 0;
}

// libswscale
SwsContext* sws_getContext(int srcW, int srcH, enum AVPixelFormat srcFormat,
                                 int dstW, int dstH, enum AVPixelFormat dstFormat,
                                 int flags, SwsFilter *srcFilter,
                                 SwsFilter *dstFilter, const double *param) {
    if (g_mockFFmpeg) return g_mockFFmpeg->sws_getContext(srcW, srcH, srcFormat, dstW, dstH, dstFormat, flags, srcFilter, dstFilter, param);
    return nullptr;
}

void sws_freeContext(SwsContext *swsContext) {
    if (g_mockFFmpeg) g_mockFFmpeg->sws_freeContext(swsContext);
}

int sws_scale(SwsContext *c, const uint8_t *const srcSlice[],
              const int srcStride[], int srcSliceY, int srcSliceH,
              uint8_t *const dst[], const int dstStride[]) {
    if (g_mockFFmpeg) return g_mockFFmpeg->sws_scale(c, srcSlice, srcStride, srcSliceY, srcSliceH, dst, dstStride);
    return 0;
}

// libswresample
SwrContext* swr_alloc(void) {
    if (g_mockFFmpeg) return g_mockFFmpeg->swr_alloc();
    return nullptr;
}

int swr_alloc_set_opts2(struct SwrContext **ps, const AVChannelLayout *out_ch_layout, 
                        enum AVSampleFormat out_sample_fmt, int out_sample_rate,
                        const AVChannelLayout *in_ch_layout, enum AVSampleFormat in_sample_fmt, 
                        int in_sample_rate, int log_offset, void *log_ctx) {
    if (g_mockFFmpeg) return g_mockFFmpeg->swr_alloc_set_opts2(ps, out_ch_layout, out_sample_fmt, out_sample_rate, in_ch_layout, in_sample_fmt, in_sample_rate, log_offset, log_ctx);
    return -1;
}

int swr_init(struct SwrContext *s) {
    if (g_mockFFmpeg) return g_mockFFmpeg->swr_init(s);
    return -1;
}

void swr_free(struct SwrContext **s) {
    if (g_mockFFmpeg) g_mockFFmpeg->swr_free(s);
}

int swr_convert(struct SwrContext *s, uint8_t **out, int out_count,
                         const uint8_t **in, int in_count) {
    if (g_mockFFmpeg) return g_mockFFmpeg->swr_convert(s, out, out_count, in, in_count);
    return 0;
}

int64_t swr_get_delay(struct SwrContext *s, int64_t base) {
    if (g_mockFFmpeg) return g_mockFFmpeg->swr_get_delay(s, base);
    return 0;
}

int64_t av_rescale_rnd(int64_t a, int64_t b, int64_t c, enum AVRounding rnd) {
    if (g_mockFFmpeg) return g_mockFFmpeg->av_rescale_rnd(a, b, c, rnd);
    return 0;
}

} // extern "C"
