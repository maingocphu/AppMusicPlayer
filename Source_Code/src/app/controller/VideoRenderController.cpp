#include "include/app/controller/VideoRenderController.h"
#include "include/utils/Logger.h"
#include <iostream>
#include <chrono>
#include <cstring>

namespace App {

VideoRenderController::VideoRenderController(std::shared_ptr<PlaybackController> playbackController)
    : playbackController_(playbackController)
    , decoder_(std::make_unique<Service::VideoDecoder>()) {
}

VideoRenderController::~VideoRenderController() {
    stopVideo();
}

void VideoRenderController::initAudio() {
    if (audioDevice_ != 0) {
        closeAudio();
    }
    
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 4096;
    want.callback = audioCallback;
    want.userdata = this;
    
    audioDevice_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (audioDevice_ == 0) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            std::string("VideoRenderController: Failed to open audio: ") + SDL_GetError());
    } else {
        SDL_PauseAudioDevice(audioDevice_, 0);
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "VideoRenderController: Audio device opened: " + std::to_string(have.freq) + "Hz, " 
            + std::to_string((int)have.channels) + " channels");
    }
}

void VideoRenderController::closeAudio() {
    if (audioDevice_ != 0) {
        SDL_CloseAudioDevice(audioDevice_);
        audioDevice_ = 0;
    }
    
    std::lock_guard<std::mutex> lock(audioMutex_);
    while (!audioBuffer_.empty()) audioBuffer_.pop();
}

void VideoRenderController::audioCallback(void* userdata, Uint8* stream, int len) {
    VideoRenderController* self = static_cast<VideoRenderController*>(userdata);
    
    std::lock_guard<std::mutex> lock(self->audioMutex_);
    
    // Get volume from PlaybackController (0-100) and convert to 0.0-1.0
    float volume = static_cast<float>(self->getVolume()) / 100.0f;
    
    int filled = 0;
    while (filled < len && !self->audioBuffer_.empty()) {
        Service::AudioFrame& frame = self->audioBuffer_.front();
        int remaining = frame.data.size();
        int toCopy = std::min(remaining, len - filled);
        
        // Copy and apply volume
        int16_t* src = reinterpret_cast<int16_t*>(frame.data.data());
        int16_t* dst = reinterpret_cast<int16_t*>(stream + filled);
        int samples = toCopy / 2;
        
        for (int i = 0; i < samples; i++) {
            dst[i] = static_cast<int16_t>(src[i] * volume);
        }
        
        filled += toCopy;
        
        if (toCopy >= remaining) {
            self->audioBuffer_.pop();
        } else {
            frame.data.erase(frame.data.begin(), frame.data.begin() + toCopy);
        }
    }
    
    // Fill remaining with silence
    if (filled < len) {
        memset(stream + filled, 0, len - filled);
    }
}

/**
 * @brief Play a video file.
 * 
 * initializes video decoder, opens audio device (if track exists),
 * and starts the playback loop thread.
 * 
 * @param song Media file to play.
 */
void VideoRenderController::playVideo(const Core::FileDTO& song) {
    stopVideo();

    if (!decoder_->open(song.filePath)) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "VideoRenderController: Failed to open video: " + song.filePath);
        return;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "VideoRenderController: Playing video: " + song.filePath);

    // Initialize audio if video has audio track
    if (decoder_->hasAudio()) {
        initAudio();
    }

    stopRequested_ = false;
    seekRequested_ = false;
    currentPosition_ = 0.0;
    isPlaying_ = true;
    isPaused_ = false;

    playbackThread_ = std::thread(&VideoRenderController::playbackLoop, this);
}

void VideoRenderController::stopVideo() {
    stopRequested_ = true;
    isPlaying_ = false;
    isPaused_ = false;

    if (playbackThread_.joinable()) {
        playbackThread_.join();
    }

    closeAudio();
    decoder_->close();
    currentPosition_ = 0.0;
}

