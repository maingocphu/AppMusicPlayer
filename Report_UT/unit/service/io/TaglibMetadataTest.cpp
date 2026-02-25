#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/io/TaglibMetadata.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace Service;
using namespace Core;

class TaglibMetadataTest : public ::testing::Test {
protected:
    TaglibMetadata metadataService;
    std::string testDir = "tests/meta_test";

    void SetUp() override {
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
        fs::create_directories(testDir);
    }

    void TearDown() override {
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
    }

    void createFile(const std::string& name) {
        std::ofstream f(testDir + "/" + name);
        f << "dummy content";
        f.close();
    }
};

TEST_F(TaglibMetadataTest, Extract_NotFound) {
    auto meta = metadataService.extractMetadata(testDir + "/missing.mp3");
    EXPECT_TRUE(meta.title.empty());
    EXPECT_FALSE(metadataService.getLastError().empty());
}

TEST_F(TaglibMetadataTest, Extract_Fallback_Simple) {
    createFile("SongTitle.mp3");
    auto meta = metadataService.extractMetadata(testDir + "/SongTitle.mp3");
    EXPECT_EQ(meta.title, "SongTitle");
    EXPECT_TRUE(meta.artist.empty());
}

TEST_F(TaglibMetadataTest, Extract_Fallback_ArtistTitle) {
    createFile("Artist Name - Song Title.mp3");
    auto meta = metadataService.extractMetadata(testDir + "/Artist Name - Song Title.mp3");
    EXPECT_EQ(meta.artist, "Artist Name");
    EXPECT_EQ(meta.title, "Song Title");
}

TEST_F(TaglibMetadataTest, Extract_Fallback_Underscores) {
    createFile("Song_Title_With_Underscores.mp3");
    auto meta = metadataService.extractMetadata(testDir + "/Song_Title_With_Underscores.mp3");
    EXPECT_EQ(meta.title, "Song Title With Underscores");
}

TEST_F(TaglibMetadataTest, Update_NotSupported) {
    createFile("test.mp3");
    MediaMetadata meta;
    meta.title = "New Title";
    
    EXPECT_FALSE(metadataService.updateMetadata(testDir + "/test.mp3", meta));
    EXPECT_FALSE(metadataService.updateField(testDir + "/test.mp3", "title", "New"));
    // Error message check?
}

TEST_F(TaglibMetadataTest, UpdateField_InvalidField) {
    EXPECT_FALSE(metadataService.updateField("any", "invalid_field", "val"));
}

TEST_F(TaglibMetadataTest, Getters_Default) {
    std::string path = testDir + "/test.mp3";
    createFile("test.mp3");
    
    // Without TagLib, these return 0/empty
    EXPECT_EQ(metadataService.getDuration(path), 0);
    EXPECT_EQ(metadataService.getBitrate(path), 0);
    EXPECT_EQ(metadataService.getSampleRate(path), 0);
    EXPECT_EQ(metadataService.getChannels(path), 0);
    EXPECT_TRUE(metadataService.extractCoverArt(path).empty());
    EXPECT_FALSE(metadataService.hasMetadata(path));
}

TEST_F(TaglibMetadataTest, FormatDuration) {
    EXPECT_EQ(metadataService.formatDuration(65), "01:05");
    EXPECT_EQ(metadataService.formatDuration(3665), "01:01:05");
}
