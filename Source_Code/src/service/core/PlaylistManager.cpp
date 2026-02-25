#include "include/service/core/PlaylistManager.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"
#include "include/core/Constants.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace Service {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

PlaylistManager::PlaylistManager(std::shared_ptr<PersistenceService> persistenceService)
    : persistenceService_(std::move(persistenceService))
{
    Logger::getInstance().log(Logger::Level::INFO, "PlaylistManager created");
}

PlaylistManager::~PlaylistManager() {
    Logger::getInstance().log(Logger::Level::INFO, "PlaylistManager destroyed");
}

// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the playlist manager.
 * 
 * Loads all playlists, playback history, and favorites from the persistence service.
 * Populates internal caches for fast access.
 *
 * @return true if initialization succeeded.
 */
bool PlaylistManager::initialize() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!persistenceService_) {
        setError("PersistenceService not available");
        return false;
    }

    // Load all playlists from storage
    auto loadedPlaylists = persistenceService_->loadAllPlaylists();
    for (const auto& pl : loadedPlaylists) {
        playlists_[pl.id] = pl;
    }

    // Load history
    history_ = persistenceService_->loadHistory();

    // Load favorites
    auto favs = persistenceService_->loadFavorites();
    favorites_ = std::set<std::string>(favs.begin(), favs.end());

    Logger::getInstance().log(Logger::Level::INFO, 
        "PlaylistManager initialized with " + std::to_string(playlists_.size()) + 
        " playlists, " + std::to_string(history_.size()) + " history items, " +
        std::to_string(favorites_.size()) + " favorites");

    return true;
}

// ============================================================================
// PLAYLIST CRUD [PM-01]
// ============================================================================

std::vector<Core::Playlist> PlaylistManager::getAllPlaylists() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<Core::Playlist> result;
    for (const auto& pair : playlists_) {
        result.push_back(pair.second);
    }
    return result;
}

Core::Playlist PlaylistManager::getPlaylistById(int playlistId) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = playlists_.find(playlistId);
    if (it != playlists_.end()) {
        return it->second;
    }
    
    // Return an empty playlist with id = -1
    Core::Playlist empty;
    empty.id = -1;
    return empty;
}

Core::Playlist PlaylistManager::createPlaylist(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    Core::Playlist playlist;
    playlist.id = persistenceService_->getNextPlaylistId();
    playlist.name = name;
    playlist.createdAt = getCurrentTimestamp();
    playlist.updatedAt = playlist.createdAt;

    // Save to cache and storage
    playlists_[playlist.id] = playlist;
    savePlaylist(playlist);

    Logger::getInstance().log(Logger::Level::INFO, 
        "Created playlist: " + name + " (ID: " + std::to_string(playlist.id) + ")");

    return playlist;
}

Core::Playlist PlaylistManager::createSmartPlaylist(const std::string& name,
                                                     const std::string& filterType,
                                                     const std::string& filterValue,
                                                     const std::vector<Core::FileDTO>& allSongs) {
    // Create the playlist first
    Core::Playlist playlist = createPlaylist(name);

    std::lock_guard<std::mutex> lock(mutex_);

    // Filter songs by criteria
    std::string lowerType = Utils::toLower(filterType);
    std::string lowerValue = Utils::toLower(filterValue);

    for (const auto& song : allSongs) {
        bool match = false;
        
        if (lowerType == "artist") {
            match = Utils::containsIgnoreCase(song.metadata.artist, filterValue);
        } else if (lowerType == "album") {
            match = Utils::containsIgnoreCase(song.metadata.album, filterValue);
        } else if (lowerType == "genre") {
            match = Utils::containsIgnoreCase(song.metadata.genre, filterValue);
        }

        if (match) {
            playlist.songs.push_back(song);
        }
    }

    // Update cache and storage
    playlist.updatedAt = getCurrentTimestamp();
    playlists_[playlist.id] = playlist;
    savePlaylist(playlist);

    Logger::getInstance().log(Logger::Level::INFO, 
        "Created smart playlist: " + name + " with " + 
        std::to_string(playlist.songs.size()) + " songs");

    return playlist;
}

bool PlaylistManager::deletePlaylist(int playlistId) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = playlists_.find(playlistId);
    if (it == playlists_.end()) {
        setError("Playlist not found: " + std::to_string(playlistId));
        return false;
    }

    std::string name = it->second.name;
    playlists_.erase(it);
    persistenceService_->deletePlaylistFile(playlistId);

    Logger::getInstance().log(Logger::Level::INFO, 
        "Deleted playlist: " + name + " (ID: " + std::to_string(playlistId) + ")");

    return true;
}

