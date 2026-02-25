CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -O0 -fprofile-arcs -ftest-coverage
# Include paths relative to build output directory (tests/build/target_name/)
INCLUDES = -I../../.. -I../../../include -I../../mocks/fake_sdl -I../..
LDFLAGS = -lgtest -lgtest_main -lgmock -lpthread -lgcov

BUILD_DIR = build

# Source files
SRC_DIR = ../src/app/model
UTILS_DIR = ../src/utils
SERVICE_CORE_DIR = ../src/service/core
SERVICE_IO_DIR = ../src/service/io
CONTROLLER_DIR = ../src/app/controller

# Include StringUtils.cpp because MediaLibraryModel depends on it
# Include MockLogger.cpp for App Logic tests
TYPE1_SRC = unit/app/model/AppConfigTest.cpp unit/app/model/MediaLibraryModelTest.cpp unit/app/model/PlaybackStateTest.cpp unit/app/model/MediaFileMetadataTest.cpp unit/app/model/PlaylistTest.cpp unit/utils/CommandLineTest.cpp mocks/MockLogger.cpp $(UTILS_DIR)/StringUtils.cpp $(UTILS_DIR)/CommandLine.cpp
TYPE1_APP = $(SRC_DIR)/AppConfig.cpp $(SRC_DIR)/MediaLibraryModel.cpp $(SRC_DIR)/PlaybackState.cpp $(SRC_DIR)/MediaFileMetadata.cpp $(SRC_DIR)/Playlist.cpp

# Include REAL Logger.cpp for Utils and Service tests
SERVICE_MULTIMEDIA_DIR = ../src/service/multimedia
TYPE2_SRC = unit/utils/LoggerTest.cpp unit/utils/StringUtilsTest.cpp unit/service/core/PersistenceServiceTest.cpp unit/service/core/PlaylistManagerTest.cpp unit/service/io/FileScannerTest.cpp unit/service/io/FileSystemServiceTest.cpp unit/service/io/TaglibMetadataTest.cpp unit/service/io/USBMonitorTest.cpp unit/service/io/LinuxSystemIOTest.cpp unit/service/multimedia/AudioEngineTest.cpp unit/service/multimedia/OpenGLVideoRendererTest.cpp unit/service/multimedia/VideoDecoderTest.cpp unit/service/multimedia/TextureServiceTest.cpp unit/service/io/UARTSerialManagerTest.cpp mocks/FFmpegMock.cpp mocks/OpenGLMock.cpp $(UTILS_DIR)/Logger.cpp $(UTILS_DIR)/StringUtils.cpp $(SERVICE_CORE_DIR)/PersistenceService.cpp $(SERVICE_CORE_DIR)/PlaylistManager.cpp $(SERVICE_IO_DIR)/FileScanner.cpp $(SERVICE_IO_DIR)/FileSystemService.cpp $(SERVICE_IO_DIR)/USBMonitor.cpp $(SERVICE_IO_DIR)/TaglibMetadata.cpp $(SERVICE_IO_DIR)/UARTSerialManager.cpp $(SERVICE_IO_DIR)/LinuxSystemIO.cpp $(SERVICE_MULTIMEDIA_DIR)/AudioEngine.cpp $(SERVICE_MULTIMEDIA_DIR)/OpenGLVideoRenderer.cpp $(SERVICE_MULTIMEDIA_DIR)/VideoDecoder.cpp $(SERVICE_MULTIMEDIA_DIR)/TextureService.cpp

# SystemController Test Sources
SYSTEM_CONTROLLER_TEST_SRC = unit/app/controller/SystemControllerTest.cpp mocks/LibraryControllerStub.cpp mocks/MockLogger.cpp $(CONTROLLER_DIR)/SystemController.cpp

# Output binaries
TARGET1 = test_runner
TARGET2 = utils_runner
TARGET3 = system_controller_test
TARGET4 = library_controller_test
TARGET5 = playlist_controller_test
TARGET6 = queue_controller_test
TARGET7 = history_manager_test
TARGET8 = playback_controller_test
TARGET9 = app_central_controller_test
TARGET10 = video_render_controller_test
TARGET11 = hardware_controller_test
TARGET12 = system_config_test

