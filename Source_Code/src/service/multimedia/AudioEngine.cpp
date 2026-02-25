#include "include/service/multimedia/AudioEngine.h"
#include "include/core/Constants.h"
#include "include/utils/Logger.h"

#include <iostream>
#include <algorithm>
#include <chrono>
#include <atomic>

// SDL2 includes
#ifdef USE_SDL2
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#endif

namespace Service {

// Global pointer for static callback access (atomic for thread safety)
static std::atomic<AudioEngine*> g_audioEngineInstance(nullptr);

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

AudioEngine::AudioEngine()
    : music_(nullptr)
    , state_(Core::PlayerState::STOPPED)
    , initialized_(false)
    , loaded_(false)
    , volume_(Config::DEFAULT_VOLUME)
    , savedVolume_(Config::DEFAULT_VOLUME)
    , muted_(false)
    , duration_(0)
    , stopPositionThread_(true)
    , positionCallbackIntervalMs_(1000)
    , suppressFinishCallback_(false)
{
    // Store instance for static callback
    g_audioEngineInstance.store(this);
    Logger::getInstance().log(Logger::Level::INFO, "AudioEngine created");
}

AudioEngine::~AudioEngine() {
    shutdown();
    // Clear instance pointer
    g_audioEngineInstance.store(nullptr);
    Logger::getInstance().log(Logger::Level::INFO, "AudioEngine destroyed");
}

// ... CONTEXT OFFILE ...



// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the audio engine.
 * 
 * Sets up SDL2 Audio and SDL_mixer.
 * Configures audio format (44.1kHz, 16-bit, Stereo) and allocates channels.
 * 
 * @return true if initialization was successful (or mock mode enabled).
 */
bool AudioEngine::initialize() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (initialized_) {
        return true;
    }

#ifdef USE_SDL2
    Logger::getInstance().log(Logger::Level::DEBUG, "AudioEngine: Initializing SDL Audio...");
    
    // Initialize the SDL Audio subsystem
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            std::string("SDL_InitSubSystem(AUDIO) failed: ") + SDL_GetError());
        setError("SDL_Init failed: " + std::string(SDL_GetError()));
        // Do not return false — allow running in mock mode
        initialized_ = true;
        return true;
    }
    Logger::getInstance().log(Logger::Level::DEBUG, "AudioEngine: SDL Audio subsystem OK");

    // Initialize SDL_mixer
    Logger::getInstance().log(Logger::Level::DEBUG, "AudioEngine: Opening audio device...");
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            std::string("Mix_OpenAudio failed: ") + Mix_GetError());
        // Do not return false — allow running in mock mode
        initialized_ = true;
        return true;
    }
    Logger::getInstance().log(Logger::Level::DEBUG, "AudioEngine: Audio device opened OK");

    // Set the number of mixing channels for Mix_Music
    Mix_AllocateChannels(16);
    
    // [FIX] Audio device warm-up: small delay to ensure device is ready
    // This fixes the issue where first playback fails on app startup
    SDL_Delay(100);  // 100ms warm-up

    Logger::getInstance().log(Logger::Level::INFO, 
        "SDL2 Audio initialized successfully (44100Hz, 2ch, 2048 buffer)");
    
    initialized_ = true;
    return true;

#else
    Logger::getInstance().log(Logger::Level::WARNING, 
        "SDL2 not available, AudioEngine running in mock mode");
    initialized_ = true;
    return true;
#endif
}


void AudioEngine::shutdown() {
    // Stop the position-update thread
    stopPositionThread_ = true;
    if (positionThread_.joinable()) {
        positionThread_.join();
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!initialized_) {
        return;
    }

#ifdef USE_SDL2
    // Stop and free the music resource
    if (music_) {
        Mix_HaltMusic();
        Mix_FreeMusic(static_cast<Mix_Music*>(music_));
        music_ = nullptr;
    }

    // Close SDL_mixer and SDL
    Mix_CloseAudio();
    SDL_Quit();
#endif

    initialized_ = false;
    loaded_ = false;
    state_ = Core::PlayerState::STOPPED;

    Logger::getInstance().log(Logger::Level::INFO, "SDL2 Audio shutdown complete");
}

