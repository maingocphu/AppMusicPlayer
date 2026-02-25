#include "include/app/controller/PlaylistController.h"
#include "include/utils/Logger.h"

namespace App {

PlaylistController::PlaylistController(std::shared_ptr<Service::PlaylistManager> manager,
                                       std::shared_ptr<LibraryController> libraryController)
    : manager_(manager), libraryController_(libraryController) 
{
}

/**
 * @brief Retrieve all available playlists.
 * @return Vector of Playlist objects.
 */
std::vector<Playlist> PlaylistController::getAllPlaylists() {
    std::vector<Playlist> result;
    if (manager_) {
        auto corePlaylists = manager_->getAllPlaylists();
        result.reserve(corePlaylists.size());
        for (const auto& corePl : corePlaylists) {
            result.emplace_back(corePl);
        }
    }
    return result;
}

Playlist PlaylistController::getPlaylistById(int id) {
    if (manager_) {
        // Special case for Favorites
        if (id == Service::PlaylistManager::FAVORITES_PLAYLIST_ID) {
            return getFavoritesPlaylist();
        }
        return Playlist(manager_->getPlaylistById(id));
    }
    return Playlist();
}

/**
 * @brief Retrieve the Favorites playlist.
 * 
 * Fetches all songs from the LibraryController and filters them using
 * the PlaylistManager to find favorites.
 * 
 * @return Playlist containing favorited songs.
 */
Playlist PlaylistController::getFavoritesPlaylist() {
    if (manager_ && libraryController_) {
        // Get all raw songs from library (Service layer or via Controller)
        // Optimization: LibraryController already has a cache sometimes, 
        // but here we need to pass DTOs to PlaylistManager to let it filter.
        
        // Option 1: Convert all MediaFileMetadata back to DTO (Expensive?)
        // Option 2: Ask LibraryController for raw DTOs (if exposed) - Currently not exposed.
        
        // Let's use the robust way: Model -> DTO -> Service -> Filtered DTO -> Model
        auto allMediaSongs = libraryController_->getAllSongs();
        std::vector<Core::FileDTO> allDtoSongs;
        allDtoSongs.reserve(allMediaSongs.size());
        for (const auto& m : allMediaSongs) {
            allDtoSongs.push_back(m.toFileDTO());
        }
        
        Core::Playlist coreFav = manager_->getFavoritesPlaylist(allDtoSongs);
        return Playlist(coreFav);
    }
    return Playlist();
}

std::vector<MediaFileMetadata> PlaylistController::getHistory() {
    std::vector<MediaFileMetadata> result;
    if (manager_) {
        auto coreHistory = manager_->getHistory();
        result.reserve(coreHistory.size());
        for (const auto& dto : coreHistory) {
            result.emplace_back(dto);
        }
    }
    return result;
}

void PlaylistController::createPlaylist(const std::string& name) {
    if (manager_) {
        manager_->createPlaylist(name);
    }
}

void PlaylistController::createSmartPlaylist(const std::string& name, const std::string& type, const std::string& value) {
    if (manager_ && libraryController_) {
        auto allMediaSongs = libraryController_->getAllSongs();
        std::vector<Core::FileDTO> allDtoSongs;
        allDtoSongs.reserve(allMediaSongs.size());
        for (const auto& m : allMediaSongs) {
            allDtoSongs.push_back(m.toFileDTO());
        }
        manager_->createSmartPlaylist(name, type, value, allDtoSongs);
    }
}

void PlaylistController::deletePlaylist(int id) {
    if (manager_) {
        manager_->deletePlaylist(id);
    }
}

void PlaylistController::renamePlaylist(int id, const std::string& newName) {
    if (manager_) {
        manager_->renamePlaylist(id, newName);
    }
}

void PlaylistController::addSongToPlaylist(int playlistId, const MediaFileMetadata& song) {
    if (manager_) {
        manager_->addSongToPlaylist(playlistId, song.toFileDTO());
    }
}

void PlaylistController::removeSongFromPlaylist(int playlistId, int index) {
    if (manager_) {
        manager_->removeSongFromPlaylist(playlistId, index);
    }
}

void PlaylistController::toggleFavorite(const MediaFileMetadata& song) {
    if (manager_) {
        manager_->toggleFavorite(song.getFilePath());
    }
}

bool PlaylistController::isFavorite(const std::string& filePath) {
    if (manager_) {
        return manager_->isFavorite(filePath);
    }
    return false;
}

void PlaylistController::clearHistory() {
    if (manager_) {
        manager_->clearHistory();
    }
}

bool PlaylistController::playlistNameExists(const std::string& name) {
    if (manager_) {
        return manager_->playlistNameExists(name);
    }
    return false;
}

} // namespace App