void VideoRenderController::pauseVideo() {
    isPaused_ = true;
    if (audioDevice_ != 0) {
        SDL_PauseAudioDevice(audioDevice_, 1);
    }
}

void VideoRenderController::resumeVideo() {
    isPaused_ = false;
    if (audioDevice_ != 0) {
        SDL_PauseAudioDevice(audioDevice_, 0);
    }
}

void VideoRenderController::seek(double seconds) {
    if (decoder_ && decoder_->isOpen()) {
        seekTarget_ = seconds;
        seekRequested_ = true;
        
        // Clear audio buffer on seek
        {
            std::lock_guard<std::mutex> lock(audioMutex_);
            while (!audioBuffer_.empty()) audioBuffer_.pop();
        }
    }
}

double VideoRenderController::getCurrentPosition() const {
    return currentPosition_.load();
}

void VideoRenderController::setVolume(int percent) {
    if (playbackController_) {
        playbackController_->setVolume(percent);
    }
}

int VideoRenderController::getVolume() const {
    if (playbackController_) {
        return playbackController_->getState().getVolumePercent();
    }
    return 100;
}

bool VideoRenderController::isPlaying() const {
    return isPlaying_;
}

bool VideoRenderController::isPaused() const {
    return isPaused_;
}

int VideoRenderController::getVideoWidth() const {
    return decoder_->getWidth();
}

int VideoRenderController::getVideoHeight() const {
    return decoder_->getHeight();
}

double VideoRenderController::getDuration() const {
    return decoder_->getDuration();
}

void VideoRenderController::setOnFrameReady(FrameCallback callback) {
    onFrameReady_ = std::move(callback);
}

bool VideoRenderController::getLatestFrame(Core::VideoFrameData& frame) {
    std::lock_guard<std::mutex> lock(frameMutex_);
    if (latestFrame_.width > 0 && latestFrame_.height > 0) {
        frame = latestFrame_; // Core::VideoFrameData copy
        return true;
    }
    return false;
}

void VideoRenderController::playbackLoop() {
    double frameRate = decoder_->getFrameRate();
    if (frameRate <= 0) frameRate = 30.0;
    
    auto frameDuration = std::chrono::microseconds(static_cast<int64_t>(1000000.0 / frameRate));
    
    Service::VideoFrame frame;

    while (!stopRequested_ && decoder_->isOpen()) {
        // Handle seek request
        if (seekRequested_.load()) {
            double target = seekTarget_.load();
            decoder_->seek(target);
            seekRequested_ = false;
            currentPosition_ = target;
        }
        
        if (isPaused_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        auto frameStart = std::chrono::high_resolution_clock::now();

        if (decoder_->getNextFrame(frame)) {
            // Update position
            currentPosition_ = frame.pts;
            
            // Store the latest frame
            Core::VideoFrameData coreFrame;
            coreFrame.width = frame.width;
            coreFrame.height = frame.height;
            coreFrame.pts = frame.pts;
            coreFrame.data = frame.data; // Copy data

            {
                std::lock_guard<std::mutex> lock(frameMutex_);
                latestFrame_ = coreFrame;
            }

            // Get any audio frames and buffer them
            if (decoder_->hasAudio()) {
                Service::AudioFrame audioFrame;
                while (decoder_->getNextAudioFrame(audioFrame)) {
                    std::lock_guard<std::mutex> lock(audioMutex_);
                    audioBuffer_.push(std::move(audioFrame));
                }
            }

            // Notify callback
            if (onFrameReady_) {
                onFrameReady_(coreFrame);
            }

            // Frame timing
            auto frameEnd = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(frameEnd - frameStart);
            
            if (elapsed < frameDuration) {
                std::this_thread::sleep_for(frameDuration - elapsed);
            }
        } else {
            Logger::getInstance().log(Logger::Level::DEBUG, "VideoRenderController: Video playback finished");
            break;
        }
    }

    isPlaying_ = false;
}

} // namespace App