// ============================================================================
// PLAYBACK CONTROL [PC-01]
// ============================================================================

/**
 * @brief Load an audio file for playback.
 * 
 * @param filePath Path to the audio file.
 * @return true if loaded successfully.
 */
bool AudioEngine::load(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!initialized_) {
        setError("Service not initialized");
        return false;
    }

#ifdef USE_SDL2
    // Stop and free the previous music, if any
    if (music_) {
        // Suppress callback because THIS stop is manual
        suppressFinishCallback_ = true;
        Mix_HaltMusic();
        Mix_FreeMusic(static_cast<Mix_Music*>(music_));
        music_ = nullptr;
    }

    // Load the new file
    Mix_Music* newMusic = Mix_LoadMUS(filePath.c_str());
    if (!newMusic) {
        setError("Failed to load: " + std::string(Mix_GetError()));
        loaded_ = false;
        return false;
    }

    music_ = newMusic;
    currentFilePath_ = filePath;
    loaded_ = true;
    state_ = Core::PlayerState::STOPPED;
    
    // Reset time tracking
    accumulatedTimeMs_ = 0;
    startTimestamp_ = 0;

    // TODO: Get duration from file (SDL_mixer doesn't support this directly)
    // Could use TagLib or read from the MP3 header
    duration_ = 0;

    Logger::getInstance().log(Logger::Level::INFO, "Loaded: " + filePath);
    return true;

#else
    // Mock mode — simulate a successful load
    currentFilePath_ = filePath;
    loaded_ = true;
    duration_ = 180; // 3-minute mock duration
    state_ = Core::PlayerState::STOPPED;
    Logger::getInstance().log(Logger::Level::INFO, "[Mock] Loaded: " + filePath);
    return true;
#endif
}

bool AudioEngine::play() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!loaded_) {
        setError("No file loaded");
        return false;
    }

#ifdef USE_SDL2
    if (!music_) {
        setError("Music not loaded");
        return false;
    }

    // Play music (-1 = infinite loop, 0 = no loop)
    if (Mix_PlayMusic(static_cast<Mix_Music*>(music_), 0) < 0) {
        setError("Play failed: " + std::string(Mix_GetError()));
        return false;
    }

    // Apply the current volume level
    Mix_VolumeMusic(volumeToSDL(muted_ ? 0 : volume_.load()));

    // Time tracking start
    startTimestamp_ = SDL_GetTicks();
#endif

    state_ = Core::PlayerState::PLAYING;
    notifyStateChanged(Core::PlayerState::PLAYING);

    // Reset flag just in case
    suppressFinishCallback_ = false;

    // Start the position-update thread
    stopPositionThread_ = false;
    if (!positionThread_.joinable()) {
        positionThread_ = std::thread(&AudioEngine::positionUpdateLoop, this);
    }

    Logger::getInstance().log(Logger::Level::INFO, "Playing: " + currentFilePath_);
    return true;
}

void AudioEngine::pause() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != Core::PlayerState::PLAYING) {
        return;
    }

#ifdef USE_SDL2
    Mix_PauseMusic();
    // Update accumulated time
    if (state_ == Core::PlayerState::PLAYING) {
        accumulatedTimeMs_ += (SDL_GetTicks() - startTimestamp_);
    }
#endif

    state_ = Core::PlayerState::PAUSED;
    notifyStateChanged(Core::PlayerState::PAUSED);

    Logger::getInstance().log(Logger::Level::INFO, "Paused");
}

void AudioEngine::resume() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (state_ != Core::PlayerState::PAUSED) {
        return;
    }

#ifdef USE_SDL2
    Mix_ResumeMusic();
    startTimestamp_ = SDL_GetTicks();
#endif

    state_ = Core::PlayerState::PLAYING;
    notifyStateChanged(Core::PlayerState::PLAYING);

    Logger::getInstance().log(Logger::Level::INFO, "Resumed");
}

