#ifndef QUEUE_CONTROLLER_H
#define QUEUE_CONTROLLER_H

#include "../../../core/Types.h"
#include "../../../core/IQueueController.h"
#include <vector>
#include <mutex>
#include <random>
#include <functional>

/**
 * @file QueueController.h
 * @brief Controller for the playback queue (MVC Controller Layer).
 *
 * Manages the song queue and playback order:
 * - [QM-01] Queue: ordered list of songs to be played
 * - [QM-02] Next/Previous navigation
 * - [QM-03] Shuffle (Fisher-Yates algorithm) and Loop (One/All)
 */

namespace App {

/**
 * @brief Callback invoked when the queue contents change.
 */
using QueueChangedCallback = std::function<void()>;

/**
 * @brief Callback to add a song to the playback history.
 * @param song The song that was played.
 */
using AddToHistoryCallback = std::function<void(const Core::FileDTO& song)>;

/**
 * @brief Callback to request playing a specific song.
 * @param song The song to play.
 */
using PlaySongCallback = std::function<void(const Core::FileDTO& song)>;

/**
 * @brief Controller for managing the playback queue.
 */
class QueueController : public Core::IQueueController {
public:
    QueueController();
    ~QueueController() override;

    // Non-copyable
    QueueController(const QueueController&) = delete;
    QueueController& operator=(const QueueController&) = delete;

    // ========================================================================
    // QUEUE MANAGEMENT [QM-01]
    // ========================================================================

    /**
     * @brief Set the entire queue.
     * @param songs      The list of songs.
     * @param startIndex Index of the song to start playing (in the original list).
     */
    void setQueue(const std::vector<Core::FileDTO>& songs, int startIndex = 0);

    /**
     * @brief Append a song to the end of the queue.
     * @param song The song to add.
     */
    void addToQueue(const Core::FileDTO& song);

    /**
     * @brief Insert a song to play next (after the current song).
     * @param song The song to insert.
     */
    void playNext(const Core::FileDTO& song);

    /**
     * @brief Move a song to the front of the queue and play it immediately.
     * @param song The song to play.
     */
    void playAndMoveToTop(const Core::FileDTO& song);

    /**
     * @brief Play a song and randomize the rest of the queue from a context list.
     * @param target       The song to play immediately.
     * @param contextSongs Source list to build the random queue from (target excluded).
     */
    void playWithRandomizedQueue(const Core::FileDTO& target, const std::vector<Core::FileDTO>& contextSongs);

    /**
     * @brief Remove a song from the queue by index.
     * @param index Zero-based position to remove.
     * @return true if the song was removed.
     */
    bool removeFromQueue(int index);

    /**
     * @brief Clear the entire queue.
     */
    void clearQueue();

    /**
     * @brief Move a song within the queue.
     * @param fromIndex Source position.
     * @param toIndex   Destination position.
     * @return true if the move succeeded.
     */
    bool moveInQueue(int fromIndex, int toIndex);

    // ========================================================================
    // NAVIGATION [QM-02]
    // ========================================================================

    /**
     * @brief Advance to the next song.
     * @return The next song, or a FileDTO with id = -1 if at the end.
     */
    Core::FileDTO next() override;

    /**
     * @brief Go back to the previous song.
     * @return The previous song, or a FileDTO with id = -1 if at the start.
     */
    Core::FileDTO previous() override;

    /**
     * @brief Get the song at a specific position.
     * @param index Position in the queue.
     * @return The song at that position.
     */
    Core::FileDTO getSongAt(int index) const;

    /**
     * @brief Jump to a specific position in the queue.
     * @param index Target position.
     * @return The song at that position.
     */
    Core::FileDTO jumpTo(int index);

    // ========================================================================
    // SHUFFLE [QM-03]
    // ========================================================================

    /**
     * @brief Enable or disable shuffle mode.
     * @param enabled true to enable shuffle.
     */
    void setShuffle(bool enabled);

    /**
     * @brief Toggle shuffle mode on/off.
     */
    void toggleShuffle();

    /**
     * @brief Get the current shuffle mode.
     */
    Core::ShuffleMode getShuffleMode() const;

    /**
     * @brief Re-shuffle the queue (if shuffle is enabled).
     */
    void reshuffleQueue();

    // ========================================================================
    // LOOP / REPEAT [QM-03]
    // ========================================================================

    /**
     * @brief Set the repeat mode.
     * @param mode OFF, REPEAT_ONE, or REPEAT_ALL.
     */
    void setRepeatMode(Core::RepeatMode mode);

    /**
     * @brief Cycle through repeat modes: OFF -> REPEAT_ALL -> REPEAT_ONE -> OFF.
     */
    void cycleRepeatMode();

    /**
     * @brief Get the current repeat mode.
     */
    Core::RepeatMode getRepeatMode() const;

    // ========================================================================
    // STATE ACCESS
    // ========================================================================

    /**
     * @brief Get the full queue in playback order.
     */
    std::vector<Core::FileDTO> getQueue() const;

    /**
     * @brief Get the current position index in the queue.
     */
    int getCurrentIndex() const;

    /**
     * @brief Get the total number of songs in the queue.
     */
    int getQueueSize() const;

    /**
     * @brief Check whether there is a next song available.
     */
    bool hasNext() const;

    /**
     * @brief Check whether there is a previous song available.
     */
    bool hasPrevious() const;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for queue changes.
     */
    void addQueueChangedCallback(QueueChangedCallback callback);

    /**
     * @brief Register a callback for song playback requests.
     */
    void setOnPlaySong(PlaySongCallback callback);

    /**
     * @brief Register a callback for adding songs to history.
     */
    void setOnAddToHistory(AddToHistoryCallback callback);

    /**
     * @brief Notify the queue that the current song has ended.
     *
     * Handles Next/Repeat logic automatically.
     */
    void onSongEnded();

private:
    std::vector<Core::FileDTO> originalQueue_;    ///< Original (unsorted) queue.
    std::vector<int> shuffleMap_;              ///< Index mapping for shuffled playback.
    
    int currentIndex_;                         ///< Current position (within shuffleMap).
    Core::ShuffleMode shuffleMode_;
    Core::RepeatMode repeatMode_;
    
    mutable std::mutex mutex_;
    std::mt19937 rng_;                         ///< Random number generator for shuffle.
    
    std::vector<Core::FileDTO> loopCache_;      ///< Cache of played songs for Loop All mode.
    
    std::vector<QueueChangedCallback> onQueueChangedCallbacks_;
    PlaySongCallback onPlaySong_;
    AddToHistoryCallback onAddToHistory_;

    /**
     * @brief Generate a new shuffle map using the Fisher-Yates algorithm.
     */
    void generateShuffleMap();

    /**
     * @brief Translate a queue index to an actual index in originalQueue.
     * @param queueIndex The logical queue index.
     * @return The physical index in originalQueue.
     */
    int getActualIndex(int queueIndex) const;

    /**
     * @brief Internal setQueue without locking (used by other locked methods).
     */
    void setQueueInternal(const std::vector<Core::FileDTO>& songs, int startIndex);

    /**
     * @brief Notify all registered callbacks that the queue has changed.
     */
    void notifyQueueChanged();
};

} // namespace App

#endif // QUEUE_CONTROLLER_H
