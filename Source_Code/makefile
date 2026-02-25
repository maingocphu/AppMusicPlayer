# ==============================================================================
# Makefile for Media Player Linux
# ==============================================================================
# 
# Build Requirements:
# - GCC with C++17 support (g++ >= 7)
# - SDL2 & SDL2_mixer
# - TagLib
# - OpenGL
# - Dear ImGui (included as submodule in third_party/imgui)
#
# Usage:
#   make           - Build the application
#   make debug     - Build with debug symbols
#   make release   - Build with optimizations
#   make clean     - Remove build artifacts
#   make run       - Build and run
#   make install   - Install to /usr/local/bin
#
# ==============================================================================

# ------------------------------------------------------------------------------
# Project Configuration
# ------------------------------------------------------------------------------
PROJECT_NAME := media_player
VERSION := 1.0.0

# Directories
SRC_DIR := src
INCLUDE_DIR := include
BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj
BIN_DIR := $(BUILD_DIR)/bin

# Third-party (ImGui)
IMGUI_DIR := third_party/imgui
IMGUI_BACKENDS_DIR := $(IMGUI_DIR)/backends

# Output
TARGET := $(BIN_DIR)/$(PROJECT_NAME)

# ------------------------------------------------------------------------------
# Compiler Configuration
# ------------------------------------------------------------------------------
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -pipe -MMD -MP

# Include paths
INCLUDES := \
	-I. \
	-I$(INCLUDE_DIR) \
	-I$(IMGUI_DIR) \
	-I$(IMGUI_BACKENDS_DIR)

# SDL2 flags (using pkg-config)
SDL2_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_mixer 2>/dev/null || echo "-I/usr/include/SDL2")
SDL2_LIBS := $(shell pkg-config --libs sdl2 SDL2_mixer 2>/dev/null || echo "-lSDL2 -lSDL2_mixer")

# TagLib flags
TAGLIB_CFLAGS := $(shell pkg-config --cflags taglib 2>/dev/null || echo "")
TAGLIB_LIBS := $(shell pkg-config --libs taglib 2>/dev/null || echo "-ltag")

# FFmpeg flags
FFMPEG_CFLAGS := $(shell pkg-config --cflags libavformat libavcodec libswscale libswresample libavutil 2>/dev/null || echo "")
FFMPEG_LIBS := $(shell pkg-config --libs libavformat libavcodec libswscale libswresample libavutil 2>/dev/null || echo "-lavformat -lavcodec -lswscale -lswresample -lavutil")

# OpenGL flags
GL_LIBS := -lGL -ldl

# Pthread
PTHREAD_LIBS := -pthread

# Combined flags
CXXFLAGS += $(INCLUDES) $(SDL2_CFLAGS) $(TAGLIB_CFLAGS) $(FFMPEG_CFLAGS)
LDFLAGS := $(SDL2_LIBS) $(TAGLIB_LIBS) $(FFMPEG_LIBS) $(GL_LIBS) $(PTHREAD_LIBS)

# Preprocessor definitions
DEFINES := -DUSE_SDL2 -DUSE_TAGLIB -DUSE_FFMPEG

# ------------------------------------------------------------------------------
# Source Files
# ------------------------------------------------------------------------------

# Main entry point
MAIN_SRC := main.cpp

# Core sources
CORE_SRCS := \

# Service sources
SERVICE_SRCS := \
	$(SRC_DIR)/service/io/FileSystemService.cpp \
	$(SRC_DIR)/service/io/FileScanner.cpp \
	$(SRC_DIR)/service/io/USBMonitor.cpp \
	$(SRC_DIR)/service/io/TaglibMetadata.cpp \
	$(SRC_DIR)/service/io/LinuxSystemIO.cpp \
	$(SRC_DIR)/service/io/UARTSerialManager.cpp \
	$(SRC_DIR)/service/multimedia/AudioEngine.cpp \
	$(SRC_DIR)/service/multimedia/TextureService.cpp \
	$(SRC_DIR)/service/multimedia/VideoDecoder.cpp \
	$(SRC_DIR)/service/core/PersistenceService.cpp \
	$(SRC_DIR)/service/multimedia/OpenGLVideoRenderer.cpp \
	$(SRC_DIR)/service/core/PlaylistManager.cpp