void AudioEngine::stop() {
    // Stop the position-update thread first
    stopPositionThread_ = true;
    if (positionThread_.joinable()) {
        positionThread_.join();
    }

    std::lock_guard<std::mutex> lock(mutex_);

#ifdef USE_SDL2
    // Suppress callback because THIS stop is manual
    suppressFinishCallback_ = true;
    Mix_HaltMusic();
#endif

    accumulatedTimeMs_ = 0;
    startTimestamp_ = 0;

    state_ = Core::PlayerState::STOPPED;
    notifyStateChanged(Core::PlayerState::STOPPED);

    Logger::getInstance().log(Logger::Level::INFO, "Stopped");
}

void AudioEngine::togglePlayPause() {
    Core::PlayerState currentState = state_.load();
    
    if (currentState == Core::PlayerState::PLAYING) {
        pause();
    } else if (currentState == Core::PlayerState::PAUSED) {
        resume();
    } else if (currentState == Core::PlayerState::STOPPED && loaded_) {
        play();
    }
}

// ============================================================================
// SEEK [PC-03]
// ============================================================================

bool AudioEngine::seek(int positionSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!loaded_) {
        return false;
    }

    // Clamp position - only if duration is known
    int maxDuration = duration_.load();
    if (maxDuration > 0) {
        positionSeconds = std::max(0, std::min(positionSeconds, maxDuration));
    } else {
        positionSeconds = std::max(0, positionSeconds);
    }

#ifdef USE_SDL2
    // Workaround: Pause -> Seek -> Resume for better stability
    bool wasPlaying = (state_ == Core::PlayerState::PLAYING);
    if (wasPlaying) {
        Mix_PauseMusic();
    }

    // For MP3 files, Mix_SetMusicPosition seeks from current position after rewind
    // So we need to rewind first, then seek to absolute position
    Mix_RewindMusic();

    // SDL_mixer: Mix_SetMusicPosition() uses seconds for MP3, milliseconds for OGG
    int result = Mix_SetMusicPosition(static_cast<double>(positionSeconds));
    
    if (result < 0) {
        std::string error = Mix_GetError();
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Seek may not be supported for this format: " + error);
            
        // Restore state if needed - don't return false, just try to continue
        if (wasPlaying) Mix_ResumeMusic();
        // Continue anyway as some formats may work despite the error
    }

    // Update time tracking
    accumulatedTimeMs_ = positionSeconds * 1000;
    if (wasPlaying) {
        // Reset start timestamp because we resumed
        startTimestamp_ = SDL_GetTicks();
        Mix_ResumeMusic();
    }
#endif

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Seek to: " + std::to_string(positionSeconds) + "s");
    return true;
}

bool AudioEngine::seekRelative(int deltaSeconds) {
    int currentPos = getCurrentPosition();
    return seek(currentPos + deltaSeconds);
}

// ============================================================================
// VOLUME [PC-04]
// ============================================================================

void AudioEngine::setVolume(int volumePercent) {
    // Clamp volume within the 0–100 range
    volumePercent = std::max(Config::MIN_VOLUME, 
                             std::min(volumePercent, Config::MAX_VOLUME));
    
    volume_ = volumePercent;

#ifdef USE_SDL2
    if (initialized_ && !muted_) {
        Mix_VolumeMusic(volumeToSDL(volumePercent));
    }
#endif

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Volume set to: " + std::to_string(volumePercent) + "%");
}

int AudioEngine::getVolume() const {
    return volume_.load();
}

void AudioEngine::volumeUp(int step) {
    setVolume(volume_ + step);
}

void AudioEngine::volumeDown(int step) {
    setVolume(volume_ - step);
}

void AudioEngine::toggleMute() {
    if (muted_) {
        // Unmute — restore the saved volume
        muted_ = false;
#ifdef USE_SDL2
        Mix_VolumeMusic(volumeToSDL(volume_.load()));
#endif
        Logger::getInstance().log(Logger::Level::INFO, "Unmuted");
    } else {
        // Mute — save the current volume and set it to 0
        savedVolume_ = volume_.load();
        muted_ = true;
#ifdef USE_SDL2
        Mix_VolumeMusic(0);
#endif
        Logger::getInstance().log(Logger::Level::INFO, "Muted");
    }
}

