#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/core/PlaylistManager.h"
#include "mocks/MockPersistenceService.h"
#include "utils/StringUtils.h"

using namespace Service;
using namespace Core;
using ::testing::_;
using ::testing::Return;
using ::testing::NiceMock;

class PlaylistManagerTest : public ::testing::Test {
protected:
    std::shared_ptr<MockPersistenceService> mockPersistence;
    std::unique_ptr<PlaylistManager> manager;

    void SetUp() override {
        mockPersistence = std::make_shared<NiceMock<MockPersistenceService>>();
        manager = std::make_unique<PlaylistManager>(mockPersistence);
    }
    
    // Helper to create a song
    FileDTO createSong(int id, const std::string& title, const std::string& artist, const std::string& album) {
        FileDTO s;
        s.id = id;
        s.fileName = title + ".mp3";
        s.filePath = "/music/" + s.fileName;
        s.metadata.title = title;
        s.metadata.artist = artist;
        s.metadata.album = album;
        s.metadata.durationSeconds = 60;
        return s;
    }
};

TEST_F(PlaylistManagerTest, Initialize_LoadsData) {
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    playlists.push_back(p1);
    
    std::vector<FileDTO> history;
    std::vector<std::string> favorites = {"/path/to/fav"};
    
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    EXPECT_CALL(*mockPersistence, loadHistory()).WillOnce(Return(history));
    EXPECT_CALL(*mockPersistence, loadFavorites()).WillOnce(Return(favorites));
    
    EXPECT_TRUE(manager->initialize());
    
    auto resultPlaylists = manager->getAllPlaylists();
    EXPECT_EQ(resultPlaylists.size(), 1);
    EXPECT_EQ(resultPlaylists[0].name, "P1");
    
    auto resultFavs = manager->getFavorites();
    EXPECT_EQ(resultFavs.size(), 1);
    EXPECT_EQ(resultFavs[0], "/path/to/fav");
}

TEST_F(PlaylistManagerTest, Initialize_NoPersistence) {
    PlaylistManager pm(nullptr);
    EXPECT_FALSE(pm.initialize());
}

TEST_F(PlaylistManagerTest, CreatePlaylist) {
    EXPECT_CALL(*mockPersistence, getNextPlaylistId()).WillOnce(Return(2));
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(true));
    
    auto pl = manager->createPlaylist("New Playlist");
    EXPECT_EQ(pl.id, 2);
    EXPECT_EQ(pl.name, "New Playlist");
    
    auto retrieved = manager->getPlaylistById(2);
    EXPECT_EQ(retrieved.name, "New Playlist");
}

TEST_F(PlaylistManagerTest, DeletePlaylist) {
    // Setup initial state
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, deletePlaylistFile(1)).WillOnce(Return(true));
    
    EXPECT_TRUE(manager->deletePlaylist(1));
    EXPECT_EQ(manager->getAllPlaylists().size(), 0);
}

TEST_F(PlaylistManagerTest, DeletePlaylist_NotFound) {
    EXPECT_FALSE(manager->deletePlaylist(999));
}

TEST_F(PlaylistManagerTest, RenamePlaylist) {
    // Setup
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(true));
    
    EXPECT_TRUE(manager->renamePlaylist(1, "NewName"));
    
    auto pl = manager->getPlaylistById(1);
    EXPECT_EQ(pl.name, "NewName");
}

TEST_F(PlaylistManagerTest, RenamePlaylist_NotFound) {
    EXPECT_FALSE(manager->renamePlaylist(999, "NewName"));
}

TEST_F(PlaylistManagerTest, AddSongToPlaylist) {
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    FileDTO s = createSong(1, "S", "A", "A");
    
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(true));
    
    EXPECT_TRUE(manager->addSongToPlaylist(1, s));
    
    auto pl = manager->getPlaylistById(1);
    EXPECT_EQ(pl.songs.size(), 1);
    EXPECT_EQ(pl.songs[0].fileName, "S.mp3");
}

