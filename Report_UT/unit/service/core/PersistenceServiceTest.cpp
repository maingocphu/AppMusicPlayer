#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/core/PersistenceService.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace Service;
using namespace Core;

class PersistenceServiceTest : public ::testing::Test {
protected:
    std::string testDir = "tests/data_test";
    PersistenceService* service;

    void SetUp() override {
        // Clean up any existing test data
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
        service = new PersistenceService();
        service->initialize(testDir);
    }

    void TearDown() override {
        delete service;
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
    }
};

TEST_F(PersistenceServiceTest, InitializeCreatesDirectories) {
    EXPECT_TRUE(fs::exists(testDir));
    EXPECT_TRUE(fs::exists(testDir + "/playlists"));
}

TEST_F(PersistenceServiceTest, SaveAndLoadSettings) {
    AppSettings settings;
    settings.lastVolume = 80;
    settings.lastRepeatMode = RepeatMode::REPEAT_ONE;
    settings.darkMode = false;

    EXPECT_TRUE(service->saveSettings(settings));

    AppSettings loaded = service->loadSettings();
    EXPECT_EQ(loaded.lastVolume, 80);
    EXPECT_EQ(loaded.lastRepeatMode, RepeatMode::REPEAT_ONE);
    EXPECT_FALSE(loaded.darkMode);
}

TEST_F(PersistenceServiceTest, LoadMissingSettingsReturnsDefaults) {
    // No save called
    AppSettings loaded = service->loadSettings();
    EXPECT_EQ(loaded.lastVolume, 50); // Default
    EXPECT_TRUE(loaded.darkMode);    // Default
}

TEST_F(PersistenceServiceTest, SaveAndLoadPlaylist) {
    Playlist pl;
    pl.id = 1;
    pl.name = "Test Playlist";
    
    FileDTO song;
    song.id = 100;
    song.filePath = "/music/song.mp3";
    song.metadata.title = "Title";
    pl.songs.push_back(song);

    EXPECT_TRUE(service->savePlaylist(pl));

    auto loadedOpt = service->loadPlaylist(1);
    ASSERT_TRUE(loadedOpt.has_value());
    EXPECT_EQ(loadedOpt->name, "Test Playlist");
    ASSERT_EQ(loadedOpt->songs.size(), 1);
    EXPECT_EQ(loadedOpt->songs[0].filePath, "/music/song.mp3");
}

TEST_F(PersistenceServiceTest, LoadAllPlaylists) {
    Playlist p1; p1.id = 1; p1.name = "P1";
    Playlist p2; p2.id = 2; p2.name = "P2";

    service->savePlaylist(p1);
    service->savePlaylist(p2);

    auto playlists = service->loadAllPlaylists();
    EXPECT_EQ(playlists.size(), 2);
}

TEST_F(PersistenceServiceTest, DeletePlaylist) {
    Playlist p1; p1.id = 1; p1.name = "P1";
    service->savePlaylist(p1);
    EXPECT_TRUE(fs::exists(testDir + "/playlists/1.json"));

    EXPECT_TRUE(service->deletePlaylistFile(1));
    EXPECT_FALSE(fs::exists(testDir + "/playlists/1.json"));
    
    EXPECT_FALSE(service->deletePlaylistFile(999)); // Missing
}

TEST_F(PersistenceServiceTest, NextPlaylistId) {
    // Should start at 1 if empty
    // But initialize() scans dir.
    // If we manipulate files manually before init?
    // Here service is already init.
    // Let's create a file manually "5.json"
    
    std::ofstream f(testDir + "/playlists/5.json");
    f << "{}";
    f.close();
    
    // Re-initialize to scan
    service->initialize(testDir);
    EXPECT_EQ(service->getNextPlaylistId(), 6);
}

TEST_F(PersistenceServiceTest, SaveAndLoadHistory) {
    std::vector<FileDTO> history;
    FileDTO s1; s1.id = 1; s1.filePath = "/a.mp3";
    history.push_back(s1);

    EXPECT_TRUE(service->saveHistory(history));

    auto loaded = service->loadHistory();
    ASSERT_EQ(loaded.size(), 1);
    EXPECT_EQ(loaded[0].filePath, "/a.mp3");
}

