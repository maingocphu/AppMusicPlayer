#ifndef MOCK_PLAYLIST_MANAGER_H
#define MOCK_PLAYLIST_MANAGER_H

#include "MockPlaylistManagerInterface.h"
#include <gmock/gmock.h>

// Implementation of the interface using GMock
namespace Service {
    class MockPlaylistManager : public MockPlaylistManagerInterface {
    public:
        MOCK_METHOD(std::vector<Core::Playlist>, getAllPlaylists, (), (override));
        MOCK_METHOD(Core::Playlist, getPlaylistById, (int), (override));
        MOCK_METHOD(Core::Playlist, getFavoritesPlaylist, (const std::vector<Core::FileDTO>&), (override));
        MOCK_METHOD(std::vector<Core::FileDTO>, getHistory, (int), (override));
        MOCK_METHOD(Core::Playlist, createPlaylist, (const std::string&), (override));
        MOCK_METHOD(Core::Playlist, createSmartPlaylist, (const std::string&, const std::string&, const std::string&, const std::vector<Core::FileDTO>&), (override));
        MOCK_METHOD(bool, deletePlaylist, (int), (override));
        MOCK_METHOD(bool, renamePlaylist, (int, const std::string&), (override));
        MOCK_METHOD(bool, addSongToPlaylist, (int, const Core::FileDTO&), (override));
        MOCK_METHOD(bool, removeSongFromPlaylist, (int, int), (override));
        MOCK_METHOD(bool, toggleFavorite, (const std::string&), (override));
        MOCK_METHOD(bool, isFavorite, (const std::string&), (override));
        MOCK_METHOD(void, clearHistory, (), (override));
        MOCK_METHOD(bool, playlistNameExists, (const std::string&), (override));
    };
}

#endif // MOCK_PLAYLIST_MANAGER_H
