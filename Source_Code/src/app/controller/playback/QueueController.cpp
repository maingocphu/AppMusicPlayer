#include "include/app/controller/playback/QueueController.h"
#include "include/utils/Logger.h"

#include <algorithm>
#include <chrono>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

QueueController::QueueController()
    : currentIndex_(-1)
    , shuffleMode_(Core::ShuffleMode::OFF)
    , repeatMode_(Core::RepeatMode::OFF)
{
    // Seed the random number generator with the current time
    auto seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    rng_.seed(static_cast<unsigned int>(seed));
    
    Logger::getInstance().log(Logger::Level::INFO, "QueueController created");
}

QueueController::~QueueController() {
    Logger::getInstance().log(Logger::Level::INFO, "QueueController destroyed");
}

// ============================================================================
// QUEUE MANAGEMENT [QM-01]
// ============================================================================

// ============================================================================
// QUEUE MANAGEMENT [QM-01]
// ============================================================================

/**
 * @brief Replace the current queue with a new list of songs.
 * 
 * Initializes the shuffle map. If shuffle is enabled, shuffles the new queue,
 * ensuring the starting song is first.
 * 
 * @param songs Vector of songs to set as the queue.
 * @param startIndex Index of the song to start playing (0-indexed).
 */
void QueueController::setQueue(const std::vector<Core::FileDTO>& songs, int startIndex) {
    std::lock_guard<std::mutex> lock(mutex_);
    setQueueInternal(songs, startIndex);
}

void QueueController::setQueueInternal(const std::vector<Core::FileDTO>& songs, int startIndex) {
    originalQueue_ = songs;
    loopCache_.clear(); // [NEW] Reset loop cache when setting new queue
    
    // Build the shuffle map
    shuffleMap_.resize(songs.size());

    for (size_t i = 0; i < songs.size(); i++) {
        shuffleMap_[i] = static_cast<int>(i);
    }
    
    // If shuffle is enabled, shuffle immediately
    if (shuffleMode_ == Core::ShuffleMode::ON && !songs.empty()) {
        generateShuffleMap();
        
        // Ensure the selected song (startIndex) is at the front
        auto it = std::find(shuffleMap_.begin(), shuffleMap_.end(), startIndex);
        if (it != shuffleMap_.end() && it != shuffleMap_.begin()) {
            std::iter_swap(shuffleMap_.begin(), it);
        }
        currentIndex_ = 0;
    } else {
        // [MODIFIED] Rotate map so startIndex is at 0
        if (!songs.empty() && startIndex > 0 && startIndex < static_cast<int>(songs.size())) {
             std::rotate(shuffleMap_.begin(), shuffleMap_.begin() + startIndex, shuffleMap_.end());
        }
        currentIndex_ = 0;
    }
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Queue set with " + std::to_string(songs.size()) + " songs, start at " + 
        std::to_string(startIndex));
    
    notifyQueueChanged();
}