# App Model sources
MODEL_SRCS := \
	$(SRC_DIR)/app/model/MediaFileMetadata.cpp \
	$(SRC_DIR)/app/model/MediaLibraryModel.cpp \
	$(SRC_DIR)/app/model/Playlist.cpp \
	$(SRC_DIR)/app/model/PlaybackState.cpp \
	$(SRC_DIR)/app/model/SystemConfig.cpp \
	$(SRC_DIR)/app/model/AppConfig.cpp

# App Controller sources
CONTROLLER_SRCS := \
	$(SRC_DIR)/app/controller/playback/PlaybackController.cpp \
	$(SRC_DIR)/app/controller/playback/QueueController.cpp \
	$(SRC_DIR)/app/controller/playback/HistoryManager.cpp \
	$(SRC_DIR)/app/controller/LibraryController.cpp \
	$(SRC_DIR)/app/controller/SystemController.cpp \
	$(SRC_DIR)/app/controller/VideoRenderController.cpp \
	$(SRC_DIR)/app/controller/HardwareController.cpp \
	$(SRC_DIR)/app/controller/PlaylistController.cpp \
	$(SRC_DIR)/app/controller/AppCentralController.cpp

# App View sources
VIEW_SRCS := \
	$(SRC_DIR)/app/view/windows/BaseSongListWindow.cpp \
	$(SRC_DIR)/app/view/windows/LibraryWindow.cpp \
	$(SRC_DIR)/app/view/windows/PlayerControlBar.cpp \
	$(SRC_DIR)/app/view/windows/MetadataWindow.cpp \
	$(SRC_DIR)/app/view/windows/QueueWindow.cpp \
	$(SRC_DIR)/app/view/windows/PlaylistWindow.cpp \
	$(SRC_DIR)/app/view/windows/SettingPanel.cpp \
	$(SRC_DIR)/app/view/windows/HistoryWindow.cpp \
	$(SRC_DIR)/app/view/windows/VideoPanel.cpp \
	$(SRC_DIR)/app/view/windows/USBWindow.cpp \
	$(SRC_DIR)/app/view/components/NotificationPopup.cpp \
	$(SRC_DIR)/app/view/MainWindow.cpp

# Utils sources (if any)
UTILS_SRCS := \
	$(SRC_DIR)/utils/Logger.cpp \
	$(SRC_DIR)/utils/StringUtils.cpp \
	$(SRC_DIR)/utils/CommandLine.cpp

# ImGui sources
IMGUI_SRCS := \
	$(IMGUI_DIR)/imgui.cpp \
	$(IMGUI_DIR)/imgui_demo.cpp \
	$(IMGUI_DIR)/imgui_draw.cpp \
	$(IMGUI_DIR)/imgui_tables.cpp \
	$(IMGUI_DIR)/imgui_widgets.cpp \
	$(IMGUI_BACKENDS_DIR)/imgui_impl_sdl2.cpp \
	$(IMGUI_BACKENDS_DIR)/imgui_impl_opengl3.cpp

# All sources combined
ALL_SRCS := \
	$(MAIN_SRC) \
	$(CORE_SRCS) \
	$(SERVICE_SRCS) \
	$(MODEL_SRCS) \
	$(CONTROLLER_SRCS) \
	$(VIEW_SRCS) \
	$(UTILS_SRCS) \
	$(IMGUI_SRCS)

# Object files
OBJS := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(ALL_SRCS))

# ------------------------------------------------------------------------------
# Build Targets
# ------------------------------------------------------------------------------

.PHONY: all debug release clean run install help dirs check-deps

# Default target
all: CXXFLAGS += -O2
all: dirs $(TARGET)
	@echo "Build complete: $(TARGET)"

