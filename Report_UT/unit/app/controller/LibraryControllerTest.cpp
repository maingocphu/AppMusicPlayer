#include "include/app/controller/LibraryController.h"
#include "include/app/model/MediaLibraryModel.h"
#include "tests/mocks/MockFileSystemService.h"
#include "tests/mocks/MockMetadataService.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <future>
#include <thread>
#include <chrono>

using namespace App;
using namespace Core;
using ::testing::Return;
using ::testing::_;
using ::testing::Invoke;
using ::testing::NiceMock;

class LibraryControllerTest : public ::testing::Test {
protected:
    std::shared_ptr<MediaLibraryModel> model;
    std::shared_ptr<NiceMock<MockFileSystemService>> mockFileService;
    std::shared_ptr<NiceMock<MockMetadataService>> mockMetadataService;
    std::shared_ptr<LibraryController> controller;

    void SetUp() override {
        model = std::make_shared<MediaLibraryModel>();
        mockFileService = std::make_shared<NiceMock<MockFileSystemService>>();
        mockMetadataService = std::make_shared<NiceMock<MockMetadataService>>();
        controller = std::make_shared<LibraryController>(model, mockFileService, mockMetadataService);
    }

    void TearDown() override {
        controller.reset();
        mockMetadataService.reset();
        mockFileService.reset();
        model.reset();
    }
    
    // Helper to create a FileDTO
    FileDTO createFileDTO(const std::string& path, MediaType type) {
        FileDTO dto;
        dto.filePath = path;
        dto.type = type;
        // Infer filename
        size_t lastSlash = path.find_last_of("/\\");
        dto.fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;
        return dto;
    }
};

TEST_F(LibraryControllerTest, Constructor_ShouldInitializeCorrectly) {
    EXPECT_FALSE(controller->isScanning());
    EXPECT_EQ(controller->getScanProgress(), 0.0f);
    EXPECT_EQ(controller->getLastScannedDirectory(), "");
}

TEST_F(LibraryControllerTest, ScanDirectory_NullFileService_ShouldReturnEmpty) {
    auto localController = std::make_shared<LibraryController>(model, nullptr, mockMetadataService);
    auto result = localController->scanDirectory("/test", true);
    EXPECT_EQ(result.songs.size(), 0);
}

TEST_F(LibraryControllerTest, ScanDirectory_Success_ShouldUpdateModel) {
    std::string dir = "/music";
    Core::ScanResult mockResult;
    mockResult.songs.push_back(createFileDTO("/music/song1.mp3", MediaType::AUDIO));
    mockResult.songs.push_back(createFileDTO("/music/song2.mp3", MediaType::AUDIO));
    mockResult.totalFiles = 2;
    mockResult.audioFiles = 2;

    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce(Return(mockResult));

    Core::MediaMetadata meta;
    meta.title = "Song Title";
    EXPECT_CALL(*mockMetadataService, extractMetadata(_))
        .WillRepeatedly(Return(meta));

    auto result = controller->scanDirectory(dir, true);
    
    EXPECT_EQ(result.songs.size(), 2);
    EXPECT_EQ(result.songs[0].metadata.title, "Song Title");
    
    // Verify Model Update
    EXPECT_EQ(model->getSongCount(), 2);
    EXPECT_EQ(model->getSongByIndex(0).getTitle(), "Song Title");
    EXPECT_EQ(controller->getLastScannedDirectory(), dir);
}

TEST_F(LibraryControllerTest, ScanDirectoryAsync_ShouldRunInBackground) {
    std::string dir = "/music";
    Core::ScanResult mockResult;
    mockResult.songs.push_back(createFileDTO("/music/s1.mp3", MediaType::AUDIO));
    
    std::promise<void> scanStarted;
    
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce([&](const std::string&, bool, Core::ScanProgressCallback cb) {
            scanStarted.set_value();
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); // Simulate work
            if(cb) cb(1, 1, "s1.mp3");
            return mockResult;
        });

    controller->scanDirectoryAsync(dir, true);
    
    // Wait for scan to start
    scanStarted.get_future().wait();
    EXPECT_TRUE(controller->isScanning());
    
    // Give time to finish
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Scanning should be done
    EXPECT_EQ(model->getSongCount(), 1);
}