# SystemConfig Test Sources (separate to avoid escapeJson conflict)
SYSTEM_CONFIG_TEST_SRC = unit/app/model/SystemConfigTest.cpp mocks/MockLogger.cpp $(SRC_DIR)/SystemConfig.cpp

all: $(TARGET1) $(TARGET2) $(TARGET3) $(TARGET4) $(TARGET5) $(TARGET6) $(TARGET7) $(TARGET8) $(TARGET9) $(TARGET10) $(TARGET11) $(TARGET12)

$(TARGET1): $(TYPE1_SRC) $(TYPE1_APP)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

$(TARGET2): $(TYPE2_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

$(TARGET3): $(SYSTEM_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# LibraryController Test Sources
LIBRARY_CONTROLLER_TEST_SRC = unit/app/controller/LibraryControllerTest.cpp mocks/MockLogger.cpp $(CONTROLLER_DIR)/LibraryController.cpp $(SRC_DIR)/MediaLibraryModel.cpp $(SRC_DIR)/MediaFileMetadata.cpp $(UTILS_DIR)/StringUtils.cpp

$(TARGET4): $(LIBRARY_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# PlaylistController Test Sources
PLAYLIST_CONTROLLER_TEST_SRC = unit/app/controller/PlaylistControllerTest.cpp mocks/MockLogger.cpp mocks/PlaylistManagerStub.cpp mocks/LibraryControllerStub.cpp $(CONTROLLER_DIR)/PlaylistController.cpp $(SRC_DIR)/Playlist.cpp $(SRC_DIR)/MediaFileMetadata.cpp

$(TARGET5): $(PLAYLIST_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# QueueController Test Sources
QUEUE_CONTROLLER_TEST_SRC = unit/app/controller/playback/QueueControllerTest.cpp mocks/MockLogger.cpp ../src/app/controller/playback/QueueController.cpp

$(TARGET6): $(QUEUE_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# HistoryManager Test Sources
HISTORY_MANAGER_TEST_SRC = unit/app/controller/playback/HistoryManagerTest.cpp mocks/MockLogger.cpp ../src/app/controller/playback/HistoryManager.cpp ../src/service/core/PersistenceService.cpp ../src/utils/StringUtils.cpp

$(TARGET7): $(HISTORY_MANAGER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# Target 8: PlaybackController Test
PLAYBACK_CONTROLLER_TEST_SRC = unit/app/controller/playback/PlaybackControllerTest.cpp mocks/MockLogger.cpp ../src/app/controller/playback/PlaybackController.cpp ../src/app/controller/playback/HistoryManager.cpp ../src/service/core/PersistenceService.cpp ../src/utils/StringUtils.cpp ../src/app/model/PlaybackState.cpp

$(TARGET8): $(PLAYBACK_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# Target 9: AppCentralController Test
# Must link ALL concrete services and controllers because AppCentralController creates them.
APP_CENTRAL_TEST_SRC = unit/app/controller/AppCentralControllerTest.cpp mocks/MockLogger.cpp \
	../src/app/controller/AppCentralController.cpp \
	../src/service/io/FileSystemService.cpp \
	../src/service/io/TaglibMetadata.cpp \
	../src/service/io/FileScanner.cpp \
	../src/service/io/USBMonitor.cpp \
	../src/service/io/UARTSerialManager.cpp \
	../src/service/io/LinuxSystemIO.cpp \
	../src/service/core/PlaylistManager.cpp \
	../src/service/core/PersistenceService.cpp \
	../src/service/multimedia/AudioEngine.cpp \
	../src/service/multimedia/VideoDecoder.cpp \
	../src/service/multimedia/TextureService.cpp \
	../src/service/multimedia/OpenGLVideoRenderer.cpp \
	../src/app/controller/SystemController.cpp \
	../src/app/controller/LibraryController.cpp \
	../src/app/model/MediaLibraryModel.cpp \
	../src/app/model/MediaFileMetadata.cpp \
	../src/app/model/Playlist.cpp \
	../src/app/controller/PlaylistController.cpp \
	../src/app/controller/playback/QueueController.cpp \
	../src/app/model/PlaybackState.cpp \
	../src/app/controller/playback/PlaybackController.cpp \
	../src/app/controller/playback/HistoryManager.cpp \
	../src/app/controller/VideoRenderController.cpp \
	../src/app/controller/HardwareController.cpp \
	../src/utils/StringUtils.cpp \
	mocks/fake_sdl/FakeSDL.cpp \
	mocks/FFmpegMock.cpp \
	mocks/OpenGLMock.cpp

$(TARGET9): $(APP_CENTRAL_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# Target 10: VideoRenderController Test
VIDEO_RENDER_CONTROLLER_TEST_SRC = unit/app/controller/VideoRenderControllerTest.cpp \
	mocks/MockVideoDecoder.cpp \
	mocks/MockPlaybackController.cpp \
	mocks/fake_sdl/FakeSDL.cpp \
	mocks/MockLogger.cpp \
	mocks/FFmpegMock.cpp \
	../src/app/controller/VideoRenderController.cpp \
	$(SRC_DIR)/PlaybackState.cpp

$(TARGET10): $(VIDEO_RENDER_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) -fno-exceptions $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

# Target 11: HardwareController Test
HARDWARE_CONTROLLER_TEST_SRC = unit/app/controller/HardwareControllerTest.cpp \
	mocks/MockLogger.cpp \
	../src/app/controller/HardwareController.cpp \
	../src/service/io/UARTSerialManager.cpp \
	../src/service/io/LinuxSystemIO.cpp \
	../src/app/controller/playback/PlaybackController.cpp \
	../src/app/controller/playback/HistoryManager.cpp \
	../src/app/controller/playback/QueueController.cpp \
	../src/service/core/PersistenceService.cpp \
	../src/app/model/PlaybackState.cpp \
	../src/utils/StringUtils.cpp

$(TARGET11): $(HARDWARE_CONTROLLER_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

$(TARGET12): $(SYSTEM_CONFIG_TEST_SRC)
	mkdir -p $(BUILD_DIR)/$@
	cd $(BUILD_DIR)/$@ && $(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $(addprefix ../../, $^) $(LDFLAGS)

run: all
	./$(BUILD_DIR)/$(TARGET5)/$(TARGET5)
	./$(BUILD_DIR)/$(TARGET6)/$(TARGET6)
	./$(BUILD_DIR)/$(TARGET10)/$(TARGET10)
	./$(BUILD_DIR)/$(TARGET11)/$(TARGET11)

clean:
	rm -rf $(BUILD_DIR) coverage.info coverage_report data media_player.log *.gcno *.gcda *.gcov $(TARGET1) $(TARGET2) $(TARGET3) $(TARGET4) $(TARGET5) $(TARGET6) $(TARGET7) $(TARGET8) $(TARGET9) $(TARGET10) $(TARGET11) build_debug.txt build_log.txt

video_render_controller_test: $(TARGET10)

coverage: all
	./$(BUILD_DIR)/$(TARGET1)/$(TARGET1) || true
	./$(BUILD_DIR)/$(TARGET2)/$(TARGET2) || true
	./$(BUILD_DIR)/$(TARGET3)/$(TARGET3) || true
	./$(BUILD_DIR)/$(TARGET4)/$(TARGET4) || true
	./$(BUILD_DIR)/$(TARGET5)/$(TARGET5) || true
	./$(BUILD_DIR)/$(TARGET6)/$(TARGET6) || true
	./$(BUILD_DIR)/$(TARGET7)/$(TARGET7) || true
	./$(BUILD_DIR)/$(TARGET8)/$(TARGET8) || true
	./$(BUILD_DIR)/$(TARGET9)/$(TARGET9) || true
	./$(BUILD_DIR)/$(TARGET10)/$(TARGET10) || true
	./$(BUILD_DIR)/$(TARGET11)/$(TARGET11) || true
	./$(BUILD_DIR)/$(TARGET12)/$(TARGET12) || true
	lcov --capture --directory $(BUILD_DIR) --output-file $(BUILD_DIR)/coverage.info --rc lcov_branch_coverage=1 --ignore-errors mismatch --ignore-errors strict
	lcov --remove $(BUILD_DIR)/coverage.info '/usr/*' '*/googletest/*' '*/mocks/*' '*/tests/*' '*/include/*' '*.h' --output-file $(BUILD_DIR)/coverage_filtered.info --rc lcov_branch_coverage=1 --ignore-errors unused
	genhtml $(BUILD_DIR)/coverage_filtered.info --output-directory $(BUILD_DIR)/coverage_report --branch-coverage
	@echo "Coverage report generated at $(BUILD_DIR)/coverage_report/index.html"
