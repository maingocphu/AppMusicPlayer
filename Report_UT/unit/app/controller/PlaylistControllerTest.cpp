#include "include/app/controller/PlaylistController.h"
#include "tests/mocks/MockPlaylistManager.h"
#include "tests/mocks/MockLibraryControllerInterface.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace App;
using namespace Service;
using ::testing::Return;
using ::testing::_;
using ::testing::NiceMock;
using ::testing::ContainerEq;

// Matcher for FileDTO comparison if needed, or just use simple types
// For vector<FileDTO>, we might need a custom matcher or assume simple struct equality if operator== works.
// FileDTO does not have operator==, so likely need to mock based on size or specific fields if strict.

class PlaylistControllerTest : public ::testing::Test {
protected:
    std::shared_ptr<NiceMock<MockPlaylistManager>> mockPlaylistManager;
    std::shared_ptr<NiceMock<MockLibraryController>> mockLibraryController;
    std::shared_ptr<PlaylistController> controller;

    // Real shared_ptrs to pass to constructor (which point to Stubs basically)
    // But wait, PlaylistController takes concrete classes. 
    // The Stub files will compile *instead* of real files. 
    // So we just pass std::make_shared<PlaylistManager>(nullptr) - args don't matter as stub ignores them 
    // or does minimal init.
    std::shared_ptr<Service::PlaylistManager> stubPlaylistManager;
    std::shared_ptr<App::LibraryController> stubLibraryController;

    void SetUp() override {
        mockPlaylistManager = std::make_shared<NiceMock<MockPlaylistManager>>();
        mockLibraryController = std::make_shared<NiceMock<MockLibraryController>>();
        
        // Set globals
        g_playlistManagerMock = mockPlaylistManager.get();
        g_libraryControllerMock = mockLibraryController.get();

        // Create instances of "Real" classes (which are actually Stubs logic-wise for methods we mocked)
        stubPlaylistManager = std::make_shared<Service::PlaylistManager>(nullptr);
        // LibraryController ctor in stub: (model, fileService, metadata)
        stubLibraryController = std::make_shared<App::LibraryController>(nullptr, nullptr, nullptr);

        controller = std::make_shared<PlaylistController>(stubPlaylistManager, stubLibraryController);
    }

    void TearDown() override {
        controller.reset();
        stubLibraryController.reset();
        stubPlaylistManager.reset();
        
        g_libraryControllerMock = nullptr;
        g_playlistManagerMock = nullptr;
    }
};

TEST_F(PlaylistControllerTest, GetAllPlaylists_ShouldDelegate) {
    std::vector<Core::Playlist> corePlaylists;
    corePlaylists.push_back({1, "P1", "", "", {}});
    
    EXPECT_CALL(*mockPlaylistManager, getAllPlaylists()).WillOnce(Return(corePlaylists));
    
    auto result = controller->getAllPlaylists();
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].getId(), 1);
    EXPECT_EQ(result[0].getName(), "P1");
}

TEST_F(PlaylistControllerTest, GetPlaylistById_ShouldDelegate) {
    Core::Playlist p1; p1.id = 10; p1.name = "Test";
    EXPECT_CALL(*mockPlaylistManager, getPlaylistById(10)).WillOnce(Return(p1));
    
    auto result = controller->getPlaylistById(10);
    EXPECT_EQ(result.getId(), 10);
    EXPECT_EQ(result.getName(), "Test");
}

TEST_F(PlaylistControllerTest, GetFavoritesPlaylist_ShouldDelegateWithSongs) {
    // 1. Mock LibraryController returning songs
    std::vector<MediaFileMetadata> librarySongs;
    MediaFileMetadata s1; s1.setId(100); s1.setFilePath("/music/s1.mp3");
    librarySongs.push_back(s1);

    EXPECT_CALL(*mockLibraryController, getAllSongs()).WillOnce(Return(librarySongs));

    // 2. Mock PlaylistManager receiving DTOs and returning Favorites
    Core::Playlist favPlaylist; 
    favPlaylist.id = Service::PlaylistManager::FAVORITES_PLAYLIST_ID;
    favPlaylist.name = "Favorites";
    
    // We expect getFavoritesPlaylist to be called with a vector of size 1
    EXPECT_CALL(*mockPlaylistManager, getFavoritesPlaylist(_))
        .WillOnce([&](const std::vector<Core::FileDTO>& dtos) {
            EXPECT_EQ(dtos.size(), 1);
            EXPECT_EQ(dtos[0].filePath, "/music/s1.mp3");
            return favPlaylist;
        });

    auto result = controller->getFavoritesPlaylist();
    EXPECT_EQ(result.getId(), Service::PlaylistManager::FAVORITES_PLAYLIST_ID);
    EXPECT_EQ(result.getName(), "Favorites");
}