bool AudioEngine::isMuted() const {
    return muted_.load();
}

// ============================================================================
// STATE & INFO
// ============================================================================

Core::PlayerState AudioEngine::getState() const {
    return state_.load();
}

int AudioEngine::getCurrentPosition() const {
    // Calculate based on start time and accumulated time
    uint32_t currentMs = accumulatedTimeMs_;
#ifdef USE_SDL2
    if (state_ == Core::PlayerState::PLAYING) {
        currentMs += (SDL_GetTicks() - startTimestamp_);
    }
#endif
    return static_cast<int>(currentMs / 1000);
}

int AudioEngine::getDuration() const {
    return duration_.load();
}

bool AudioEngine::isLoaded() const {
    return loaded_.load();
}

// ============================================================================
// CALLBACKS
// ============================================================================

void AudioEngine::setStateCallback(Core::PlaybackStateCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    stateCallback_ = std::move(callback);
}

void AudioEngine::setSongEndedCallback(Core::SongEndedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    songEndedCallback_ = std::move(callback);
    
#ifdef USE_SDL2
    // Register hook with SDL_mixer to know when music ends
    // Note: SDL_mixer doesn't support user data, so we use global static instance
    Mix_HookMusicFinished([]() {
        Logger::getInstance().log(Logger::Level::DEBUG, "Mix_HookMusicFinished triggered");
        AudioEngine* instance = g_audioEngineInstance.load();
        if (instance) {
            instance->onMusicFinished();
        } else {
            Logger::getInstance().log(Logger::Level::WARNING, 
                "Mix_HookMusicFinished: AudioEngine instance is null");
        }
    });
#endif
}

void AudioEngine::setPositionCallback(Core::PositionUpdateCallback callback, 
                                              int intervalMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    positionCallback_ = std::move(callback);
    positionCallbackIntervalMs_ = intervalMs;
}

// ============================================================================
// ERROR HANDLING
// ============================================================================

std::string AudioEngine::getLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastError_;
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

int AudioEngine::volumeToSDL(int volumePercent) const {
    // Convert from 0–100 to 0–128 (SDL scale)
    return (volumePercent * Config::MAX_VOLUME_SDL) / Config::MAX_VOLUME;
}

void AudioEngine::positionUpdateLoop() {
    Logger::getInstance().log(Logger::Level::DEBUG, "Position update thread started");
    
    while (!stopPositionThread_) {
        if (state_ == Core::PlayerState::PLAYING && positionCallback_) {
            int currentPos = getCurrentPosition();
            int totalDuration = duration_.load();
            
            // Invoke callback (thread-safe)
            positionCallback_(currentPos, totalDuration);
        }

        // Sleep for the configured interval
        std::this_thread::sleep_for(
            std::chrono::milliseconds(positionCallbackIntervalMs_));
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "Position update thread stopped");
}

void AudioEngine::notifyStateChanged(Core::PlayerState newState) {
    if (stateCallback_) {
        stateCallback_(newState);
    }
}

void AudioEngine::setError(const std::string& error) {
    lastError_ = error;
    Logger::getInstance().log(Logger::Level::ERROR, error);
}

void AudioEngine::onMusicFinished() {
    Logger::getInstance().log(Logger::Level::DEBUG, "onMusicFinished called");
    
    // Checks if callback is suppressed
    if (suppressFinishCallback_.exchange(false)) {
        Logger::getInstance().log(Logger::Level::DEBUG, "onMusicFinished SUPPRESSED (Manual Stop/Load)");
        return;
    }
    
    // Update state
    state_ = Core::PlayerState::STOPPED;
    
    // Stop position thread
    stopPositionThread_ = true;
    
    // Call the song ended callback
    if (songEndedCallback_) {
        songEndedCallback_();
    }
}

} // namespace Service
