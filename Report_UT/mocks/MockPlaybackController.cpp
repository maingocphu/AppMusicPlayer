#include "app/controller/playback/PlaybackController.h"
#include "MockLinkSeam.h"

// Global pointer definition
App::MockPlaybackControllerImpl* g_dummyPlaybackControllerMock = nullptr;

namespace App {

PlaybackController::PlaybackController(
    std::shared_ptr<Core::IMediaPlayerService> mediaEngine,
    std::shared_ptr<HistoryManager> historyManager) 
    : mediaEngine_(mediaEngine), historyManager_(historyManager) {}

PlaybackController::~PlaybackController() {}

void PlaybackController::setVolume(int percent) {
    if (g_dummyPlaybackControllerMock) g_dummyPlaybackControllerMock->setVolume(percent);
}

PlaybackState PlaybackController::getState() const {
    if (g_dummyPlaybackControllerMock) return g_dummyPlaybackControllerMock->getState();
    return PlaybackState();
}

// Stubs for methods not used by VideoRenderController but required for linking
bool PlaybackController::initialize() { return true; }
void PlaybackController::shutdown() {}
bool PlaybackController::playSong(const Core::FileDTO&) { return true; }
void PlaybackController::play() {}
void PlaybackController::pause() {}
void PlaybackController::stop() {}
void PlaybackController::togglePlayPause() {}
void PlaybackController::seek(int) {}
void PlaybackController::seekRelative(int) {}
void PlaybackController::seekPercent(float) {}
void PlaybackController::volumeUp(int) {}
void PlaybackController::volumeDown(int) {}
void PlaybackController::toggleMute() {}
Core::FileDTO PlaybackController::getCurrentSong() const { return Core::FileDTO{}; }
bool PlaybackController::isPlaying() const { return false; }
void PlaybackController::setVideoState(const Core::FileDTO&, int, bool) {}
void PlaybackController::setOnStateChanged(PlaybackStateChangedCallback) {}
void PlaybackController::setOnSongEnded(std::function<void()>) {}
void PlaybackController::updateState() {}
void PlaybackController::notifyStateChanged() {}
void PlaybackController::onPositionUpdate(int, int) {}

} // namespace App
