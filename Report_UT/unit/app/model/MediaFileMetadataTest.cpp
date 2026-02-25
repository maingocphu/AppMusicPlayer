/**
 * @file MediaFileMetadataTest.cpp
 * @brief Unit tests for MediaFileMetadata model class
 */

#include <gtest/gtest.h>
#include "app/model/MediaFileMetadata.h"
#include "core/Types.h"

namespace App {
namespace Test {

class MediaFileMetadataTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

// ===========================================
// Default Constructor Tests
// ===========================================

TEST_F(MediaFileMetadataTest, DefaultConstructor_InitializesWithDefaults) {
    MediaFileMetadata meta;
    
    EXPECT_EQ(meta.getId(), -1);
    EXPECT_TRUE(meta.getTitle().empty());
    EXPECT_TRUE(meta.getArtist().empty());
    EXPECT_TRUE(meta.getAlbum().empty());
    EXPECT_TRUE(meta.getGenre().empty());
    EXPECT_TRUE(meta.getFilePath().empty());
    EXPECT_EQ(meta.getDuration(), 0);
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Unknown);
}

// ===========================================
// Setter/Getter Tests
// ===========================================

TEST_F(MediaFileMetadataTest, SetId_GetId_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setId(42);
    EXPECT_EQ(meta.getId(), 42);
}

TEST_F(MediaFileMetadataTest, SetTitle_GetTitle_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setTitle("Test Song");
    EXPECT_EQ(meta.getTitle(), "Test Song");
}

TEST_F(MediaFileMetadataTest, SetArtist_GetArtist_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setArtist("Test Artist");
    EXPECT_EQ(meta.getArtist(), "Test Artist");
}

TEST_F(MediaFileMetadataTest, SetAlbum_GetAlbum_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setAlbum("Test Album");
    EXPECT_EQ(meta.getAlbum(), "Test Album");
}

TEST_F(MediaFileMetadataTest, SetGenre_GetGenre_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setGenre("Rock");
    EXPECT_EQ(meta.getGenre(), "Rock");
}

TEST_F(MediaFileMetadataTest, SetFilePath_GetFilePath_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setFilePath("/path/to/song.mp3");
    EXPECT_EQ(meta.getFilePath(), "/path/to/song.mp3");
}

TEST_F(MediaFileMetadataTest, SetDuration_GetDuration_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    meta.setDuration(180);
    EXPECT_EQ(meta.getDuration(), 180);
}

TEST_F(MediaFileMetadataTest, SetMediaType_GetMediaType_ReturnsCorrectValue) {
    MediaFileMetadata meta;
    
    meta.setMediaType(CustomMediaType::Audio);
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Audio);
    
    meta.setMediaType(CustomMediaType::Video);
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Video);
    
    meta.setMediaType(CustomMediaType::Unknown);
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Unknown);
}

// ===========================================
// Constructor from FileDTO Tests
// ===========================================

TEST_F(MediaFileMetadataTest, ConstructorFromDTO_WithTitle_UsesTitle) {
    Core::FileDTO dto;
    dto.id = 10;
    dto.filePath = "/music/song.mp3";
    dto.fileName = "song.mp3";
    dto.type = Core::MediaType::AUDIO;
    dto.metadata.title = "My Song";
    dto.metadata.artist = "Artist";
    dto.metadata.album = "Album";
    dto.metadata.genre = "Jazz";
    dto.metadata.durationSeconds = 240;
    
    MediaFileMetadata meta(dto);
    
    EXPECT_EQ(meta.getId(), 10);
    EXPECT_EQ(meta.getTitle(), "My Song");
    EXPECT_EQ(meta.getArtist(), "Artist");
    EXPECT_EQ(meta.getAlbum(), "Album");
    EXPECT_EQ(meta.getGenre(), "Jazz");
    EXPECT_EQ(meta.getFilePath(), "/music/song.mp3");
    EXPECT_EQ(meta.getDuration(), 240);
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Audio);
}

TEST_F(MediaFileMetadataTest, ConstructorFromDTO_EmptyTitle_UsesFileName) {
    Core::FileDTO dto;
    dto.id = 5;
    dto.filePath = "/music/track.mp3";
    dto.fileName = "track.mp3";
    dto.metadata.title = "";  // Empty title
    dto.type = Core::MediaType::AUDIO;
    
    MediaFileMetadata meta(dto);
    
    EXPECT_EQ(meta.getTitle(), "track.mp3");
}

