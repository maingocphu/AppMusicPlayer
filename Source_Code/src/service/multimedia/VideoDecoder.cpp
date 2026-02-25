#include "include/service/multimedia/VideoDecoder.h"
#include "include/utils/Logger.h"
#include <iostream>

namespace Service {

VideoDecoder::VideoDecoder() {
}

VideoDecoder::~VideoDecoder() {
    close();
}

/**
 * @brief Open a video file for decoding.
 * 
 * Initializes FFmpeg context, finds video and audio streams,
 * and sets up decoders and software scalers/resamplers.
 * 
 * @param filePath Path to the video file.
 * @return true if opened successfully.
 */
bool VideoDecoder::open(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (isOpen_) {
        close();
    }

    // Open input file
    AVFormatContext* rawFormatCtx = nullptr;
    if (avformat_open_input(&rawFormatCtx, filePath.c_str(), nullptr, nullptr) != 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: Failed to open file: " + filePath);
        return false;
    }
    formatContext_.reset(rawFormatCtx);

    if (avformat_find_stream_info(formatContext_.get(), nullptr) < 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: Failed to find stream info");
        formatContext_.reset();
        return false;
    }

    // Find video and audio streams
    videoStreamIndex_ = -1;
    audioStreamIndex_ = -1;
    
    for (unsigned int i = 0; i < formatContext_->nb_streams; i++) {
        if (formatContext_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && videoStreamIndex_ < 0) {
            videoStreamIndex_ = i;
        }
        if (formatContext_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && audioStreamIndex_ < 0) {
            audioStreamIndex_ = i;
        }
    }

    if (videoStreamIndex_ == -1) {
        Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: No video stream found");
        formatContext_.reset();
        return false;
    }

    // Setup video decoder
    AVStream* videoStream = formatContext_->streams[videoStreamIndex_];
    const AVCodec* videoCodec = avcodec_find_decoder(videoStream->codecpar->codec_id);
    if (!videoCodec) {
        Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: Unsupported video codec");
        formatContext_.reset();
        return false;
    }

    videoCodecContext_.reset(avcodec_alloc_context3(videoCodec));
    avcodec_parameters_to_context(videoCodecContext_.get(), videoStream->codecpar);
    
    if (avcodec_open2(videoCodecContext_.get(), videoCodec, nullptr) < 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: Failed to open video codec");
        close();
        return false;
    }

    width_ = videoCodecContext_->width;
    height_ = videoCodecContext_->height;
    videoTimeBase_ = av_q2d(videoStream->time_base);
    
    if (videoStream->avg_frame_rate.den != 0) {
        frameRate_ = av_q2d(videoStream->avg_frame_rate);
    } else {
        frameRate_ = 30.0;
    }

    if (formatContext_->duration != AV_NOPTS_VALUE) {
        duration_ = formatContext_->duration / (double)AV_TIME_BASE;
    }

    // Setup video frames
    videoFrame_.reset(av_frame_alloc());
    frameRGB_.reset(av_frame_alloc());
    
    int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24, width_, height_, 1);
    rgbBuffer_.reset((uint8_t*)av_malloc(numBytes));
    av_image_fill_arrays(frameRGB_->data, frameRGB_->linesize, rgbBuffer_.get(),
                         AV_PIX_FMT_RGB24, width_, height_, 1);

    swsContext_.reset(sws_getContext(
        width_, height_, videoCodecContext_->pix_fmt,
        width_, height_, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, nullptr, nullptr, nullptr
    ));

    // Setup audio decoder if audio stream exists
    if (audioStreamIndex_ >= 0) {
        AVStream* audioStream = formatContext_->streams[audioStreamIndex_];
        const AVCodec* audioCodec = avcodec_find_decoder(audioStream->codecpar->codec_id);
        
        if (audioCodec) {
            audioCodecContext_.reset(avcodec_alloc_context3(audioCodec));
            avcodec_parameters_to_context(audioCodecContext_.get(), audioStream->codecpar);
            
            if (avcodec_open2(audioCodecContext_.get(), audioCodec, nullptr) == 0) {
                audioFrame_.reset(av_frame_alloc());
                audioTimeBase_ = av_q2d(audioStream->time_base);
                
                // Get audio parameters
                audioSampleRate_ = audioCodecContext_->sample_rate;
                audioChannels_ = audioCodecContext_->ch_layout.nb_channels;
                if (audioChannels_ == 0) audioChannels_ = 2;
                
                // Setup resampler to convert to S16 stereo
                SwrContext* rawSwrCtx = swr_alloc();
                AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
                AVChannelLayout inLayout = audioCodecContext_->ch_layout;
                
                swr_alloc_set_opts2(&rawSwrCtx,
                    &outLayout, AV_SAMPLE_FMT_S16, 44100,
                    &inLayout, audioCodecContext_->sample_fmt, audioCodecContext_->sample_rate,
                    0, nullptr);
                
                if (swr_init(rawSwrCtx) < 0) {
                    Logger::getInstance().log(Logger::Level::ERROR, "VideoDecoder: Failed to init swresample");
                    swr_free(&rawSwrCtx);
                } else {
                    swrContext_.reset(rawSwrCtx);
                }
                
                audioSampleRate_ = 44100;
                audioChannels_ = 2;
                
                Logger::getInstance().log(Logger::Level::DEBUG, 
                    "VideoDecoder: Audio stream found: " + std::to_string(audioSampleRate_) + "Hz, " 
                    + std::to_string(audioChannels_) + " channels");
            }
        }
    }

