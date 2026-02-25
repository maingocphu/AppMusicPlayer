#include "include/service/core/PersistenceService.h"
#include "include/core/Constants.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <regex>

namespace fs = std::filesystem;

namespace Service {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

PersistenceService::PersistenceService()
    : dataDirectory_("data")
    , nextPlaylistId_(1)
{
    Logger::getInstance().log(Logger::Level::INFO, "PersistenceService created");
}

PersistenceService::~PersistenceService() {
    Logger::getInstance().log(Logger::Level::INFO, "PersistenceService destroyed");
}

// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the persistence service.
 * 
 * Sets up the data directory structure, loading paths for playlists,
 * configuration, history, and favorites. Also determines the next
 * available playlist ID by scanning existing files.
 *
 * @param dataDirectory Path to the root data directory.
 * @return true if initialization was successful.
 */
bool PersistenceService::initialize(const std::string& dataDirectory) {
    std::lock_guard<std::mutex> lock(mutex_);

    dataDirectory_ = dataDirectory;
    playlistDir_ = dataDirectory_ + "/playlists";
    configFile_ = dataDirectory_ + "/config.json";
    historyFile_ = dataDirectory_ + "/history.json";
    favoritesFile_ = dataDirectory_ + "/favorites.json";

    // Create required directories
    if (!createDirectory(dataDirectory_)) {
        return false;
    }
    if (!createDirectory(playlistDir_)) {
        return false;
    }

    // Find the highest existing playlist ID for auto-increment
    nextPlaylistId_ = 1;
    try {
        for (const auto& entry : fs::directory_iterator(playlistDir_)) {
            if (entry.path().extension() == ".json") {
                std::string filename = entry.path().stem().string();
                try {
                    int id = std::stoi(filename);
                    if (id >= nextPlaylistId_) {
                        nextPlaylistId_ = id + 1;
                    }
                } catch (...) {
                    // Filename is not a number; skip
                }
            }
        }
    } catch (const fs::filesystem_error&) {
        // Empty directory or error; keep default value
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "PersistenceService initialized. Data dir: " + dataDirectory_ +
        ", Next playlist ID: " + std::to_string(nextPlaylistId_));

    return true;
}

// ============================================================================
// PLAYLIST PERSISTENCE [PM-03]
// ============================================================================

bool PersistenceService::savePlaylist(const Core::Playlist& playlist) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::string filePath = playlistDir_ + "/" + std::to_string(playlist.id) + ".json";
    std::string json = playlistToJson(playlist);

    if (!writeFile(filePath, json)) {
        return false;
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "Saved playlist: " + playlist.name + " (ID: " + std::to_string(playlist.id) + ")");
    return true;
}

std::optional<Core::Playlist> PersistenceService::loadPlaylist(int playlistId) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::string filePath = playlistDir_ + "/" + std::to_string(playlistId) + ".json";
    
    if (!exists(filePath)) {
        setError("Playlist file not found: " + filePath);
        return std::nullopt;
    }

    std::string content = readFile(filePath);
    if (content.empty()) {
        setError("Failed to read playlist file");
        return std::nullopt;
    }

    try {
        Core::Playlist playlist = jsonToPlaylist(content);
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Loaded playlist: " + playlist.name);
        return playlist;
    } catch (const std::exception& e) {
        setError("Failed to parse playlist: " + std::string(e.what()));
        return std::nullopt;
    }
}

std::vector<Core::Playlist> PersistenceService::loadAllPlaylists() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<Core::Playlist> playlists;

    try {
        for (const auto& entry : fs::directory_iterator(playlistDir_)) {
            if (entry.path().extension() == ".json") {
                std::string content = readFile(entry.path().string());
                if (!content.empty()) {
                    try {
                        Core::Playlist pl = jsonToPlaylist(content);
                        playlists.push_back(pl);
                    } catch (...) {
                        Logger::getInstance().log(Logger::Level::WARNING, 
                            "Failed to parse playlist: " + entry.path().string());
                    }
                }
            }
        }
    } catch (const fs::filesystem_error& e) {
        setError("Error reading playlist directory: " + std::string(e.what()));
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "Loaded " + std::to_string(playlists.size()) + " playlists");
    return playlists;
}

bool PersistenceService::deletePlaylistFile(int playlistId) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::string filePath = playlistDir_ + "/" + std::to_string(playlistId) + ".json";
    
    try {
        if (fs::exists(filePath)) {
            fs::remove(filePath);
            Logger::getInstance().log(Logger::Level::INFO, 
                "Deleted playlist ID: " + std::to_string(playlistId));
            return true;
        }
    } catch (const fs::filesystem_error& e) {
        setError("Failed to delete playlist: " + std::string(e.what()));
    }

    return false;
}

