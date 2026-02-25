#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "app/model/MediaLibraryModel.h"
#include "utils/StringUtils.h" // Needed for model logic

using namespace App;

class MediaLibraryModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        model = std::make_unique<MediaLibraryModel>();
    }

    void TearDown() override {
        model.reset();
    }

    std::unique_ptr<MediaLibraryModel> model;

    MediaFileMetadata createSong(const std::string& path, const std::string& title, 
                                 const std::string& artist, const std::string& album, 
                                 const std::string& genre = "Pop") {
        MediaFileMetadata song;
        song.setFilePath(path);
        song.setTitle(title);
        song.setArtist(artist);
        song.setAlbum(album);
        song.setGenre(genre);
        song.setDuration(180);
        song.setMediaType(App::CustomMediaType::Audio);
        return song;
    }
};

TEST_F(MediaLibraryModelTest, InitialState) {
    EXPECT_EQ(model->getSongCount(), 0);
    EXPECT_TRUE(model->getAllSongs().empty());
    EXPECT_TRUE(model->getAllArtists().empty());
    EXPECT_TRUE(model->getAllAlbums().empty());
    EXPECT_TRUE(model->getAllGenres().empty());
}

TEST_F(MediaLibraryModelTest, AddSong) {
    auto song = createSong("/music/song1.mp3", "Song 1", "Artist A", "Album X");
    model->addSong(song);

    EXPECT_EQ(model->getSongCount(), 1);
    EXPECT_EQ(model->getAllArtists().size(), 1);
    EXPECT_EQ(model->getAllAlbums().size(), 1);
    
    // Verify song data
    auto songs = model->getAllSongs();
    EXPECT_EQ(songs[0].getTitle(), "Song 1");
    // ID should be assigned automatically if < 0 (0 for first song)
    EXPECT_GE(songs[0].getId(), 0); 
}

TEST_F(MediaLibraryModelTest, AddSongsBatch) {
    std::vector<MediaFileMetadata> songs;
    songs.push_back(createSong("/music/s1.mp3", "S1", "A1", "AL1"));
    songs.push_back(createSong("/music/s2.mp3", "S2", "A2", "AL2"));
    
    model->addSongs(songs);
    EXPECT_EQ(model->getSongCount(), 2);
    EXPECT_EQ(model->getAllArtists().size(), 2);
}

TEST_F(MediaLibraryModelTest, SetSongs) {
    // Add initial song
    model->addSong(createSong("/music/old.mp3", "Old", "OldArtist", "OldAlbum"));
    
    // Set new list
    std::vector<MediaFileMetadata> newSongs;
    newSongs.push_back(createSong("/music/new.mp3", "New", "NewArtist", "NewAlbum"));
    
    model->setSongs(newSongs);
    
    EXPECT_EQ(model->getSongCount(), 1);
    EXPECT_EQ(model->getAllSongs()[0].getTitle(), "New");
    EXPECT_EQ(model->getAllArtists().size(), 1);
    EXPECT_EQ(model->getAllArtists()[0], "NewArtist");
}

TEST_F(MediaLibraryModelTest, Clear) {
    model->addSong(createSong("/music/s1.mp3", "S1", "A1", "AL1"));
    model->clear();
    EXPECT_EQ(model->getSongCount(), 0);
    EXPECT_TRUE(model->getAllArtists().empty());
}

TEST_F(MediaLibraryModelTest, GetSongByIndex) {
    model->addSong(createSong("/music/s1.mp3", "S1", "A1", "AL1"));
    
    auto s = model->getSongByIndex(0);
    EXPECT_EQ(s.getTitle(), "S1");
    
    auto invalid = model->getSongByIndex(99);
    EXPECT_EQ(invalid.getId(), -1);
}

TEST_F(MediaLibraryModelTest, GetSongByPath) {
    std::string path = "/music/s1.mp3";
    model->addSong(createSong(path, "S1", "A1", "AL1"));
    
    auto s = model->getSongByPath(path);
    EXPECT_EQ(s.getTitle(), "S1");
    
    auto invalid = model->getSongByPath("/invalid/path");
    EXPECT_EQ(invalid.getId(), -1);
}

TEST_F(MediaLibraryModelTest, Search) {
    model->addSong(createSong("/music/love.mp3", "Love Song", "Artist A", "Album X"));
    model->addSong(createSong("/music/hate.mp3", "Hate Song", "Artist B", "Album Y"));
    
    auto results = model->search("Love");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].getTitle(), "Love Song");
    
    // Case insensitive
    results = model->search("artist b");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].getArtist(), "Artist B");
    
    // Empty keyword returns all
    results = model->search("");
    EXPECT_EQ(results.size(), 2);
    
    // Search by filename
    results = model->search("hate.mp3");
    EXPECT_EQ(results.size(), 1);
}

TEST_F(MediaLibraryModelTest, RemoveSong) {
    std::string p1 = "/music/s1.mp3";
    std::string p2 = "/music/s2.mp3";
    model->addSong(createSong(p1, "S1", "A1", "AL1"));
    model->addSong(createSong(p2, "S2", "A1", "AL1"));
    
    EXPECT_TRUE(model->removeSong(p1));
    EXPECT_EQ(model->getSongCount(), 1);
    EXPECT_EQ(model->getAllSongs()[0].getFilePath(), p2);
    
    EXPECT_FALSE(model->removeSong("/non/existent"));
}