    packet_.reset(av_packet_alloc());
    isOpen_ = true;
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "VideoDecoder: Opened: " + filePath + " (" + std::to_string(width_) + "x" 
        + std::to_string(height_) + ", " + std::to_string(static_cast<int>(frameRate_)) + " fps)");
    
    return true;
}

void VideoDecoder::close() {
    isOpen_ = false;

    // RAII: Just reset smart pointers, they handle cleanup automatically
    swsContext_.reset();
    swrContext_.reset();
    rgbBuffer_.reset();
    packet_.reset();
    frameRGB_.reset();
    videoFrame_.reset();
    audioFrame_.reset();
    videoCodecContext_.reset();
    audioCodecContext_.reset();
    formatContext_.reset();

    videoStreamIndex_ = -1;
    audioStreamIndex_ = -1;
    
    // Clear audio queue
    std::lock_guard<std::mutex> lock(audioQueueMutex_);
    while (!audioQueue_.empty()) audioQueue_.pop();
}

bool VideoDecoder::isOpen() const {
    return isOpen_;
}

bool VideoDecoder::hasAudio() const {
    return audioStreamIndex_ >= 0 && audioCodecContext_ != nullptr;
}

bool VideoDecoder::getNextFrame(VideoFrame& outFrame) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!isOpen_) return false;

    while (av_read_frame(formatContext_.get(), packet_.get()) >= 0) {
        if (packet_->stream_index == videoStreamIndex_) {
            int ret = avcodec_send_packet(videoCodecContext_.get(), packet_.get());
            if (ret >= 0) {
                ret = avcodec_receive_frame(videoCodecContext_.get(), videoFrame_.get());
                if (ret == 0) {
                    sws_scale(swsContext_.get(), videoFrame_->data, videoFrame_->linesize, 0, height_,
                              frameRGB_->data, frameRGB_->linesize);

                    int dataSize = width_ * height_ * 3;
                    outFrame.data.resize(dataSize);
                    memcpy(outFrame.data.data(), rgbBuffer_.get(), dataSize);
                    outFrame.width = width_;
                    outFrame.height = height_;
                    
                    if (videoFrame_->pts != AV_NOPTS_VALUE) {
                        outFrame.pts = videoFrame_->pts * videoTimeBase_;
                    }

                    av_packet_unref(packet_.get());
                    return true;
                }
            }
        } else if (packet_->stream_index == audioStreamIndex_ && audioCodecContext_) {
            // Decode audio and queue it
            int ret = avcodec_send_packet(audioCodecContext_.get(), packet_.get());
            if (ret >= 0) {
                while (avcodec_receive_frame(audioCodecContext_.get(), audioFrame_.get()) == 0) {
                    if (swrContext_) {
                        int outSamples = av_rescale_rnd(
                            swr_get_delay(swrContext_.get(), audioCodecContext_->sample_rate) + audioFrame_->nb_samples,
                            44100, audioCodecContext_->sample_rate, AV_ROUND_UP);
                        
                        int bufferSize = outSamples * audioChannels_ * 2; // S16 = 2 bytes
                        AudioFrame af;
                        af.data.resize(bufferSize);
                        
                        uint8_t* outBuffer = af.data.data();
                        int samplesOut = swr_convert(swrContext_.get(), &outBuffer, outSamples,
                            (const uint8_t**)audioFrame_->data, audioFrame_->nb_samples);
                        
                        if (samplesOut > 0) {
                            af.data.resize(samplesOut * audioChannels_ * 2);
                            af.sampleRate = 44100;
                            af.channels = audioChannels_;
                            af.samples = samplesOut;
                            if (audioFrame_->pts != AV_NOPTS_VALUE) {
                                af.pts = audioFrame_->pts * audioTimeBase_;
                            }
                            
                            std::lock_guard<std::mutex> qlock(audioQueueMutex_);
                            audioQueue_.push(std::move(af));
                        }
                    }
                }
            }
        }
        av_packet_unref(packet_.get());
    }

    return false;
}

bool VideoDecoder::getNextAudioFrame(AudioFrame& audioFrame) {
    std::lock_guard<std::mutex> lock(audioQueueMutex_);
    if (audioQueue_.empty()) return false;
    
    audioFrame = std::move(audioQueue_.front());
    audioQueue_.pop();
    return true;
}

int VideoDecoder::getWidth() const { return width_; }
int VideoDecoder::getHeight() const { return height_; }
double VideoDecoder::getDuration() const { return duration_; }
double VideoDecoder::getFrameRate() const { return frameRate_; }
int VideoDecoder::getAudioSampleRate() const { return audioSampleRate_; }
int VideoDecoder::getAudioChannels() const { return audioChannels_; }

bool VideoDecoder::seek(double seconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!isOpen_ || !formatContext_) return false;

    int64_t timestamp = static_cast<int64_t>(seconds * AV_TIME_BASE);
    if (av_seek_frame(formatContext_.get(), -1, timestamp, AVSEEK_FLAG_BACKWARD) < 0) {
        return false;
    }

    if (videoCodecContext_) avcodec_flush_buffers(videoCodecContext_.get());
    if (audioCodecContext_) avcodec_flush_buffers(audioCodecContext_.get());
    
    std::lock_guard<std::mutex> qlock(audioQueueMutex_);
    while (!audioQueue_.empty()) audioQueue_.pop();
    
    return true;
}

} // namespace Service