# Debug build
debug: CXXFLAGS += -g -DDEBUG -O0
debug: dirs $(TARGET)
	@echo "Debug build complete: $(TARGET)"

# Release build
release: CXXFLAGS += -O3 -DNDEBUG -march=native
release: dirs $(TARGET)
	@echo "Release build complete: $(TARGET)"

# Create directories
dirs:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/service/io
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/service/multimedia
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/service/core
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/service/storage
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/app/model
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/app/controller/playback
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/app/view/windows
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/app/view/components
	@mkdir -p $(OBJ_DIR)/$(IMGUI_DIR)
	@mkdir -p $(OBJ_DIR)/$(IMGUI_BACKENDS_DIR)
	@mkdir -p $(OBJ_DIR)/$(SRC_DIR)/utils

# Link
$(TARGET): $(OBJS)
	@echo "Linking $(TARGET)..."
	$(CXX) $(CXXFLAGS) $(DEFINES) -o $@ $^ $(LDFLAGS)

# Compile source files
$(OBJ_DIR)/%.o: %.cpp
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEFINES) -c -o $@ $<

# Clean
clean:
	@echo "Cleaning..."
	rm -rf $(BUILD_DIR)

# Run
run:
	@$(MAKE) -j$(shell nproc) all
	@echo "Setting serial port permissions..."
	sudo chmod 666 /dev/ttyACM0 2>/dev/null || true
	@echo "Running $(PROJECT_NAME)..."
	./$(TARGET)

# Run with debug
run-debug: debug
	@echo "Running $(PROJECT_NAME) in debug mode..."
	./$(TARGET) -d

# Install
install: release
	@echo "Installing to /usr/local/bin..."
	sudo cp $(TARGET) /usr/local/bin/$(PROJECT_NAME)
	@echo "Installed!"

# Uninstall
uninstall:
	@echo "Uninstalling..."
	sudo rm -f /usr/local/bin/$(PROJECT_NAME)

# Check dependencies
check-deps:
	@echo "Checking dependencies..."
	@which pkg-config > /dev/null || echo "WARNING: pkg-config not found"
	@pkg-config --exists sdl2 && echo "✓ SDL2 found" || echo "✗ SDL2 NOT found"
	@pkg-config --exists SDL2_mixer && echo "✓ SDL2_mixer found" || echo "✗ SDL2_mixer NOT found"
	@pkg-config --exists taglib && echo "✓ TagLib found" || echo "✗ TagLib NOT found"
	@test -f $(IMGUI_DIR)/imgui.h && echo "✓ ImGui found" || echo "✗ ImGui NOT found in $(IMGUI_DIR)"
	@echo ""
	@echo "To install missing dependencies on Ubuntu/Debian:"
	@echo "  sudo apt install libsdl2-dev libsdl2-mixer-dev libtag1-dev"
	@echo ""
	@echo "To add ImGui:"
	@echo "  git submodule add https://github.com/ocornut/imgui.git third_party/imgui"

# Help
help:
	@echo "Media Player Linux - Build System"
	@echo "=================================="
	@echo ""
	@echo "Targets:"
	@echo "  all        - Build with standard optimizations (default)"
	@echo "  debug      - Build with debug symbols"
	@echo "  release    - Build with full optimizations"
	@echo "  clean      - Remove build artifacts"
	@echo "  run        - Build and run the application"
	@echo "  run-debug  - Build debug and run with -d flag"
	@echo "  install    - Install to /usr/local/bin"
	@echo "  uninstall  - Remove from /usr/local/bin"
	@echo "  check-deps - Check for required dependencies"
	@echo "  help       - Show this help message"
	@echo ""
	@echo "Configuration:"
	@echo "  CXX        = $(CXX)"
	@echo "  CXXFLAGS   = $(CXXFLAGS)"
	@echo "  Target     = $(TARGET)"

# ------------------------------------------------------------------------------
# Dependencies (auto-generated)
# ------------------------------------------------------------------------------
-include $(OBJS:.o=.d)

# Generate dependency files
# Dependency files are now generated during compilation with -MMD -MP flags