TEST_F(PlaylistManagerTest, RemoveSong) {
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    p1.songs.push_back(createSong(1, "S1", "A", "A"));
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(true));
    
    EXPECT_TRUE(manager->removeSongFromPlaylist(1, 0));
    
    auto pl = manager->getPlaylistById(1);
    EXPECT_TRUE(pl.songs.empty());
}

TEST_F(PlaylistManagerTest, MoveSong) {
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "P1";
    p1.songs.push_back(createSong(1, "S1", "A", "A"));
    p1.songs.push_back(createSong(2, "S2", "A", "A"));
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(true));
    
    // Move S1 (0) to 1
    EXPECT_TRUE(manager->moveSongInPlaylist(1, 0, 1));
    
    auto pl = manager->getPlaylistById(1);
    EXPECT_EQ(pl.songs[0].fileName, "S2.mp3");
    EXPECT_EQ(pl.songs[1].fileName, "S1.mp3");
}

TEST_F(PlaylistManagerTest, CreateSmartPlaylist) {
    EXPECT_CALL(*mockPersistence, getNextPlaylistId()).WillOnce(Return(3));
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).Times(2).WillRepeatedly(Return(true)); // Create + Update
    
    std::vector<FileDTO> allSongs;
    allSongs.push_back(createSong(1, "T1", "Artist A", "Album A"));
    allSongs.push_back(createSong(2, "T2", "Artist B", "Album B"));
    allSongs.push_back(createSong(3, "T3", "Artist A", "Album C"));

    auto pl = manager->createSmartPlaylist("SmartA", "artist", "Artist A", allSongs);
    
    EXPECT_EQ(pl.songs.size(), 2);
    EXPECT_EQ(pl.songs[0].metadata.title, "T1");
    EXPECT_EQ(pl.songs[1].metadata.title, "T3");
}

TEST_F(PlaylistManagerTest, Search) {
    std::vector<FileDTO> songs;
    songs.push_back(createSong(1, "Love", "The Beatles", "Album"));
    songs.push_back(createSong(2, "Hate", "Others", "Album"));
    
    auto results = manager->search(songs, "beatles");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].metadata.title, "Love");
    
    auto resultsEmpty = manager->search(songs, "");
    EXPECT_EQ(resultsEmpty.size(), 2);
}

TEST_F(PlaylistManagerTest, Sort) {
    std::vector<FileDTO> songs;
    songs.push_back(createSong(1, "Z", "A", "A"));
    songs.push_back(createSong(2, "A", "Z", "Z"));
    
    // Title ASC
    manager->sort(songs, SortCriteria::TITLE_ASC);
    EXPECT_EQ(songs[0].metadata.title, "A");
    EXPECT_EQ(songs[1].metadata.title, "Z");
    
    // Artist ASC
    manager->sort(songs, SortCriteria::ARTIST_ASC);
    EXPECT_EQ(songs[0].metadata.artist, "A"); // Z song has Artist A
    
    // Duration DESC
    songs[0].metadata.durationSeconds = 10;
    songs[1].metadata.durationSeconds = 100;
    manager->sort(songs, SortCriteria::DURATION_DESC);
    EXPECT_EQ(songs[0].metadata.durationSeconds, 100);

    // Album ASC
    manager->sort(songs, SortCriteria::ALBUM_ASC);
    // Album DESC
    manager->sort(songs, SortCriteria::ALBUM_DESC);
    // Artist DESC
    manager->sort(songs, SortCriteria::ARTIST_DESC);
    // Title DESC
    manager->sort(songs, SortCriteria::TITLE_DESC);
    // Date Added
    manager->sort(songs, SortCriteria::DATE_ADDED);
}

