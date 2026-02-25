#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <string>
#include <vector>

/**
 * @file Constants.h
 * @brief Global configuration constants for the Media Player application.
 *
 * Contains fixed values used throughout the application:
 * - Audio and volume configuration
 * - Pagination limits
 * - System file paths
 * - Serial (UART) communication settings
 * - Supported file extensions
 * - UI/Window defaults
 */
namespace Config {

// ============================================================================
// APPLICATION INFO
// ============================================================================

const std::string APP_NAME = "Media Player Linux";
const std::string APP_VERSION = "1.0.0";

// ============================================================================
// AUDIO & PLAYBACK [FR-PB-05]
// ============================================================================

constexpr int MAX_VOLUME = 100;         ///< Maximum volume level (UI scale).
constexpr int MIN_VOLUME = 0;           ///< Minimum volume level.
constexpr int DEFAULT_VOLUME = 50;      ///< Default volume on application startup.
constexpr int VOLUME_STEP = 5;          ///< Volume increment/decrement step size.

// SDL2 audio uses a 0–128 volume range internally
constexpr int MAX_VOLUME_SDL = 128;     ///< Maximum SDL2 volume value.

// Playback behavior settings
constexpr int SEEK_STEP_SECONDS = 5;    ///< Seek step size in seconds.
constexpr int REPLAY_THRESHOLD = 5;     ///< If position > 5s, "Previous" replays the current song [UC 5.2].

// ============================================================================
// PAGINATION [FR-FM-03]
// ============================================================================

constexpr int ITEMS_PER_PAGE = 25;      ///< Number of items per page (per SRS).
constexpr int MAX_HISTORY_ITEMS = 50;   ///< Maximum number of songs stored in history [PM-04].

// ============================================================================
// SYSTEM PATHS [NFR-04]
// ============================================================================

const std::string LOG_FILE_PATH = "media_player.log";       ///< Application log file path.
const std::string PLAYLIST_DIR = "data/playlists/";         ///< Directory for playlist storage.
const std::string CONFIG_FILE = "data/config.json";         ///< Application configuration file.
const std::string HISTORY_FILE = "data/history.json";       ///< Playback history file.
const std::string DATA_DIRECTORY = "data/";                  ///< Primary data directory.

// Default scanning paths [FBS-01]
const std::string DEFAULT_MUSIC_DIR = "/home/music";        ///< Default music directory.
const std::string USB_MOUNT_PATH = "/media";                ///< Base USB mount path.

// ============================================================================
// SERIAL / UART [NFR-01, HI-01]
// ============================================================================

const std::string SERIAL_PORT_PATH = "/dev/ttyACM0";        ///< Default serial port path.
constexpr int SERIAL_BAUD_RATE = 115200;                    ///< UART baud rate.
constexpr int SERIAL_DATA_BITS = 8;                         ///< Number of data bits.
constexpr int SERIAL_STOP_BITS = 1;                         ///< Number of stop bits.
constexpr int SERIAL_TIMEOUT_MS = 100;                      ///< Read timeout in milliseconds.

// Hardware protocol constants
constexpr uint8_t PACKET_START_BYTE = 0xAA;                 ///< Packet start marker byte.
constexpr uint8_t PACKET_END_BYTE = 0x55;                   ///< Packet end marker byte.
constexpr int MAX_PACKET_SIZE = 256;                        ///< Maximum packet size in bytes.

// Performance requirement [NFR-01]
constexpr int MAX_HARDWARE_LATENCY_MS = 200;                ///< Maximum acceptable hardware command latency (ms).

// ============================================================================
// LCD DISPLAY (S32K144) [HI-02]
// ============================================================================

constexpr int LCD_MAX_CHARS = 16;                           ///< Maximum characters per LCD line.
constexpr int LCD_LINES = 2;                                ///< Number of LCD lines.

// ============================================================================
// SUPPORTED FILE EXTENSIONS [FBS-04]
// ============================================================================

// Audio formats
const std::string EXT_MP3 = ".mp3";
const std::string EXT_WAV = ".wav";
const std::string EXT_FLAC = ".flac";
const std::string EXT_OGG = ".ogg";

// Video formats
const std::string EXT_MP4 = ".mp4";
const std::string EXT_MKV = ".mkv";
const std::string EXT_AVI = ".avi";

// Aggregate lists of supported file extensions
const std::vector<std::string> SUPPORTED_AUDIO_EXTENSIONS = {
    ".mp3", ".wav", ".flac", ".ogg"
};

const std::vector<std::string> SUPPORTED_VIDEO_EXTENSIONS = {
    ".mp4", ".mkv", ".avi"
};

const std::vector<std::string> SUPPORTED_EXTENSIONS = {
    ".mp3", ".wav", ".flac", ".ogg",    // Audio
    ".mp4", ".mkv", ".avi"              // Video
};

// ============================================================================
// UI / IMGUI
// ============================================================================

constexpr int DEFAULT_WINDOW_WIDTH = 1500;                  ///< Default window width in pixels.
constexpr int DEFAULT_WINDOW_HEIGHT = 900;                  ///< Default window height in pixels.
constexpr int MIN_WINDOW_WIDTH = 800;                       ///< Minimum allowed window width.
constexpr int MIN_WINDOW_HEIGHT = 600;                      ///< Minimum allowed window height.

} // namespace Config

#endif // CONSTANTS_H