int PersistenceService::getNextPlaylistId() {
    std::lock_guard<std::mutex> lock(mutex_);
    return nextPlaylistId_++;
}

// ============================================================================
// APP SETTINGS
// ============================================================================

bool PersistenceService::saveSettings(const Core::AppSettings& settings) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::string json = settingsToJson(settings);
    if (!writeFile(configFile_, json)) {
        return false;
    }

    Logger::getInstance().log(Logger::Level::INFO, "Settings saved");
    return true;
}

Core::AppSettings PersistenceService::loadSettings() {
    std::lock_guard<std::mutex> lock(mutex_);

    Core::AppSettings settings;

    if (!exists(configFile_)) {
        Logger::getInstance().log(Logger::Level::INFO, 
            "No config file found, using defaults");
        return settings;
    }

    std::string content = readFile(configFile_);
    if (content.empty()) {
        return settings;
    }

    try {
        settings = jsonToSettings(content);
        Logger::getInstance().log(Logger::Level::DEBUG, "Settings loaded");
    } catch (...) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to parse config, using defaults");
    }

    return settings;
}

// ============================================================================
// HISTORY [PM-04]
// ============================================================================

bool PersistenceService::saveHistory(const std::vector<Core::FileDTO>& history) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream oss;
    oss << "{\n  \"history\": [\n";

    for (size_t i = 0; i < history.size(); i++) {
        oss << "    " << songToJson(history[i]);
        if (i < history.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }

    oss << "  ]\n}";

    if (!writeFile(historyFile_, oss.str())) {
        return false;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "History saved: " + std::to_string(history.size()) + " items");
    return true;
}

std::vector<Core::FileDTO> PersistenceService::loadHistory() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<Core::FileDTO> history;

    if (!exists(historyFile_)) {
        return history;
    }

    std::string content = readFile(historyFile_);
    if (content.empty()) {
        return history;
    }

    // Simple parsing: find all JSON objects within the "history" array
    // Format: {"filePath": "...", ...}
    std::regex songRegex(R"(\{[^}]+\})");
    std::sregex_iterator iter(content.begin(), content.end(), songRegex);
    std::sregex_iterator end;

    while (iter != end) {
        try {
            Core::FileDTO song = jsonToSong(iter->str());
            history.push_back(song);
        } catch (...) {
            // Skip invalid entries
        }
        ++iter;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "History loaded: " + std::to_string(history.size()) + " items");
    return history;
}

bool PersistenceService::appendToHistory(const Core::FileDTO& song) {
    // Load, append, trim, save
    std::vector<Core::FileDTO> history = loadHistory();
    
    // Insert at the beginning (newest first)
    history.insert(history.begin(), song);

    // Enforce maximum item count
    if (history.size() > Config::MAX_HISTORY_ITEMS) {
        history.resize(Config::MAX_HISTORY_ITEMS);
    }

    return saveHistory(history);
}

bool PersistenceService::clearHistory() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (exists(historyFile_)) {
        try {
            fs::remove(historyFile_);
            Logger::getInstance().log(Logger::Level::INFO, "History cleared");
            return true;
        } catch (const fs::filesystem_error& e) {
            setError("Failed to clear history: " + std::string(e.what()));
        }
    }
    return false;
}

// ============================================================================
// FAVORITES
// ============================================================================