TEST_F(PlaylistControllerTest, GetPlaylistById_FavoritesID_ShouldRoutesToGetFavorites) {
    // Calling getPlaylistById(FAVORITES_PLAYLIST_ID) should trigger getFavoritesPlaylist logic
    
    EXPECT_CALL(*mockLibraryController, getAllSongs()).WillOnce(Return(std::vector<MediaFileMetadata>{}));
    
    Core::Playlist fav; fav.id = 0;
    EXPECT_CALL(*mockPlaylistManager, getFavoritesPlaylist(_)).WillOnce(Return(fav));

    // It should NOT call getPlaylistById on manager
    EXPECT_CALL(*mockPlaylistManager, getPlaylistById(_)).Times(0);

    auto result = controller->getPlaylistById(0); // 0 is favorites
    EXPECT_EQ(result.getId(), 0);
}

TEST_F(PlaylistControllerTest, CreateSmartPlaylist_ShouldDelegate) {
     EXPECT_CALL(*mockLibraryController, getAllSongs()).WillOnce(Return(std::vector<MediaFileMetadata>{}));
     
     Core::Playlist newPl; newPl.name = "Smart";
     EXPECT_CALL(*mockPlaylistManager, createSmartPlaylist("Smart", "Artist", "Taylor", _))
        .WillOnce(Return(newPl));

     controller->createSmartPlaylist("Smart", "Artist", "Taylor");
}

TEST_F(PlaylistControllerTest, SimpleDelegations) {
    EXPECT_CALL(*mockPlaylistManager, createPlaylist("New")).WillOnce(Return(Core::Playlist()));
    controller->createPlaylist("New");

    EXPECT_CALL(*mockPlaylistManager, deletePlaylist(1)).WillOnce(Return(true));
    controller->deletePlaylist(1);

    EXPECT_CALL(*mockPlaylistManager, renamePlaylist(1, "Name")).WillOnce(Return(true));
    controller->renamePlaylist(1, "Name");

    MediaFileMetadata song; song.setFilePath("path");
    EXPECT_CALL(*mockPlaylistManager, addSongToPlaylist(1, _)).WillOnce(Return(true));
    controller->addSongToPlaylist(1, song);

    EXPECT_CALL(*mockPlaylistManager, removeSongFromPlaylist(1, 5)).WillOnce(Return(true));
    controller->removeSongFromPlaylist(1, 5);

    EXPECT_CALL(*mockPlaylistManager, toggleFavorite("path")).WillOnce(Return(true));
    controller->toggleFavorite(song);

    EXPECT_CALL(*mockPlaylistManager, isFavorite("path")).WillOnce(Return(true));
    EXPECT_TRUE(controller->isFavorite("path"));

    EXPECT_CALL(*mockPlaylistManager, clearHistory());
    controller->clearHistory();

    EXPECT_CALL(*mockPlaylistManager, playlistNameExists("Exists")).WillOnce(Return(true));
    EXPECT_TRUE(controller->playlistNameExists("Exists"));
    
    EXPECT_CALL(*mockPlaylistManager, getHistory(50)).WillOnce(Return(std::vector<Core::FileDTO>{}));
    controller->getHistory();
}

TEST_F(PlaylistControllerTest, NullManager_ShouldHandleGracefully) {
    auto localController = std::make_shared<PlaylistController>(nullptr, stubLibraryController);
    
    EXPECT_EQ(localController->getAllPlaylists().size(), 0);
    EXPECT_EQ(localController->getPlaylistById(1).getId(), -1);
    EXPECT_EQ(localController->getFavoritesPlaylist().getId(), -1);
    EXPECT_EQ(localController->getHistory().size(), 0);
    
    // Void methods shouldn't crash
    localController->createPlaylist("A");
    localController->createSmartPlaylist("A", "B", "C");
    localController->deletePlaylist(1);
    localController->renamePlaylist(1, "A");
    localController->addSongToPlaylist(1, MediaFileMetadata());
    localController->removeSongFromPlaylist(1, 1);
    localController->toggleFavorite(MediaFileMetadata());
    localController->clearHistory();
    
    EXPECT_FALSE(localController->isFavorite("A"));
    EXPECT_FALSE(localController->playlistNameExists("A"));
}
