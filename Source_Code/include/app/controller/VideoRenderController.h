#ifndef VIDEO_RENDER_CONTROLLER_H
#define VIDEO_RENDER_CONTROLLER_H

#include <memory>
#include <thread>
#include <atomic>
#include <functional>
#include <queue>
#include <SDL.h>
#include "app/controller/playback/PlaybackController.h"
#include "service/multimedia/VideoDecoder.h"
#include "core/IVideoDecoder.h"
#include "core/Types.h"

namespace App {

/**
 * @brief Controller for video playback with synchronized audio.
 *
 * Manages video decoding, frame delivery, and audio output via SDL.
 * Volume is synchronized with PlaybackController's volume state.
 */
class VideoRenderController {
public:
    using FrameCallback = std::function<void(const Core::VideoFrameData&)>;

    /**
     * @brief Constructor.
     * @param playbackController Shared playback controller for volume sync.
     */
    VideoRenderController(std::shared_ptr<PlaybackController> playbackController);
    ~VideoRenderController();

    // Playback control
    void playVideo(const Core::FileDTO& song);
    void stopVideo();
    void pauseVideo();
    void resumeVideo();
    
    // Seeking
    void seek(double seconds);
    double getCurrentPosition() const;

    // Volume (proxied through PlaybackController, 0–100)
    int getVolume() const;
    void setVolume(int percent);

    // State queries
    bool isPlaying() const;
    bool isPaused() const;

    // Video info
    int getVideoWidth() const;
    int getVideoHeight() const;
    double getDuration() const;

    /**
     * @brief Register a callback invoked when a new decoded frame is ready.
     * @param callback The frame callback function.
     */
    void setOnFrameReady(FrameCallback callback);

    /**
     * @brief Retrieve the most recently decoded video frame.
     * @param frame Output frame data.
     * @return true if a new frame was available.
     */
    bool getLatestFrame(Core::VideoFrameData& frame);

private:
    std::shared_ptr<PlaybackController> playbackController_;
    std::unique_ptr<Service::VideoDecoder> decoder_;
    
    std::thread playbackThread_;
    std::atomic<bool> isPlaying_{false};
    std::atomic<bool> isPaused_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> seekRequested_{false};
    std::atomic<double> seekTarget_{0.0};
    std::atomic<double> currentPosition_{0.0};

    FrameCallback onFrameReady_;
    Core::VideoFrameData latestFrame_;
    std::mutex frameMutex_;
    
    // Audio output
    SDL_AudioDeviceID audioDevice_ = 0;
    std::queue<Service::AudioFrame> audioBuffer_;
    std::mutex audioMutex_;
    
    void playbackLoop();
    void initAudio();
    void closeAudio();
    static void audioCallback(void* userdata, Uint8* stream, int len);
};

} // namespace App

#endif // VIDEO_RENDER_CONTROLLER_H