TEST_F(PlaylistManagerTest, CreateSmartPlaylist_Filters) {
    EXPECT_CALL(*mockPersistence, getNextPlaylistId()).WillRepeatedly(Return(1));
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillRepeatedly(Return(true));
    
    std::vector<FileDTO> allSongs;
    allSongs.push_back(createSong(1, "A", "Art1", "Alb1")); // Genre not in DTO helper? Utils check
    allSongs.back().metadata.genre = "Rock";
    allSongs.push_back(createSong(2, "B", "Art2", "Alb2"));
    allSongs.back().metadata.genre = "Pop";

    // Filter Album
    auto plAlb = manager->createSmartPlaylist("Alb", "album", "Alb1", allSongs);
    EXPECT_EQ(plAlb.songs.size(), 1);
    EXPECT_EQ(plAlb.songs[0].metadata.title, "A");

    // Filter Genre
    auto plGenre = manager->createSmartPlaylist("Gen", "genre", "Rock", allSongs);
    EXPECT_EQ(plGenre.songs.size(), 1);
    EXPECT_EQ(plGenre.songs[0].metadata.title, "A");
}

TEST_F(PlaylistManagerTest, GetLastError) {
    EXPECT_TRUE(manager->getLastError().empty());
    manager->deletePlaylist(999);
    EXPECT_FALSE(manager->getLastError().empty());
}

TEST_F(PlaylistManagerTest, PersistenceSaveFailure) {
    EXPECT_CALL(*mockPersistence, getNextPlaylistId()).WillOnce(Return(1));
    EXPECT_CALL(*mockPersistence, savePlaylist(_)).WillOnce(Return(false));
    
    manager->createPlaylist("Test");
    // It returns object but maybe logs error?
    // We can't easily check log without mocking Logger, but we can check if it didn't crash.
}


TEST_F(PlaylistManagerTest, HistoryValues) {
    std::vector<FileDTO> history;
    history.push_back(createSong(1, "H1", "A", "A"));
    EXPECT_CALL(*mockPersistence, loadHistory()).WillOnce(Return(history));
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, saveHistory(_)).WillOnce(Return(true));
    
    manager->addToHistory(createSong(2, "H2", "A", "A"));
    
    auto h = manager->getHistory();
    EXPECT_EQ(h.size(), 2);
    EXPECT_EQ(h[0].metadata.title, "H2"); // Newest first
    
    EXPECT_CALL(*mockPersistence, clearHistory()).WillOnce(Return(true));
    manager->clearHistory();
    EXPECT_TRUE(manager->getHistory().empty());
}

TEST_F(PlaylistManagerTest, FavoritesValues) {
    // Initial load empty
    manager->initialize();
    
    // Toggle ON
    EXPECT_CALL(*mockPersistence, saveFavorites(_)).WillOnce(Return(true));
    EXPECT_TRUE(manager->toggleFavorite("/p/s1.mp3"));
    EXPECT_TRUE(manager->isFavorite("/p/s1.mp3"));
    
    // Toggle OFF
    EXPECT_CALL(*mockPersistence, saveFavorites(_)).WillOnce(Return(true));
    EXPECT_FALSE(manager->toggleFavorite("/p/s1.mp3"));
    EXPECT_FALSE(manager->isFavorite("/p/s1.mp3"));
}

TEST_F(PlaylistManagerTest, GetFavoritesPlaylist) {
    manager->initialize();
    
    EXPECT_CALL(*mockPersistence, saveFavorites(_)).WillOnce(Return(true));
    manager->toggleFavorite("/music/s1.mp3");
    
    std::vector<FileDTO> allSongs;
    auto s1 = createSong(1, "S1", "A", "A");
    s1.filePath = "/music/s1.mp3";
    allSongs.push_back(s1);
    
    auto pl = manager->getFavoritesPlaylist(allSongs);
    EXPECT_EQ(pl.id, 0); // FAVORITES_PLAYLIST_ID
    EXPECT_EQ(pl.songs.size(), 1);
    EXPECT_EQ(pl.songs[0].metadata.title, "S1");
}

TEST_F(PlaylistManagerTest, PlaylistNameExists) {
    std::vector<Playlist> playlists;
    Playlist p1; p1.id = 1; p1.name = "Existing";
    playlists.push_back(p1);
    EXPECT_CALL(*mockPersistence, loadAllPlaylists()).WillOnce(Return(playlists));
    manager->initialize();
    
    EXPECT_TRUE(manager->playlistNameExists("existing")); // Case insensitive
    EXPECT_FALSE(manager->playlistNameExists("new"));
}
