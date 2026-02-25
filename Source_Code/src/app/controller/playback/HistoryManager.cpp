#include "include/app/controller/playback/HistoryManager.h"
#include "include/utils/Logger.h"
#include <algorithm>

namespace App {

HistoryManager::HistoryManager(std::shared_ptr<Core::IPersistenceService> persistenceService)
    : persistenceService_(std::move(persistenceService))
{
    // Load history from persistence on startup
    if (persistenceService_) {
        auto loadedHistory = persistenceService_->loadHistory();
        // Convert vector to deque
        // Assuming loaded history is ordered [Newest -> Oldest]
        historyStack_.assign(loadedHistory.begin(), loadedHistory.end());
        Logger::getInstance().log(Logger::Level::INFO, 
            "HistoryManager loaded " + std::to_string(historyStack_.size()) + " items");
    } else {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "HistoryManager created without PersistenceService");
    }
}

HistoryManager::~HistoryManager() {
    Logger::getInstance().log(Logger::Level::INFO, "HistoryManager destroyed");
}

/**
 * @brief Add a song to the history.
 * 
 * Adds the song to the front of the history stack.
 * Prevents consecutive duplicates.
 * Enforces maximum history size by removing oldest items.
 * Saves updated history to persistence.
 * 
 * @param song The song to add.
 */
void HistoryManager::push(const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Validate song
    if (song.id < 0 && song.filePath.empty()) {
        Logger::getInstance().log(Logger::Level::WARNING, "HistoryManager: Attempted to push invalid song");
        return;
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, "HistoryManager: Pushing '" + song.fileName + "' (ID: " + std::to_string(song.id) + ")");

    // Deduplication: Check if identical to the most recent song (Consecutive only)
    if (!historyStack_.empty()) {
        const auto& top = historyStack_.front();
        if (top.filePath == song.filePath) {
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "HistoryManager: Ignored duplicate history push: " + song.fileName);
            return;
        }
    }

    // Push new song
    historyStack_.push_front(song); // Newest at the front
    
    // Enforce maximum size
    if (historyStack_.size() > MAX_HISTORY_SIZE) {
        historyStack_.pop_back(); // Remove the oldest entry
    }
    
    // Persist
    if (persistenceService_) {
        // Convert deque to vector for saving
        std::vector<Core::FileDTO> historyVec(historyStack_.begin(), historyStack_.end());
        persistenceService_->saveHistory(historyVec);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Pushed to history: " + song.fileName + " (Size: " + std::to_string(historyStack_.size()) + ")");
}

Core::FileDTO HistoryManager::pop() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (historyStack_.empty()) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    Core::FileDTO song = historyStack_.front();
    historyStack_.pop_front();
    
    // Persist changes (removal)
    if (persistenceService_) {
        std::vector<Core::FileDTO> historyVec(historyStack_.begin(), historyStack_.end());
        persistenceService_->saveHistory(historyVec);
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Popped from history: " + song.fileName);
        
    return song;
}

Core::FileDTO HistoryManager::peek() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (historyStack_.empty()) {
        Core::FileDTO empty;
        empty.id = -1;
        return empty;
    }
    
    return historyStack_.front();
}

bool HistoryManager::isEmpty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return historyStack_.empty();
}

void HistoryManager::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    historyStack_.clear();
    
    if (persistenceService_) {
        persistenceService_->clearHistory();
    }
    
    Logger::getInstance().log(Logger::Level::INFO, "History cleared");
}

std::vector<Core::FileDTO> HistoryManager::getHistory() const {
    std::lock_guard<std::mutex> lock(mutex_);
    // Return vector from deque (newest -> oldest)
    return std::vector<Core::FileDTO>(historyStack_.begin(), historyStack_.end());
}

size_t HistoryManager::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return historyStack_.size();
}

} // namespace App