TEST_F(LibraryControllerTest, CancelScan_ShouldSetFlag) {
    std::string dir = "/music";
    
    std::promise<void> scanStarted;
    
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce([&](const std::string&, bool, Core::ScanProgressCallback) {
            scanStarted.set_value();
            std::this_thread::sleep_for(std::chrono::milliseconds(200)); 
            return Core::ScanResult();
        });

    controller->scanDirectoryAsync(dir, true);
    scanStarted.get_future().wait();
    
    EXPECT_TRUE(controller->isScanning());
    controller->cancelScan();
    // Cannot easily verify internal cancelRequested_ flag directly without modifying code, 
    // but we can verify isScanning returns true until thread finishes
    
    // Wait for thread to finish
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    EXPECT_FALSE(controller->isScanning());
}

TEST_F(LibraryControllerTest, ScanProgress_ShouldUpdateProgress) {
    std::string dir = "/music";
    Core::ScanResult mockResult;
    
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce([&](const std::string&, bool, Core::ScanProgressCallback cb) {
            cb(50, 100, "curr");
            return mockResult; 
        });

    controller->scanDirectory(dir, true);
    EXPECT_NEAR(controller->getScanProgress(), 1.0f, 0.001f); // End of scan sets it to 1.0
}

TEST_F(LibraryControllerTest, ScanDirectoryForPreview_ShouldNotUpdateModel) {
    std::string dir = "/preview";
    Core::ScanResult mockResult;
    mockResult.songs.push_back(createFileDTO("/preview/p1.mp3", MediaType::AUDIO));
    
    EXPECT_CALL(*mockFileService, scanDirectory(dir, true))
        .WillOnce(Return(mockResult));
        
    EXPECT_CALL(*mockMetadataService, extractMetadata(_))
        .WillOnce(Return(Core::MediaMetadata()));

    auto result = controller->scanDirectoryForPreview(dir);
    
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(model->getSongCount(), 0); // Model should NOT be updated
}

TEST_F(LibraryControllerTest, ScanDirectoryForPreview_NullServices_ShouldReturnEmpty) {
    auto localController = std::make_shared<LibraryController>(model, nullptr, nullptr);
    auto result = localController->scanDirectoryForPreview("/test");
    EXPECT_TRUE(result.empty());
}

TEST_F(LibraryControllerTest, ExtractAllMetadata_ShouldUpdateModel) {
    MediaFileMetadata song1; song1.setFilePath("/a.mp3");
    MediaFileMetadata song2; song2.setFilePath("/b.mp3");
    model->addSong(song1);
    model->addSong(song2);

    Core::MediaMetadata meta1; meta1.title = "Title A";
    Core::MediaMetadata meta2; meta2.title = "Title B";

    EXPECT_CALL(*mockMetadataService, extractMetadata("/a.mp3")).WillOnce(Return(meta1));
    EXPECT_CALL(*mockMetadataService, extractMetadata("/b.mp3")).WillOnce(Return(meta2));

    controller->extractAllMetadata();
    
    // Wait a bit for thread
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_EQ(model->getSongByPath("/a.mp3").getTitle(), "Title A");
    EXPECT_EQ(model->getSongByPath("/b.mp3").getTitle(), "Title B");
}

TEST_F(LibraryControllerTest, ExtractAllMetadata_NullServices_ShouldReturn) {
    auto localController = std::make_shared<LibraryController>(nullptr, nullptr, nullptr);
    localController->extractAllMetadata(); // Should not crash
}

TEST_F(LibraryControllerTest, ExtractMetadata_SingleFile_ShouldDelegate) {
    Core::MediaMetadata meta;
    meta.title = "Single";
    EXPECT_CALL(*mockMetadataService, extractMetadata("/f.mp3")).WillOnce(Return(meta));
    
    auto result = controller->extractMetadata("/f.mp3");
    EXPECT_EQ(result.title, "Single");
}

TEST_F(LibraryControllerTest, DataAccess_PassThrough_ShouldDelegateToModel) {
    MediaFileMetadata s1; s1.setTitle("A"); s1.setArtist("Art1"); s1.setAlbum("Alb1");
    model->addSong(s1);

    EXPECT_EQ(controller->getAllSongs().size(), 1);
    EXPECT_EQ(controller->getSongCount(), 1);
    EXPECT_EQ(controller->getAllArtists().size(), 1);
    EXPECT_EQ(controller->getAllAlbums().size(), 1);
    
    EXPECT_EQ(controller->search("A").size(), 1);
    EXPECT_EQ(controller->getSongsByArtist("Art1").size(), 1);
    EXPECT_EQ(controller->getSongsByAlbum("Alb1").size(), 1);
}

TEST_F(LibraryControllerTest, ClearLibrary_ShouldClearModel) {
    MediaFileMetadata s1; 
    model->addSong(s1);
    EXPECT_EQ(model->getSongCount(), 1);
    
    controller->clearLibrary();
    EXPECT_EQ(model->getSongCount(), 0);
}