void QueueController::addToQueue(const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Add to originalQueue
    originalQueue_.push_back(song);
    int newIndex = static_cast<int>(originalQueue_.size() - 1);
    
    // Insert into shuffleMap right after the current position
    if (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(shuffleMap_.size()) - 1) {
        shuffleMap_.insert(shuffleMap_.begin() + currentIndex_ + 1, newIndex);
    } else if (currentIndex_ < 0 && !shuffleMap_.empty()) {
        // If no song is playing, insert at the front
        shuffleMap_.insert(shuffleMap_.begin(), newIndex);
    } else {
        shuffleMap_.push_back(newIndex);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Added to queue (after current): " + song.fileName);
    
    notifyQueueChanged();
}

void QueueController::playNext(const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Add to originalQueue
    originalQueue_.push_back(song);
    int newIndex = static_cast<int>(originalQueue_.size() - 1);
    
    // Insert into shuffleMap right after the current position
    if (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(shuffleMap_.size()) - 1) {
        shuffleMap_.insert(shuffleMap_.begin() + currentIndex_ + 1, newIndex);
    } else {
        shuffleMap_.push_back(newIndex);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Play next: " + song.fileName);
    
    notifyQueueChanged();
}

/**
 * @brief Creates a randomized queue starting with a target song.
 * 
 * Takes a context list (e.g., all songs in an album or library), removes the
 * target song, shuffles the rest, and builds a queue with the target song first,
 * followed by a random selection of other songs up to a limit.
 * 
 * @param target The song to start playing immediately.
 * @param contextSongs The pool of songs to draw from.
 */
void QueueController::playWithRandomizedQueue(const Core::FileDTO& target, const std::vector<Core::FileDTO>& contextSongs) {
    if (contextSongs.empty()) {
        playAndMoveToTop(target);
        return;
    }

    const size_t MAX_QUEUE_SIZE = 50;  // Total queue size limit
    
    // Build list of songs excluding target
    std::vector<Core::FileDTO> otherSongs;
    otherSongs.reserve(contextSongs.size());
    for (const auto& song : contextSongs) {
        // Simple comparison by path or ID
        if (song.filePath != target.filePath) {
            otherSongs.push_back(song);
        }
    }

    // Shuffle the other songs
    if (!otherSongs.empty()) {
        // Use member rng_ for consistency
        std::shuffle(otherSongs.begin(), otherSongs.end(), rng_);
    }

    // Build final queue: target first, then up to (MAX_QUEUE_SIZE - 1) random songs
    std::vector<Core::FileDTO> finalQueue;
    finalQueue.reserve(MAX_QUEUE_SIZE);
    finalQueue.push_back(target);  // Target song is always first
    
    size_t songsToAdd = std::min(otherSongs.size(), MAX_QUEUE_SIZE - 1);
    for (size_t i = 0; i < songsToAdd; ++i) {
        finalQueue.push_back(otherSongs[i]);
    }
    
    // Set the queue (startIndex 0 for the target song)
    setQueue(finalQueue, 0);
    
    // Trigger playback
    if (onPlaySong_) {
        onPlaySong_(target);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Randomized queue generated with " + std::to_string(finalQueue.size()) + " songs");
}

void QueueController::playAndMoveToTop(const Core::FileDTO& song) {
    // Add the song to the front of the queue and play immediately
    {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Add to originalQueue
        originalQueue_.push_back(song);
        int newIndex = static_cast<int>(originalQueue_.size() - 1);
        
        // Insert at the front of shuffleMap (index 0)
        shuffleMap_.insert(shuffleMap_.begin(), newIndex);
        
        // Set current index to 0 (the new song)
        currentIndex_ = 0;
        
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Play and move to top: " + song.fileName);
    }
    
    notifyQueueChanged();
    
    // Trigger playback
    if (onPlaySong_) {
        onPlaySong_(song);
    }
}

bool QueueController::removeFromQueue(int index) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index < 0 || index >= static_cast<int>(shuffleMap_.size())) {
        return false;
    }
    
    // Remove from shuffleMap
    int actualIndex = shuffleMap_[index];
    shuffleMap_.erase(shuffleMap_.begin() + index);
    
    // Adjust currentIndex if needed
    if (index < currentIndex_) {
        currentIndex_--;
    } else if (index == currentIndex_) {
        // The currently playing song was removed
        if (currentIndex_ >= static_cast<int>(shuffleMap_.size())) {
            currentIndex_ = std::max(0, static_cast<int>(shuffleMap_.size()) - 1);
        }
    }
    
    // Update indices in shuffleMap
    for (int& idx : shuffleMap_) {
        if (idx > actualIndex) {
            idx--;
        }
    }
    
    // Remove from originalQueue
    originalQueue_.erase(originalQueue_.begin() + actualIndex);
    
    notifyQueueChanged();
    return true;
}

void QueueController::clearQueue() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    originalQueue_.clear();
    loopCache_.clear(); // [NEW] Reset loop cache when clearing queue
    shuffleMap_.clear();
    currentIndex_ = -1;
    
    Logger::getInstance().log(Logger::Level::INFO, "Queue cleared");
    notifyQueueChanged();
}

bool QueueController::moveInQueue(int fromIndex, int toIndex) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    int size = static_cast<int>(shuffleMap_.size());
    if (fromIndex < 0 || fromIndex >= size || 
        toIndex < 0 || toIndex >= size) {
        return false;
    }
    
    // Move within shuffleMap
    int value = shuffleMap_[fromIndex];
    shuffleMap_.erase(shuffleMap_.begin() + fromIndex);
    shuffleMap_.insert(shuffleMap_.begin() + toIndex, value);
    
    // Update currentIndex
    if (fromIndex == currentIndex_) {
        currentIndex_ = toIndex;
    } else if (fromIndex < currentIndex_ && toIndex >= currentIndex_) {
        currentIndex_--;
    } else if (fromIndex > currentIndex_ && toIndex <= currentIndex_) {
        currentIndex_++;
    }
    
    notifyQueueChanged();
    return true;
}


