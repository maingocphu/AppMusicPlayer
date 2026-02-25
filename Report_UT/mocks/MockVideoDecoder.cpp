#include "service/multimedia/VideoDecoder.h"
#include "MockLinkSeam.h"

// Global pointer definition
Service::MockVideoDecoderImpl* g_dummyVideoDecoderMock = nullptr;

namespace Service {

VideoDecoder::VideoDecoder() {}
VideoDecoder::~VideoDecoder() {}

bool VideoDecoder::open(const std::string& filePath) {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->open(filePath);
    return false;
}

void VideoDecoder::close() {
    if (g_dummyVideoDecoderMock) g_dummyVideoDecoderMock->close();
}

bool VideoDecoder::isOpen() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->isOpen();
    return false;
}

bool VideoDecoder::getNextFrame(VideoFrame& frame) {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getNextFrame(frame);
    return false;
}

bool VideoDecoder::getNextAudioFrame(AudioFrame& audioFrame) {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getNextAudioFrame(audioFrame);
    return false;
}

bool VideoDecoder::hasAudio() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->hasAudio();
    return false;
}

int VideoDecoder::getWidth() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getWidth();
    return 0;
}

int VideoDecoder::getHeight() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getHeight();
    return 0;
}

double VideoDecoder::getDuration() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getDuration();
    return 0.0;
}

double VideoDecoder::getFrameRate() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getFrameRate();
    return 0.0;
}

bool VideoDecoder::seek(double seconds) {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->seek(seconds);
    return false;
}

int VideoDecoder::getAudioSampleRate() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getAudioSampleRate();
    return 44100;
}

int VideoDecoder::getAudioChannels() const {
    if (g_dummyVideoDecoderMock) return g_dummyVideoDecoderMock->getAudioChannels();
    return 2;
}

} // namespace Service