TEST_F(MediaLibraryModelTest, UpdateMetadata) {
    std::string path = "/music/s1.mp3";
    model->addSong(createSong(path, "Original", "Original Artist", "Album"));
    
    MediaFileMetadata newMeta;
    newMeta.setTitle("Updated");
    newMeta.setArtist("New Artist");
    newMeta.setAlbum("New Album");
    newMeta.setGenre("New Genre");
    newMeta.setDuration(200);
    newMeta.setMediaType(App::CustomMediaType::Audio);
    
    EXPECT_TRUE(model->updateSongMetadata(path, newMeta));
    
    auto s = model->getSongByPath(path);
    EXPECT_EQ(s.getTitle(), "Updated");
    EXPECT_EQ(s.getArtist(), "New Artist");
    
    // Indices should be updated
    auto artists = model->getAllArtists();
    EXPECT_EQ(artists.size(), 1);
    EXPECT_EQ(artists[0], "New Artist");
    
    EXPECT_FALSE(model->updateSongMetadata("/invalid", newMeta));
}

TEST_F(MediaLibraryModelTest, Pagination) {
    for (int i = 0; i < 50; i++) {
        model->addSong(createSong("/song" + std::to_string(i), "Song " + std::to_string(i), "A", "AL"));
    }
    
    EXPECT_EQ(model->getTotalPages(10), 5);
    EXPECT_EQ(model->getTotalPages(20), 3); // 20, 20, 10 -> 3 pages
    
    auto page1 = model->getPage(1, 10);
    EXPECT_EQ(page1.size(), 10);
    EXPECT_EQ(page1[0].getTitle(), "Song 0");
    
    auto page5 = model->getPage(5, 10);
    EXPECT_EQ(page5.size(), 10);
    EXPECT_EQ(page5[0].getTitle(), "Song 40");
    
    // Invalid page
    auto invalid = model->getPage(6, 10);
    EXPECT_TRUE(invalid.empty());
    
    // Invalid items per page
    EXPECT_EQ(model->getTotalPages(0), 0);
    EXPECT_TRUE(model->getPage(1, 0).empty());
}

TEST_F(MediaLibraryModelTest, FilterByType) {
    MediaFileMetadata audio = createSong("/a.mp3", "A", "A", "A");
    MediaFileMetadata video = createSong("/v.mp4", "V", "A", "A");
    video.setMediaType(App::CustomMediaType::Video);
    
    model->addSong(audio);
    model->addSong(video);
    
    auto audios = model->filterByType(App::CustomMediaType::Audio);
    EXPECT_EQ(audios.size(), 1);
    EXPECT_EQ(audios[0].getTitle(), "A");
    
    auto videos = model->filterByType(App::CustomMediaType::Video);
    EXPECT_EQ(videos.size(), 1);
    EXPECT_EQ(videos[0].getTitle(), "V");
}

TEST_F(MediaLibraryModelTest, FolderStructure) {
    // strict: addSong does not trigger buildFolderTree, must use addSongs or setSongs
    std::vector<MediaFileMetadata> songs;
    songs.push_back(createSong("/Music/Rock/s1.mp3", "S1", "A", "A"));
    songs.push_back(createSong("/Music/Pop/s2.mp3", "S2", "A", "A"));
    songs.push_back(createSong("/Music/Rock/Deep/s3.mp3", "S3", "A", "A"));
    model->addSongs(songs);
    
    auto root = model->getFolderTree();
    ASSERT_NE(root, nullptr);
    
    // Root should have 'Music'
    ASSERT_FALSE(root->getChildren().empty());
    
    // Find node logic test
    auto rockNode = model->findNodeByPath("/Music/Rock");
    ASSERT_NE(rockNode, nullptr);
    EXPECT_EQ(rockNode->getName(), "Rock");
    
    auto deepNode = model->findNodeByPath("/Music/Rock/Deep");
    ASSERT_NE(deepNode, nullptr);
    EXPECT_EQ(deepNode->getName(), "Deep");
    
    // Get songs by folder
    auto rockSongs = model->getSongsByFolder("/Music/Rock");
    // Should include Rock/s1.mp3 AND Rock/Deep/s3.mp3
    EXPECT_EQ(rockSongs.size(), 2);
    
    auto popSongs = model->getSongsByFolder("/Music/Pop");
    EXPECT_EQ(popSongs.size(), 1);
}

TEST_F(MediaLibraryModelTest, ComplexArtistSplit) {
    // strict: addSong does not trigger splitArtists, only rebuildIndices (via addSongs/setSongs) does.
    auto song = createSong("/path", "Title", "Artist A feat. Artist B", "Album");
    std::vector<MediaFileMetadata> songs = { song };
    model->addSongs(songs);
    
    auto artists = model->getAllArtists();
    // Logic in MediaLibraryModel splits " feat. "
    // Expect "Artist A" and "Artist B"
    EXPECT_EQ(artists.size(), 2);
    EXPECT_THAT(artists, ::testing::Contains("Artist A"));
    EXPECT_THAT(artists, ::testing::Contains("Artist B"));
    
    auto byA = model->getSongsByArtist("Artist A");
    EXPECT_EQ(byA.size(), 1);
    
    auto byB = model->getSongsByArtist("Artist B");
    EXPECT_EQ(byB.size(), 1);
}

// Add more edge cases for coverage
TEST_F(MediaLibraryModelTest, EmptyValues) {
    model->addSong(createSong("/path", "", "", ""));
    EXPECT_EQ(model->getAllArtists().size(), 0);
    EXPECT_EQ(model->getAllAlbums().size(), 0);
    EXPECT_EQ(model->getAllGenres().size(), 0);
}

TEST_F(MediaLibraryModelTest, CallbackNotify) {
    bool called = false;
    model->setOnLibraryChanged([&](){ called = true; });
    
    model->addSong(createSong("/path", "T", "A", "A"));
    EXPECT_TRUE(called);
}