// ============================================================================
// NAVIGATION [QM-02]
// ============================================================================

/**
 * @brief Get the next song in the queue.
 * 
 * Handles queue progression, consume logic (removing played songs), 
 * and repeat modes (Repeat All, Repeat One).
 * 
 * @return FileDTO of the next song, or empty/invalid if end of queue.
 */
Core::FileDTO QueueController::next() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (shuffleMap_.empty()) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    // Consumption Mode: Remove the current song
    // Use currentIndex_ instead of hardcoded 0
    int indexToRemove = currentIndex_;
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "QueueController::next() - CurrentIndex: " + std::to_string(currentIndex_) + 
        ", ShuffleMap Size: " + std::to_string(shuffleMap_.size()));
    
    if (indexToRemove < 0) {
        // Should not happen if playing, but safety check
        indexToRemove = 0;
    }
    
    if (indexToRemove < static_cast<int>(shuffleMap_.size())) {
        int actualIndex = shuffleMap_[indexToRemove];
        
        // Notify History (Consumption Logic: Consumed -> History)
        if (actualIndex >= 0 && actualIndex < static_cast<int>(originalQueue_.size())) {
            Core::FileDTO consumedSong = originalQueue_[actualIndex];
            
            // [NEW] Logic Loop All (Hidden Cache)
            // Save consumed song to cache ONLY if Repeat All is active
            if (repeatMode_ == Core::RepeatMode::REPEAT_ALL) {
                 loopCache_.push_back(consumedSong);
                 Logger::getInstance().log(Logger::Level::DEBUG, 
                     "Added to Loop Cache: " + consumedSong.fileName);
            }
            
            if (onAddToHistory_) {
                onAddToHistory_(consumedSong);
            }
        }
        
        // 1. Remove from shuffleMap
        shuffleMap_.erase(shuffleMap_.begin() + indexToRemove);
        
        // 2. Remove from originalQueue
        // Need to update indices in shuffleMap first
        for (int& idx : shuffleMap_) {
            if (idx > actualIndex) {
                idx--;
            }
        }
        originalQueue_.erase(originalQueue_.begin() + actualIndex);
        
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Consumed song from queue (removed index " + std::to_string(indexToRemove) + ")");
    }
    
    // Check if queue is empty after removal
    if (shuffleMap_.empty()) {
        currentIndex_ = -1;
        
        // [NEW] Loop All Refill Logic
        if (repeatMode_ == Core::RepeatMode::REPEAT_ALL && !loopCache_.empty()) {
             Logger::getInstance().log(Logger::Level::INFO, 
                 "Queue finished. Refilling from Loop Cache (" + 
                 std::to_string(loopCache_.size()) + " songs)...");
                 
             // [FIX] Use local copy to prevent reference invalidation when loopCache_ is cleared
             // [FIX] Use setQueueInternal to prevent deadlock (recursive lock)
             std::vector<Core::FileDTO> tempCache = loopCache_;
             setQueueInternal(tempCache, 0); // Handles shuffle, index reset
             
             // Loop cache is cleared in setQueueInternal, but we do it here effectively by passing copy
             // Actually setQueueInternal clears loopCache_.
             
             // Verify refill success
             if (!originalQueue_.empty()) {
                 currentIndex_ = 0;
                 int actualIdx = getActualIndex(currentIndex_);
                 notifyQueueChanged();
                 return originalQueue_[actualIdx];
             }
        }


        notifyQueueChanged();
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    // If queue is not empty, ensure currentIndex_ is valid
    if (currentIndex_ >= static_cast<int>(shuffleMap_.size())) {
        // If we removed the last element, wrap to beginning
        currentIndex_ = 0;
    }
    
    int actualIdx = getActualIndex(currentIndex_);
    notifyQueueChanged();
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Next song (index " + std::to_string(currentIndex_) + "): " + originalQueue_[actualIdx].fileName);
    return originalQueue_[actualIdx];
}