TEST_F(PersistenceServiceTest, AppendHistory) {
    FileDTO s1; s1.id = 1; s1.filePath = "/a.mp3";
    service->appendToHistory(s1);
    
    FileDTO s2; s2.id = 2; s2.filePath = "/b.mp3";
    service->appendToHistory(s2); // Should be first now

    auto loaded = service->loadHistory();
    ASSERT_EQ(loaded.size(), 2);
    EXPECT_EQ(loaded[0].filePath, "/b.mp3"); // Newest first
    EXPECT_EQ(loaded[1].filePath, "/a.mp3");
}

TEST_F(PersistenceServiceTest, ClearHistory) {
    FileDTO s1; s1.id = 1; s1.filePath = "/a.mp3";
    service->appendToHistory(s1);
    EXPECT_FALSE(service->loadHistory().empty());

    EXPECT_TRUE(service->clearHistory());
    EXPECT_TRUE(service->loadHistory().empty());
}

TEST_F(PersistenceServiceTest, SaveAndLoadFavorites) {
    std::vector<std::string> favs = {"/a.mp3", "/b.mp3"};
    EXPECT_TRUE(service->saveFavorites(favs));

    auto loaded = service->loadFavorites();
    ASSERT_EQ(loaded.size(), 2);
    EXPECT_EQ(loaded[0], "/a.mp3");
    EXPECT_EQ(loaded[1], "/b.mp3");
}

TEST_F(PersistenceServiceTest, UtilityMethods) {
    EXPECT_TRUE(service->createDirectory(testDir + "/subdir"));
    EXPECT_TRUE(service->exists(testDir + "/subdir"));
    EXPECT_FALSE(service->exists(testDir + "/nonexistent"));
}

TEST_F(PersistenceServiceTest, JsonEscaping) {
    // Helper access via public struct saving? use Payload
    Playlist p;
    p.id = 1;
    p.name = "Name with \"quotes\" and \\slash";
    service->savePlaylist(p);

    auto loaded = service->loadPlaylist(1);
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->name, "Name with \"quotes\" and \\slash");
}

TEST_F(PersistenceServiceTest, LoadPlaylist_CorruptJson) {
    // Create a corrupt JSON file
    std::ofstream f(testDir + "/playlists/99.json");
    f << "{ this is not valid json }";
    f.close();

    auto loaded = service->loadPlaylist(99);
    EXPECT_FALSE(loaded.has_value());
    // Also triggers "catch" block in parsing
}

TEST_F(PersistenceServiceTest, LoadSettings_CorruptJson) {
    std::ofstream f(testDir + "/config.json");
    f << "BROKEN";
    f.close();

    AppSettings settings = service->loadSettings();
    EXPECT_EQ(settings.lastVolume, 50); // Should return defaults
}

TEST_F(PersistenceServiceTest, SavePlaylist_WriteError) {
    // Revoke write permissions
    fs::permissions(testDir + "/playlists", fs::perms::none);
    
    Playlist p; p.id = 1; p.name = "Fail";
    EXPECT_FALSE(service->savePlaylist(p));
    
    // Restore permissions for cleanup
    fs::permissions(testDir + "/playlists", fs::perms::all);
}

TEST_F(PersistenceServiceTest, LoadHistory_Corrupt) {
    std::ofstream f(testDir + "/history.json");
    f << "NOT JSON";
    f.close();
    
    auto hist = service->loadHistory();
    EXPECT_TRUE(hist.empty());
}

TEST_F(PersistenceServiceTest, JsonBoolParsing) {
    // Manually write a config with bools
    std::ofstream f(testDir + "/config.json");
    f << "{ \"darkMode\": true, \"someBool\": false }";
    f.close();
    
    auto s = service->loadSettings();
    EXPECT_TRUE(s.darkMode);
}

TEST_F(PersistenceServiceTest, JsonBoolParsing_False) {
    std::ofstream f(testDir + "/config.json");
    f << "{ \"darkMode\": false }";
    f.close();
    
    auto s = service->loadSettings();
    EXPECT_FALSE(s.darkMode);
}