TEST_F(LibraryControllerTest, RefreshLibrary_ShouldRescan) {
    std::string dir = "/refresh";
    // First scan to set lastScannedDir
    Core::ScanResult res;
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce(Return(res));
    controller->scanDirectory(dir, true);
    
    // Refresh
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce(Return(res));
        
    controller->refreshLibrary();
    
    // Wait for async scan
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

TEST_F(LibraryControllerTest, GetSubDirectories_ShouldDelegate) {
    std::vector<std::string> dirs = {"d1", "d2"};
    EXPECT_CALL(*mockFileService, listDirectories("/root")).WillOnce(Return(dirs));
    
    auto result = controller->getSubDirectories("/root");
    EXPECT_EQ(result.size(), 2);
}

TEST_F(LibraryControllerTest, Callbacks_ShouldBeCalled) {
    bool progressCalled = false;
    bool completeCalled = false;
    
    controller->setOnScanProgress([&](int, int, const std::string&) { progressCalled = true; });
    controller->setOnScanComplete([&](const Core::ScanResult&) { completeCalled = true; });
    
    Core::ScanResult res;
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(_, _, _))
        .WillOnce([&](const std::string&, bool, Core::ScanProgressCallback cb) {
            cb(1, 1, "test");
            return res;
        });

    controller->scanDirectory("/test", false);
    
    EXPECT_TRUE(progressCalled);
    EXPECT_TRUE(completeCalled);
}

TEST_F(LibraryControllerTest, GetSongsByType_ShouldDelegate) {
    MediaFileMetadata s1; s1.setMediaType(CustomMediaType::Audio);
    MediaFileMetadata s2; s2.setMediaType(CustomMediaType::Video);
    model->addSong(s1);
    model->addSong(s2);
    
    auto audio = controller->getSongsByType(Core::MediaType::AUDIO);
    EXPECT_EQ(audio.size(), 1);
    
    auto video = controller->getSongsByType(Core::MediaType::VIDEO);
    EXPECT_EQ(video.size(), 1);
}

TEST_F(LibraryControllerTest, GetSongsByFolder_ShouldDelegate) {
     if(model) {
        MediaFileMetadata s1; s1.setFilePath("/root/a.mp3");
        model->addSong(s1);
        auto res = controller->getSongsByFolder("/root");
        EXPECT_EQ(res.size(), 1);
     }
}

TEST_F(LibraryControllerTest, DataAccess_NullModel_ShouldReturnDefaults) {
    auto localController = std::make_shared<LibraryController>(nullptr, nullptr, nullptr);
    
    EXPECT_TRUE(localController->getAllSongs().empty());
    EXPECT_EQ(localController->getSongCount(), 0);
    EXPECT_TRUE(localController->search("test").empty());
    EXPECT_TRUE(localController->getAllArtists().empty());
    EXPECT_TRUE(localController->getAllAlbums().empty());
    EXPECT_TRUE(localController->getAllGenres().empty()); // Now covered
    EXPECT_TRUE(localController->getSongsByArtist("a").empty());
    EXPECT_TRUE(localController->getSongsByAlbum("a").empty());
    EXPECT_TRUE(localController->getSongsByFolder("a").empty());
    EXPECT_TRUE(localController->getSongsByType(Core::MediaType::AUDIO).empty());
}

TEST_F(LibraryControllerTest, SubDirectories_NullService_ShouldReturnEmpty) {
    auto localController = std::make_shared<LibraryController>(nullptr, nullptr, nullptr);
    EXPECT_TRUE(localController->getSubDirectories("/").empty());
}

TEST_F(LibraryControllerTest, ScanDirectoryAsync_Restart_ShouldJoinPreviousThread) {
    std::string dir = "/music";
    Core::ScanResult mockResult;
    
    // First scan - keep it running
    std::promise<void> firstScanRunning;
    std::promise<void> permitFirstScanFinish;
    
    EXPECT_CALL(*mockFileService, scanDirectoryWithProgress(dir, true, _))
        .WillOnce([&](const std::string&, bool, Core::ScanProgressCallback) {
            firstScanRunning.set_value();
            permitFirstScanFinish.get_future().wait(); // Wait for signal
            return mockResult;
        })
        .WillOnce(Return(mockResult)); // Second scan immediately returns

    controller->scanDirectoryAsync(dir, true);
    firstScanRunning.get_future().wait();
    
    // Start second scan while first is running
    // This should trigger join() logic
    permitFirstScanFinish.set_value(); // Allow first to finish during join
    controller->scanDirectoryAsync(dir, true);
    
    // Wait for everything to settle
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