Core::FileDTO QueueController::previous() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (shuffleMap_.empty()) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    // Decrement index
    currentIndex_--;
    
    // Handle reaching the beginning of the queue
    if (currentIndex_ < 0) {
        if (repeatMode_ == Core::RepeatMode::REPEAT_ALL) {
            // Wrap around to the end
            currentIndex_ = static_cast<int>(shuffleMap_.size()) - 1;
        } else {
            // At the beginning of the queue; return the first song
            currentIndex_ = 0;
            // Return first song instead of empty
            int actualIdx = getActualIndex(currentIndex_);
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Previous: Already at beginning, returning first song");
            return originalQueue_[actualIdx];
        }
    }
    
    int actualIdx = getActualIndex(currentIndex_);
    notifyQueueChanged();
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Previous song at index " + std::to_string(currentIndex_));
    
    return originalQueue_[actualIdx];
}

Core::FileDTO QueueController::getSongAt(int index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index < 0 || index >= static_cast<int>(shuffleMap_.size())) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    int actualIdx = shuffleMap_[index];
    return originalQueue_[actualIdx];
}

Core::FileDTO QueueController::jumpTo(int index) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index < 0 || index >= static_cast<int>(shuffleMap_.size())) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    // Consumption Mode: Move selected song to TOP (Index 0) by removing preceding songs
    // Songs already played are removed from the queue window
    if (index > 0) {
        // Remove songs from 0 to index-1
        shuffleMap_.erase(shuffleMap_.begin(), shuffleMap_.begin() + index);
        // After erasing, index 0 is now the song that was at 'index'
    }
    
    currentIndex_ = 0;
    int actualIdx = getActualIndex(currentIndex_);
    
    // Log the jump
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Jumped to index " + std::to_string(index) + " -> Moved to Top");

    notifyQueueChanged();
    
    return originalQueue_[actualIdx];
}

// ============================================================================
// SHUFFLE [QM-03]
// ============================================================================

void QueueController::setShuffle(bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    Core::ShuffleMode newMode = enabled ? Core::ShuffleMode::ON : Core::ShuffleMode::OFF;
    
    if (shuffleMode_ == newMode) {
        return;
    }
    
    shuffleMode_ = newMode;
    
    if (!originalQueue_.empty()) {
        // Save the currently playing song
        int currentActualIdx = (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(shuffleMap_.size())) 
            ? shuffleMap_[currentIndex_] : 0;
        
        if (enabled) {
            // Enable shuffle
            generateShuffleMap();
            
            // Place the currently playing song at the front
            auto it = std::find(shuffleMap_.begin(), shuffleMap_.end(), currentActualIdx);
            if (it != shuffleMap_.end()) {
                std::iter_swap(shuffleMap_.begin(), it);
            }
            currentIndex_ = 0;
        } else {
            // Disable shuffle — restore original order
            for (size_t i = 0; i < shuffleMap_.size(); i++) {
                shuffleMap_[i] = static_cast<int>(i);
            }
            currentIndex_ = currentActualIdx;
        }
    }
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Shuffle " + std::string(enabled ? "enabled" : "disabled"));
    
    notifyQueueChanged();
}

void QueueController::toggleShuffle() {
    setShuffle(shuffleMode_ != Core::ShuffleMode::ON);
}

Core::ShuffleMode QueueController::getShuffleMode() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return shuffleMode_;
}

void QueueController::reshuffleQueue() {
    if (shuffleMode_ == Core::ShuffleMode::ON) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        int currentActualIdx = (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(shuffleMap_.size())) 
            ? shuffleMap_[currentIndex_] : 0;
        
        generateShuffleMap();
        
        // Place the currently playing song at the front
        auto it = std::find(shuffleMap_.begin(), shuffleMap_.end(), currentActualIdx);
        if (it != shuffleMap_.end()) {
            std::iter_swap(shuffleMap_.begin(), it);
        }
        currentIndex_ = 0;
        
        notifyQueueChanged();
    }
}

// ============================================================================
// LOOP/REPEAT [QM-03]
// ============================================================================

