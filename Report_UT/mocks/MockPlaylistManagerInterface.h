#ifndef MOCK_PLAYLIST_MANAGER_INTERFACE_H
#define MOCK_PLAYLIST_MANAGER_INTERFACE_H

#include "include/core/Types.h"
// #include "include/service/model/Playlist.h" // Removed, Playlist is in Types.h
#include <vector>
#include <string>

// Forward declaration if needed, or include appropriate headers
namespace Service {
    class MockPlaylistManagerInterface {
    public:
        virtual ~MockPlaylistManagerInterface() = default;

        virtual std::vector<Core::Playlist> getAllPlaylists() = 0;
        virtual Core::Playlist getPlaylistById(int id) = 0;
        virtual Core::Playlist getFavoritesPlaylist(const std::vector<Core::FileDTO>& allSongs) = 0;
        virtual std::vector<Core::FileDTO> getHistory(int limit) = 0; // Default arg in source, explicit here
        virtual Core::Playlist createPlaylist(const std::string& name) = 0;
        virtual Core::Playlist createSmartPlaylist(const std::string& name, const std::string& type, const std::string& value, const std::vector<Core::FileDTO>& allSongs) = 0;
        virtual bool deletePlaylist(int id) = 0;
        virtual bool renamePlaylist(int id, const std::string& newName) = 0;
        virtual bool addSongToPlaylist(int playlistId, const Core::FileDTO& song) = 0;
        virtual bool removeSongFromPlaylist(int playlistId, int songIndex) = 0;
        virtual bool toggleFavorite(const std::string& filePath) = 0;
        virtual bool isFavorite(const std::string& filePath) = 0;
        virtual void clearHistory() = 0;
        virtual bool playlistNameExists(const std::string& name) = 0;
    };
}

extern Service::MockPlaylistManagerInterface* g_playlistManagerMock;

#endif // MOCK_PLAYLIST_MANAGER_INTERFACE_H