bool PersistenceService::saveFavorites(const std::vector<std::string>& favoritePaths) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream oss;
    oss << "{\n  \"favorites\": [\n";

    for (size_t i = 0; i < favoritePaths.size(); i++) {
        oss << "    \"" << escapeJson(favoritePaths[i]) << "\"";
        if (i < favoritePaths.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }

    oss << "  ]\n}";

    if (!writeFile(favoritesFile_, oss.str())) {
        return false;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Favorites saved: " + std::to_string(favoritePaths.size()) + " items");
    return true;
}

std::vector<std::string> PersistenceService::loadFavorites() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::string> favorites;

    if (!exists(favoritesFile_)) {
        return favorites;
    }

    std::string content = readFile(favoritesFile_);
    if (content.empty()) {
        return favorites;
    }

    // Simple parsing: find all strings within the "favorites" array
    // Format: "path", ...
    size_t arrayStart = content.find("\"favorites\"");
    if (arrayStart == std::string::npos) return favorites;
    
    arrayStart = content.find('[', arrayStart);
    if (arrayStart == std::string::npos) return favorites;

    size_t currentPos = arrayStart + 1;
    while (currentPos < content.length()) {
        // Find opening quote
        size_t quoteStart = content.find('"', currentPos);
        if (quoteStart == std::string::npos) break;

        // Find closing quote
        size_t quoteEnd = quoteStart + 1;
        while (quoteEnd < content.length()) {
            if (content[quoteEnd] == '"' && content[quoteEnd - 1] != '\\') {
                break;
            }
            quoteEnd++;
        }
        
        if (quoteEnd >= content.length()) break;

        // Extract value
        std::string path = unescapeJson(content.substr(quoteStart + 1, quoteEnd - quoteStart - 1));
        favorites.push_back(path);

        currentPos = quoteEnd + 1;
        // Check finding next comma or end bracket? Not strictly needed for crude parsing
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Favorites loaded: " + std::to_string(favorites.size()) + " items");
    return favorites;
}

// ============================================================================
// UTILITY
// ============================================================================

bool PersistenceService::exists(const std::string& path) const {
    return fs::exists(path);
}

bool PersistenceService::createDirectory(const std::string& path) {
    try {
        if (fs::exists(path)) {
            return true;
        }
        return fs::create_directories(path);
    } catch (const fs::filesystem_error& e) {
        setError("Failed to create directory: " + std::string(e.what()));
        return false;
    }
}

std::string PersistenceService::getLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastError_;
}

// ============================================================================
// PRIVATE - FILE I/O
// ============================================================================

bool PersistenceService::writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) {
        setError("Cannot open file for writing: " + path);
        return false;
    }
    file << content;
    file.close();
    return true;
}

std::string PersistenceService::readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// ============================================================================
// PRIVATE - JSON SERIALIZATION (Simple implementation)
// ============================================================================

std::string PersistenceService::playlistToJson(const Core::Playlist& playlist) {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"id\": " << playlist.id << ",\n";
    oss << "  \"name\": \"" << escapeJson(playlist.name) << "\",\n";
    oss << "  \"createdAt\": \"" << escapeJson(playlist.createdAt) << "\",\n";
    oss << "  \"updatedAt\": \"" << escapeJson(playlist.updatedAt) << "\",\n";
    oss << "  \"songs\": [\n";

    for (size_t i = 0; i < playlist.songs.size(); i++) {
        oss << "    " << songToJson(playlist.songs[i]);
        if (i < playlist.songs.size() - 1) {
            oss << ",";
        }
        oss << "\n";
    }

    oss << "  ]\n";
    oss << "}";
    return oss.str();
}

Core::Playlist PersistenceService::jsonToPlaylist(const std::string& json) {
    Core::Playlist playlist;
    playlist.id = getJsonInt(json, "id", -1);
    playlist.name = getJsonValue(json, "name");
    playlist.createdAt = getJsonValue(json, "createdAt");
    playlist.updatedAt = getJsonValue(json, "updatedAt");

    // Parse songs array
    std::regex songRegex(R"(\{[^}]+\})");
    std::sregex_iterator iter(json.begin(), json.end(), songRegex);
    std::sregex_iterator end;

    while (iter != end) {
        try {
            Core::FileDTO song = jsonToSong(iter->str());
            playlist.songs.push_back(song);
        } catch (...) {
            // Skip
        }
        ++iter;
    }

    return playlist;
}

std::string PersistenceService::songToJson(const Core::FileDTO& song) {
    std::ostringstream oss;
    oss << "{ ";
    oss << "\"id\": " << song.id << ", ";
    oss << "\"filePath\": \"" << escapeJson(song.filePath) << "\", ";
    oss << "\"fileName\": \"" << escapeJson(song.fileName) << "\", ";
    oss << "\"title\": \"" << escapeJson(song.metadata.title) << "\", ";
    oss << "\"artist\": \"" << escapeJson(song.metadata.artist) << "\", ";
    oss << "\"album\": \"" << escapeJson(song.metadata.album) << "\", ";
    oss << "\"duration\": " << song.metadata.durationSeconds;
    oss << " }";
    return oss.str();
}

Core::FileDTO PersistenceService::jsonToSong(const std::string& json) {
    Core::FileDTO song;
    song.id = getJsonInt(json, "id", -1);
    song.filePath = getJsonValue(json, "filePath");
    song.fileName = getJsonValue(json, "fileName");
    song.metadata.title = getJsonValue(json, "title");
    song.metadata.artist = getJsonValue(json, "artist");
    song.metadata.album = getJsonValue(json, "album");
    song.metadata.durationSeconds = getJsonInt(json, "duration", 0);
    song.metadata.durationFormatted = Utils::formatDuration(song.metadata.durationSeconds);
    return song;
}