bool PlaylistManager::renamePlaylist(int playlistId, const std::string& newName) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = playlists_.find(playlistId);
    if (it == playlists_.end()) {
        setError("Playlist not found");
        return false;
    }

    it->second.name = newName;
    it->second.updatedAt = getCurrentTimestamp();
    savePlaylist(it->second);

    Logger::getInstance().log(Logger::Level::INFO, 
        "Renamed playlist ID " + std::to_string(playlistId) + " to: " + newName);

    return true;
}

// ============================================================================
// SONG MANAGEMENT [PM-02]
// ============================================================================

bool PlaylistManager::addSongToPlaylist(int playlistId, const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = playlists_.find(playlistId);
    if (it == playlists_.end()) {
        setError("Playlist not found");
        return false;
    }

    it->second.songs.push_back(song);
    it->second.updatedAt = getCurrentTimestamp();
    savePlaylist(it->second);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Added song to playlist ID " + std::to_string(playlistId) + ": " + song.fileName);

    return true;
}

bool PlaylistManager::removeSongFromPlaylist(int playlistId, int songIndex) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = playlists_.find(playlistId);
    if (it == playlists_.end()) {
        setError("Playlist not found");
        return false;
    }

    if (songIndex < 0 || songIndex >= static_cast<int>(it->second.songs.size())) {
        setError("Invalid song index");
        return false;
    }

    std::string songName = it->second.songs[songIndex].fileName;
    it->second.songs.erase(it->second.songs.begin() + songIndex);
    it->second.updatedAt = getCurrentTimestamp();
    savePlaylist(it->second);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Removed song from playlist ID " + std::to_string(playlistId) + ": " + songName);

    return true;
}

bool PlaylistManager::moveSongInPlaylist(int playlistId, int fromIndex, int toIndex) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = playlists_.find(playlistId);
    if (it == playlists_.end()) {
        setError("Playlist not found");
        return false;
    }

    auto& songs = it->second.songs;
    int size = static_cast<int>(songs.size());

    if (fromIndex < 0 || fromIndex >= size || toIndex < 0 || toIndex >= size) {
        setError("Invalid index");
        return false;
    }

    // Move the song
    Core::FileDTO song = songs[fromIndex];
    songs.erase(songs.begin() + fromIndex);
    songs.insert(songs.begin() + toIndex, song);

    it->second.updatedAt = getCurrentTimestamp();
    savePlaylist(it->second);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Moved song in playlist from " + std::to_string(fromIndex) + 
        " to " + std::to_string(toIndex));

    return true;
}

// ============================================================================
// SEARCH & SORT [FBS-05]
// ============================================================================

std::vector<Core::FileDTO> PlaylistManager::search(const std::vector<Core::FileDTO>& songs,
                                                  const std::string& keyword) {
    std::vector<Core::FileDTO> results;

    if (keyword.empty()) {
        return songs;
    }

    // Normalize the keyword
    std::string normalizedKeyword = Utils::trim(Utils::toLower(keyword));

    for (const auto& song : songs) {
        // Search in Title, Artist, Album [UC 1.2]
        if (Utils::containsIgnoreCase(song.metadata.title, keyword) ||
            Utils::containsIgnoreCase(song.metadata.artist, keyword) ||
            Utils::containsIgnoreCase(song.metadata.album, keyword) ||
            Utils::containsIgnoreCase(song.fileName, keyword)) {
            results.push_back(song);
        }
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Search '" + keyword + "' found " + std::to_string(results.size()) + " results");

    return results;
}

void PlaylistManager::sort(std::vector<Core::FileDTO>& songs, Core::SortCriteria criteria) {
    switch (criteria) {
        case Core::SortCriteria::TITLE_ASC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.getDisplayName()) < Utils::toLower(b.getDisplayName());
            });
            break;

        case Core::SortCriteria::TITLE_DESC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.getDisplayName()) > Utils::toLower(b.getDisplayName());
            });
            break;

        case Core::SortCriteria::ARTIST_ASC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.metadata.artist) < Utils::toLower(b.metadata.artist);
            });
            break;

        case Core::SortCriteria::ARTIST_DESC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.metadata.artist) > Utils::toLower(b.metadata.artist);
            });
            break;

        case Core::SortCriteria::ALBUM_ASC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.metadata.album) < Utils::toLower(b.metadata.album);
            });
            break;

        case Core::SortCriteria::ALBUM_DESC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return Utils::toLower(a.metadata.album) > Utils::toLower(b.metadata.album);
            });
            break;

        case Core::SortCriteria::DURATION_ASC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return a.metadata.durationSeconds < b.metadata.durationSeconds;
            });
            break;

        case Core::SortCriteria::DURATION_DESC:
            std::sort(songs.begin(), songs.end(), [](const Core::FileDTO& a, const Core::FileDTO& b) {
                return a.metadata.durationSeconds > b.metadata.durationSeconds;
            });
            break;

        case Core::SortCriteria::DATE_ADDED:
            // No date_added info available in Song; keep original order
            break;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Sorted " + std::to_string(songs.size()) + " songs by criteria " + 
        std::to_string(static_cast<int>(criteria)));
}

