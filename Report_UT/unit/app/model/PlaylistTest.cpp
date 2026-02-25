/**
 * @file PlaylistTest.cpp
 * @brief Unit tests for Playlist model class
 */

#include <gtest/gtest.h>
#include "app/model/Playlist.h"
#include "core/Types.h"

namespace App {
namespace Test {

class PlaylistTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
    
    Core::FileDTO createTestDTO(int id, const std::string& title) {
        Core::FileDTO dto;
        dto.id = id;
        dto.filePath = "/music/" + title + ".mp3";
        dto.fileName = title + ".mp3";
        dto.type = Core::MediaType::AUDIO;
        dto.metadata.title = title;
        dto.metadata.artist = "Artist";
        dto.metadata.durationSeconds = 180;
        return dto;
    }
};

// ===========================================
// Default Constructor Tests
// ===========================================

TEST_F(PlaylistTest, DefaultConstructor_InitializesWithDefaults) {
    Playlist playlist;
    
    EXPECT_EQ(playlist.getId(), -1);
    EXPECT_TRUE(playlist.getName().empty());
    EXPECT_TRUE(playlist.getCreatedAt().empty());
    EXPECT_TRUE(playlist.getUpdatedAt().empty());
    EXPECT_TRUE(playlist.getSongs().empty());
    EXPECT_EQ(playlist.getSongCount(), 0u);
}

// ===========================================
// Setter/Getter Tests
// ===========================================

TEST_F(PlaylistTest, SetId_GetId_ReturnsCorrectValue) {
    Playlist playlist;
    playlist.setId(42);
    EXPECT_EQ(playlist.getId(), 42);
}

TEST_F(PlaylistTest, SetName_GetName_ReturnsCorrectValue) {
    Playlist playlist;
    playlist.setName("My Favorites");
    EXPECT_EQ(playlist.getName(), "My Favorites");
}

TEST_F(PlaylistTest, SetCreatedAt_GetCreatedAt_ReturnsCorrectValue) {
    Playlist playlist;
    playlist.setCreatedAt("2024-01-15 10:30:00");
    EXPECT_EQ(playlist.getCreatedAt(), "2024-01-15 10:30:00");
}

TEST_F(PlaylistTest, SetUpdatedAt_GetUpdatedAt_ReturnsCorrectValue) {
    Playlist playlist;
    playlist.setUpdatedAt("2024-02-01 15:45:00");
    EXPECT_EQ(playlist.getUpdatedAt(), "2024-02-01 15:45:00");
}

TEST_F(PlaylistTest, SetSongs_GetSongs_ReturnsCorrectValue) {
    Playlist playlist;
    
    std::vector<MediaFileMetadata> songs;
    MediaFileMetadata song1;
    song1.setId(1);
    song1.setTitle("Song 1");
    songs.push_back(song1);
    
    MediaFileMetadata song2;
    song2.setId(2);
    song2.setTitle("Song 2");
    songs.push_back(song2);
    
    playlist.setSongs(songs);
    
    EXPECT_EQ(playlist.getSongs().size(), 2u);
    EXPECT_EQ(playlist.getSongs()[0].getTitle(), "Song 1");
    EXPECT_EQ(playlist.getSongs()[1].getTitle(), "Song 2");
}

// ===========================================
// Song Management Tests
// ===========================================

TEST_F(PlaylistTest, AddSong_IncreasesCount) {
    Playlist playlist;
    
    MediaFileMetadata song;
    song.setTitle("New Song");
    
    EXPECT_EQ(playlist.getSongCount(), 0u);
    playlist.addSong(song);
    EXPECT_EQ(playlist.getSongCount(), 1u);
}

TEST_F(PlaylistTest, AddSong_MultipleTimes_AllSongsAdded) {
    Playlist playlist;
    
    for (int i = 0; i < 5; ++i) {
        MediaFileMetadata song;
        song.setId(i);
        song.setTitle("Song " + std::to_string(i));
        playlist.addSong(song);
    }
    
    EXPECT_EQ(playlist.getSongCount(), 5u);
    EXPECT_EQ(playlist.getSongs()[3].getTitle(), "Song 3");
}

TEST_F(PlaylistTest, ClearSongs_RemovesAllSongs) {
    Playlist playlist;
    
    for (int i = 0; i < 3; ++i) {
        MediaFileMetadata song;
        song.setId(i);
        playlist.addSong(song);
    }
    
    EXPECT_EQ(playlist.getSongCount(), 3u);
    playlist.clearSongs();
    EXPECT_EQ(playlist.getSongCount(), 0u);
    EXPECT_TRUE(playlist.getSongs().empty());
}

TEST_F(PlaylistTest, GetSongCount_ReturnsCorrectSize) {
    Playlist playlist;
    
    EXPECT_EQ(playlist.getSongCount(), 0u);
    
    MediaFileMetadata song;
    playlist.addSong(song);
    EXPECT_EQ(playlist.getSongCount(), 1u);
    
    playlist.addSong(song);
    playlist.addSong(song);
    EXPECT_EQ(playlist.getSongCount(), 3u);
}

// ===========================================
// Constructor from Core::Playlist Tests
// ===========================================

TEST_F(PlaylistTest, ConstructorFromCorePlaylist_CopiesAllFields) {
    Core::Playlist core;
    core.id = 100;
    core.name = "Core Playlist";
    core.createdAt = "2024-01-01";
    core.updatedAt = "2024-01-02";
    
    core.songs.push_back(createTestDTO(1, "Song A"));
    core.songs.push_back(createTestDTO(2, "Song B"));
    
    Playlist playlist(core);
    
    EXPECT_EQ(playlist.getId(), 100);
    EXPECT_EQ(playlist.getName(), "Core Playlist");
    EXPECT_EQ(playlist.getCreatedAt(), "2024-01-01");
    EXPECT_EQ(playlist.getUpdatedAt(), "2024-01-02");
    EXPECT_EQ(playlist.getSongCount(), 2u);
    EXPECT_EQ(playlist.getSongs()[0].getTitle(), "Song A");
    EXPECT_EQ(playlist.getSongs()[1].getTitle(), "Song B");
}

TEST_F(PlaylistTest, ConstructorFromCorePlaylist_EmptySongs_Works) {
    Core::Playlist core;
    core.id = 50;
    core.name = "Empty Playlist";
    
    Playlist playlist(core);
    
    EXPECT_EQ(playlist.getId(), 50);
    EXPECT_EQ(playlist.getSongCount(), 0u);
}

// ===========================================
// toCore Tests
// ===========================================

TEST_F(PlaylistTest, ToCore_ConvertsAllFields) {
    Playlist playlist;
    playlist.setId(200);
    playlist.setName("App Playlist");
    playlist.setCreatedAt("2024-03-01");
    playlist.setUpdatedAt("2024-03-02");
    
    MediaFileMetadata song1;
    song1.setId(1);
    song1.setFilePath("/music/song1.mp3");
    song1.setTitle("Song 1");
    song1.setMediaType(CustomMediaType::Audio);
    playlist.addSong(song1);
    
    MediaFileMetadata song2;
    song2.setId(2);
    song2.setFilePath("/music/song2.mp3");
    song2.setTitle("Song 2");
    song2.setMediaType(CustomMediaType::Audio);
    playlist.addSong(song2);
    
    Core::Playlist core = playlist.toCore();
    
    EXPECT_EQ(core.id, 200);
    EXPECT_EQ(core.name, "App Playlist");
    EXPECT_EQ(core.createdAt, "2024-03-01");
    EXPECT_EQ(core.updatedAt, "2024-03-02");
    EXPECT_EQ(core.songs.size(), 2u);
    EXPECT_EQ(core.songs[0].metadata.title, "Song 1");
    EXPECT_EQ(core.songs[1].metadata.title, "Song 2");
}

TEST_F(PlaylistTest, ToCore_EmptyPlaylist_Works) {
    Playlist playlist;
    playlist.setId(10);
    playlist.setName("Empty");
    
    Core::Playlist core = playlist.toCore();
    
    EXPECT_EQ(core.id, 10);
    EXPECT_EQ(core.name, "Empty");
    EXPECT_TRUE(core.songs.empty());
}

// ===========================================
// Round-trip Tests
// ===========================================

TEST_F(PlaylistTest, RoundTrip_PreservesData) {
    Core::Playlist original;
    original.id = 999;
    original.name = "Round Trip Playlist";
    original.createdAt = "2024-05-01";
    original.updatedAt = "2024-05-05";
    original.songs.push_back(createTestDTO(1, "Track 1"));
    original.songs.push_back(createTestDTO(2, "Track 2"));
    original.songs.push_back(createTestDTO(3, "Track 3"));
    
    Playlist entity(original);
    Core::Playlist converted = entity.toCore();
    
    EXPECT_EQ(converted.id, original.id);
    EXPECT_EQ(converted.name, original.name);
    EXPECT_EQ(converted.createdAt, original.createdAt);
    EXPECT_EQ(converted.updatedAt, original.updatedAt);
    EXPECT_EQ(converted.songs.size(), original.songs.size());
    
    for (size_t i = 0; i < original.songs.size(); ++i) {
        EXPECT_EQ(converted.songs[i].metadata.title, original.songs[i].metadata.title);
    }
}

} // namespace Test
} // namespace App