std::string PersistenceService::settingsToJson(const Core::AppSettings& settings) {
    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"lastVolume\": " << settings.lastVolume << ",\n";
    oss << "  \"lastRepeatMode\": " << static_cast<int>(settings.lastRepeatMode) << ",\n";
    oss << "  \"lastShuffleMode\": " << static_cast<int>(settings.lastShuffleMode) << ",\n";
    oss << "  \"lastPlayedSongPath\": \"" << escapeJson(settings.lastPlayedSongPath) << "\",\n";
    oss << "  \"lastPlayedPosition\": " << settings.lastPlayedPosition << ",\n";
    oss << "  \"lastDirectory\": \"" << escapeJson(settings.lastDirectory) << "\",\n";
    oss << "  \"windowWidth\": " << settings.windowWidth << ",\n";
    oss << "  \"windowHeight\": " << settings.windowHeight << ",\n";
    oss << "  \"darkMode\": " << (settings.darkMode ? "true" : "false") << "\n";
    oss << "}";
    return oss.str();
}

Core::AppSettings PersistenceService::jsonToSettings(const std::string& json) {
    Core::AppSettings settings;
    settings.lastVolume = getJsonInt(json, "lastVolume", 50);
    settings.lastRepeatMode = static_cast<Core::RepeatMode>(getJsonInt(json, "lastRepeatMode", 0));
    settings.lastShuffleMode = static_cast<Core::ShuffleMode>(getJsonInt(json, "lastShuffleMode", 0));
    settings.lastPlayedSongPath = getJsonValue(json, "lastPlayedSongPath");
    settings.lastPlayedPosition = getJsonInt(json, "lastPlayedPosition", 0);
    settings.lastDirectory = getJsonValue(json, "lastDirectory");
    settings.windowWidth = getJsonInt(json, "windowWidth", 1280);
    settings.windowHeight = getJsonInt(json, "windowHeight", 720);
    settings.darkMode = getJsonBool(json, "darkMode", true);
    return settings;
}

std::string PersistenceService::escapeJson(const std::string& str) {
    std::string result;
    for (char c : str) {
        switch (c) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: result += c;
        }
    }
    return result;
}

std::string PersistenceService::unescapeJson(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); i++) {
        if (str[i] == '\\' && i + 1 < str.length()) {
            switch (str[i + 1]) {
                case '"': result += '"'; i++; break;
                case '\\': result += '\\'; i++; break;
                case 'n': result += '\n'; i++; break;
                case 'r': result += '\r'; i++; break;
                case 't': result += '\t'; i++; break;
                default: result += str[i];
            }
        } else {
            result += str[i];
        }
    }
    return result;
}

std::string PersistenceService::getJsonValue(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) {
        return "";
    }

    size_t colonPos = json.find(':', keyPos);
    if (colonPos == std::string::npos) {
        return "";
    }

    // Find the value
    size_t startPos = json.find_first_not_of(" \t\n\r", colonPos + 1);
    if (startPos == std::string::npos) {
        return "";
    }

    if (json[startPos] == '"') {
        // String value
        size_t endPos = startPos + 1;
        while (endPos < json.length()) {
            if (json[endPos] == '"' && json[endPos - 1] != '\\') {
                break;
            }
            endPos++;
        }
        return unescapeJson(json.substr(startPos + 1, endPos - startPos - 1));
    }

    return "";
}

int PersistenceService::getJsonInt(const std::string& json, const std::string& key, int defaultVal) {
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) {
        return defaultVal;
    }

    size_t colonPos = json.find(':', keyPos);
    if (colonPos == std::string::npos) {
        return defaultVal;
    }

    size_t startPos = json.find_first_not_of(" \t\n\r", colonPos + 1);
    if (startPos == std::string::npos) {
        return defaultVal;
    }

    try {
        return std::stoi(json.substr(startPos));
    } catch (...) {
        return defaultVal;
    }
}

bool PersistenceService::getJsonBool(const std::string& json, const std::string& key, bool defaultVal) {
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    if (keyPos == std::string::npos) {
        return defaultVal;
    }

    size_t colonPos = json.find(':', keyPos);
    if (colonPos == std::string::npos) {
        return defaultVal;
    }

    size_t truePos = json.find("true", colonPos);
    size_t falsePos = json.find("false", colonPos);

    if (truePos != std::string::npos && (falsePos == std::string::npos || truePos < falsePos)) {
        return true;
    }
    if (falsePos != std::string::npos) {
        return false;
    }

    return defaultVal;
}

void PersistenceService::setError(const std::string& error) {
    lastError_ = error;
    Logger::getInstance().log(Logger::Level::ERROR, error);
}

} // namespace Service