// ============================================================================
// HISTORY [PM-04]
// ============================================================================

std::vector<Core::FileDTO> PlaylistManager::getHistory(int limit) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (limit <= 0 || limit >= static_cast<int>(history_.size())) {
        return history_;
    }

    return std::vector<Core::FileDTO>(history_.begin(), history_.begin() + limit);
}

void PlaylistManager::addToHistory(const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Insert at the beginning (newest first)
    history_.insert(history_.begin(), song);

    // Enforce maximum item count
    if (history_.size() > Config::MAX_HISTORY_ITEMS) {
        history_.resize(Config::MAX_HISTORY_ITEMS);
    }

    // Persist immediately to storage
    persistenceService_->saveHistory(history_);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Added to history: " + song.fileName);
}

void PlaylistManager::clearHistory() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    history_.clear();
    persistenceService_->clearHistory();

    Logger::getInstance().log(Logger::Level::INFO, "History cleared");
}

// ============================================================================
// FAVORITES [PM-05]
// ============================================================================

bool PlaylistManager::toggleFavorite(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    bool isFav = false;

    if (favorites_.count(filePath)) {
        favorites_.erase(filePath);
        isFav = false;
    } else {
        favorites_.insert(filePath);
        isFav = true;
    }

    // Save immediately
    std::vector<std::string> favList(favorites_.begin(), favorites_.end());
    persistenceService_->saveFavorites(favList);

    return isFav;
}

bool PlaylistManager::isFavorite(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    return favorites_.count(filePath) > 0;
}

std::vector<std::string> PlaylistManager::getFavorites() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::vector<std::string>(favorites_.begin(), favorites_.end());
}

Core::Playlist PlaylistManager::getFavoritesPlaylist(const std::vector<Core::FileDTO>& allSongs) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    Core::Playlist favPlaylist;
    favPlaylist.id = FAVORITES_PLAYLIST_ID;
    favPlaylist.name = "❤ Favorites";
    favPlaylist.createdAt = "";
    favPlaylist.updatedAt = getCurrentTimestamp();
    
    // Build a map for O(1) lookup by filePath
    std::map<std::string, Core::FileDTO> songMap;
    for (const auto& song : allSongs) {
        songMap[song.filePath] = song;
    }
    
    // Convert favorite paths to Song objects
    for (const auto& favPath : favorites_) {
        auto it = songMap.find(favPath);
        if (it != songMap.end()) {
            favPlaylist.songs.push_back(it->second);
        }
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "getFavoritesPlaylist: " + std::to_string(favPlaylist.songs.size()) + 
        " songs from " + std::to_string(favorites_.size()) + " favorites");
    
    return favPlaylist;
}

// ============================================================================
// UTILITY
// ============================================================================

bool PlaylistManager::playlistNameExists(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::string lowerName = Utils::toLower(name);
    for (const auto& pair : playlists_) {
        if (Utils::toLower(pair.second.name) == lowerName) {
            return true;
        }
    }
    return false;
}

std::string PlaylistManager::getLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastError_;
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

std::string PlaylistManager::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

bool PlaylistManager::savePlaylist(const Core::Playlist& playlist) {
    if (!persistenceService_) {
        return false;
    }
    return persistenceService_->savePlaylist(playlist);
}

void PlaylistManager::setError(const std::string& error) {
    lastError_ = error;
    Logger::getInstance().log(Logger::Level::ERROR, error);
}

} // namespace Service
