#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include "../../../core/Types.h"
#include <vector>
#include <mutex>
#include <deque>
#include <memory>
#include "../../../core/IPersistenceService.h"

namespace App {

/**
 * @file HistoryManager.h
 * @brief Manages the playback history as a stack [PM-04].
 *
 * Design:
 * - Stack-based: The most recently played song is pushed to the top.
 * - Previous navigation: Pop from the top to replay earlier songs.
 * - Size limit: Capped at MAX_HISTORY_SIZE to prevent unbounded memory growth.
 */
class HistoryManager {
public:
    /**
     * @brief Constructor.
     * @param persistenceService Service for saving/loading history to/from disk.
     */
    explicit HistoryManager(std::shared_ptr<Core::IPersistenceService> persistenceService);
    ~HistoryManager();

    // Non-copyable
    HistoryManager(const HistoryManager&) = delete;
    HistoryManager& operator=(const HistoryManager&) = delete;

    /**
     * @brief Push a song onto the history stack.
     * @param song The song that just finished playing.
     */
    void push(const Core::FileDTO& song);

    /**
     * @brief Pop and return the most recent song (for "Previous" navigation).
     * @return The most recent song, or a FileDTO with id = -1 if empty.
     */
    Core::FileDTO pop();

    /**
     * @brief Peek at the most recent song without removing it.
     * @return The most recent song, or a FileDTO with id = -1 if empty.
     */
    Core::FileDTO peek() const;

    /**
     * @brief Check whether the history is empty.
     * @return true if there are no entries.
     */
    bool isEmpty() const;

    /**
     * @brief Clear the entire history.
     */
    void clear();

    /**
     * @brief Get the full history for display (most recent first).
     * @return A vector of previously played songs.
     */
    std::vector<Core::FileDTO> getHistory() const;

    /**
     * @brief Get the number of entries in the history.
     * @return Number of songs in history.
     */
    size_t size() const;

private:
    std::shared_ptr<Core::IPersistenceService> persistenceService_;
    std::deque<Core::FileDTO> historyStack_;  ///< Deque for efficient push/pop at both ends.
    mutable std::mutex mutex_;
    
    static constexpr size_t MAX_HISTORY_SIZE = 100; ///< Maximum history entries.
};

} // namespace App

#endif // HISTORY_MANAGER_H