void QueueController::setRepeatMode(Core::RepeatMode mode) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // [NEW] Clear cache if we are switching modes (to avoid stale mixed content)
    // Especially if we switch OFF, we don't want old cache later.
    if (mode != Core::RepeatMode::REPEAT_ALL) {
        loopCache_.clear();
    }
    // If switching TO REPEAT_ALL, we start fresh cache too.
    if (mode == Core::RepeatMode::REPEAT_ALL && repeatMode_ != Core::RepeatMode::REPEAT_ALL) {
        loopCache_.clear();
    }
    
    repeatMode_ = mode;
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Repeat mode set to: " + std::to_string(static_cast<int>(mode)));
    
    notifyQueueChanged();
}

void QueueController::cycleRepeatMode() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    switch (repeatMode_) {
        case Core::RepeatMode::OFF:
            repeatMode_ = Core::RepeatMode::REPEAT_ALL;
            break;
        case Core::RepeatMode::REPEAT_ALL:
            repeatMode_ = Core::RepeatMode::REPEAT_ONE;
            break;
        case Core::RepeatMode::REPEAT_ONE:
            repeatMode_ = Core::RepeatMode::OFF;
            break;
    }
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Repeat mode cycled to: " + std::to_string(static_cast<int>(repeatMode_)));
    
    notifyQueueChanged();
}

Core::RepeatMode QueueController::getRepeatMode() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return repeatMode_;
}

// ============================================================================
// STATE ACCESS
// ============================================================================

std::vector<Core::FileDTO> QueueController::getQueue() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<Core::FileDTO> result;
    for (int idx : shuffleMap_) {
        if (idx >= 0 && idx < static_cast<int>(originalQueue_.size())) {
            result.push_back(originalQueue_[idx]);
        }
    }
    return result;
}

int QueueController::getCurrentIndex() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentIndex_;
}

int QueueController::getQueueSize() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int>(shuffleMap_.size());
}

bool QueueController::hasNext() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (shuffleMap_.empty()) return false;
    if (repeatMode_ == Core::RepeatMode::REPEAT_ALL || 
        repeatMode_ == Core::RepeatMode::REPEAT_ONE) return true;
    return currentIndex_ < static_cast<int>(shuffleMap_.size()) - 1;
}

bool QueueController::hasPrevious() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (shuffleMap_.empty()) return false;
    if (repeatMode_ == Core::RepeatMode::REPEAT_ALL) return true;
    return currentIndex_ > 0;
}

// ============================================================================
// CALLBACKS
// ============================================================================

void QueueController::addQueueChangedCallback(QueueChangedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onQueueChangedCallbacks_.push_back(std::move(callback));
}

void QueueController::setOnPlaySong(PlaySongCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onPlaySong_ = std::move(callback);
}

void QueueController::setOnAddToHistory(AddToHistoryCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onAddToHistory_ = std::move(callback);
}

void QueueController::onSongEnded() {
    // Handle logic when a song finishes playing
    
    // Add current song to history
    // History handling has been moved to HistoryManager;
    // PlaybackController pushes history when the playing song changes
    
    Core::RepeatMode mode = getRepeatMode();
    
    if (mode == Core::RepeatMode::REPEAT_ONE) {
        // Replay the current song
        std::lock_guard<std::mutex> lock(mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int>(shuffleMap_.size())) {
            int actualIdx = shuffleMap_[currentIndex_];
            if (onPlaySong_) {
                onPlaySong_(originalQueue_[actualIdx]);
            }
        }
    } else {
        // Advance to the next song
        Core::FileDTO nextSong = next();
        if (nextSong.id >= 0 && onPlaySong_) {
            onPlaySong_(nextSong);
        }
    }
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

void QueueController::generateShuffleMap() {
    // Fisher-Yates shuffle algorithm
    int n = static_cast<int>(shuffleMap_.size());
    
    for (int i = n - 1; i > 0; i--) {
        std::uniform_int_distribution<int> dist(0, i);
        int j = dist(rng_);
        std::swap(shuffleMap_[i], shuffleMap_[j]);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, "Queue shuffled");
}

int QueueController::getActualIndex(int queueIndex) const {
    if (queueIndex >= 0 && queueIndex < static_cast<int>(shuffleMap_.size())) {
        return shuffleMap_[queueIndex];
    }
    return 0;
}

void QueueController::notifyQueueChanged() {
    for (const auto& callback : onQueueChangedCallbacks_) {
        if (callback) {
            callback();
        }
    }
}

} // namespace App