TEST_F(MediaFileMetadataTest, ConstructorFromDTO_EmptyTitleAndFileName_ExtractsFromPath) {
    Core::FileDTO dto;
    dto.id = 3;
    dto.filePath = "/music/folder/song.mp3";
    dto.fileName = "";  // Empty filename
    dto.metadata.title = "";  // Empty title
    dto.type = Core::MediaType::AUDIO;
    
    MediaFileMetadata meta(dto);
    
    EXPECT_EQ(meta.getTitle(), "song.mp3");
}

TEST_F(MediaFileMetadataTest, ConstructorFromDTO_VideoType_MapsCorrectly) {
    Core::FileDTO dto;
    dto.type = Core::MediaType::VIDEO;
    dto.metadata.title = "Video";
    
    MediaFileMetadata meta(dto);
    
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Video);
}

TEST_F(MediaFileMetadataTest, ConstructorFromDTO_UnknownType_MapsCorrectly) {
    Core::FileDTO dto;
    dto.type = Core::MediaType::UNKNOWN;
    dto.metadata.title = "Unknown";
    
    MediaFileMetadata meta(dto);
    
    EXPECT_EQ(meta.getMediaType(), CustomMediaType::Unknown);
}

// ===========================================
// toFileDTO Tests
// ===========================================

TEST_F(MediaFileMetadataTest, ToFileDTO_ConvertsCorrectly) {
    MediaFileMetadata meta;
    meta.setId(100);
    meta.setFilePath("/path/to/audio.mp3");
    meta.setTitle("Audio Title");
    meta.setArtist("Audio Artist");
    meta.setAlbum("Audio Album");
    meta.setGenre("Pop");
    meta.setDuration(300);
    meta.setMediaType(CustomMediaType::Audio);
    
    Core::FileDTO dto = meta.toFileDTO();
    
    EXPECT_EQ(dto.id, 100);
    EXPECT_EQ(dto.filePath, "/path/to/audio.mp3");
    EXPECT_EQ(dto.fileName, "audio.mp3");
    EXPECT_EQ(dto.metadata.title, "Audio Title");
    EXPECT_EQ(dto.metadata.artist, "Audio Artist");
    EXPECT_EQ(dto.metadata.album, "Audio Album");
    EXPECT_EQ(dto.metadata.genre, "Pop");
    EXPECT_EQ(dto.metadata.durationSeconds, 300);
    EXPECT_EQ(dto.type, Core::MediaType::AUDIO);
}

TEST_F(MediaFileMetadataTest, ToFileDTO_VideoType_ConvertsCorrectly) {
    MediaFileMetadata meta;
    meta.setFilePath("/videos/movie.mp4");
    meta.setMediaType(CustomMediaType::Video);
    
    Core::FileDTO dto = meta.toFileDTO();
    
    EXPECT_EQ(dto.type, Core::MediaType::VIDEO);
}

TEST_F(MediaFileMetadataTest, ToFileDTO_UnknownType_ConvertsCorrectly) {
    MediaFileMetadata meta;
    meta.setFilePath("/files/unknown.dat");
    meta.setMediaType(CustomMediaType::Unknown);
    
    Core::FileDTO dto = meta.toFileDTO();
    
    EXPECT_EQ(dto.type, Core::MediaType::UNKNOWN);
}

TEST_F(MediaFileMetadataTest, ToFileDTO_PathWithoutSlash_FileNameIsPath) {
    MediaFileMetadata meta;
    meta.setFilePath("simple_file.mp3");
    
    Core::FileDTO dto = meta.toFileDTO();
    
    EXPECT_EQ(dto.fileName, "simple_file.mp3");
}

// ===========================================
// Round-trip Tests (DTO -> Entity -> DTO)
// ===========================================

TEST_F(MediaFileMetadataTest, RoundTrip_PreservesData) {
    Core::FileDTO original;
    original.id = 999;
    original.filePath = "/round/trip.mp3";
    original.fileName = "trip.mp3";
    original.type = Core::MediaType::AUDIO;
    original.metadata.title = "Round Trip";
    original.metadata.artist = "Traveler";
    original.metadata.album = "Journey";
    original.metadata.genre = "Electronic";
    original.metadata.durationSeconds = 500;
    
    MediaFileMetadata entity(original);
    Core::FileDTO converted = entity.toFileDTO();
    
    EXPECT_EQ(converted.id, original.id);
    EXPECT_EQ(converted.filePath, original.filePath);
    EXPECT_EQ(converted.type, original.type);
    EXPECT_EQ(converted.metadata.title, original.metadata.title);
    EXPECT_EQ(converted.metadata.artist, original.metadata.artist);
    EXPECT_EQ(converted.metadata.durationSeconds, original.metadata.durationSeconds);
}

} // namespace Test
} // namespace App
