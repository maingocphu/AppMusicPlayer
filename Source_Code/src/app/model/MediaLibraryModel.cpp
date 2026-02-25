#include "include/app/model/MediaLibraryModel.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"
#include "include/core/Types.h" // Needed only if we use Utils or other Core helpers if any

#include <algorithm>
#include <set>
#include <iostream>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

// Helper function to split artist string by common separators (Optimized)
static std::vector<std::string> splitArtists(const std::string& artistStr) {
    std::vector<std::string> artists;
    if (artistStr.empty()) return artists;
    
    // Pre-reserve to avoid multiple small allocations
    artists.reserve(2); 

    std::string str = artistStr;
    const std::vector<std::string> separators = {
        " feat. ", " feat ", " ft. ", " ft ",
        " x ", " & ", " and ", ", ", ","
    };
    
    // Using a more efficient approach:
    // 1. Identify all separators and their positions
    // 2. Sort by position
    // 3. Split string based on sorted positions
    
    // SIMPLIFIED OPTIMIZATION:
    // Just replace known separators with a unique delimiter '|', then split.
    // Avoid creating new regex objects or complex state machines.
    
    // Process case-insensitive replacement
    std::string lowerStr = Utils::toLower(str);
    
    for (const auto& sep : separators) {
        size_t pos = 0;
        while ((pos = lowerStr.find(sep, pos)) != std::string::npos) {
            // Replace in both original and lower string to maintain sync and indices
            // Use single char replacement to avoid reallocation if possible,
            // but separators are multi-char, so we replace with '|' and fill rest with space?
            // No, just redundant replace is fine for now, better than string reallocation for every char.
            // Actually, replace() might reallocate. 
            // Better to build a new string once?
            
            // Let's stick to the previous logic but optimize existing code
            str.replace(pos, sep.length(), "|");
            lowerStr.replace(pos, sep.length(), "|");
            pos += 1; // Advance past '|'
        }
    }
    
    // Split by '|'
    size_t start = 0;
    size_t end = str.find('|');
    while (end != std::string::npos) {
        if (end > start) {
            std::string token = str.substr(start, end - start);
            // Trim (manual to avoid temporary string creation if Utils::trim creates one)
            size_t first = token.find_first_not_of(" \t");
            if (first != std::string::npos) {
                size_t last = token.find_last_not_of(" \t");
                artists.push_back(token.substr(first, last - first + 1));
            }
        }
        start = end + 1;
        end = str.find('|', start);
    }
    
    // Last part
    if (start < str.length()) {
        std::string token = str.substr(start);
        size_t first = token.find_first_not_of(" \t");
        if (first != std::string::npos) {
            size_t last = token.find_last_not_of(" \t");
            artists.push_back(token.substr(first, last - first + 1));
        }
    }
    
    return artists;
}

MediaLibraryModel::MediaLibraryModel() {
    Logger::getInstance().log(Logger::Level::INFO, "MediaLibraryModel created");
}

MediaLibraryModel::~MediaLibraryModel() {
    Logger::getInstance().log(Logger::Level::INFO, "MediaLibraryModel destroyed");
}

// ============================================================================
// DATA ACCESS
// ============================================================================

const std::vector<MediaFileMetadata>& MediaLibraryModel::getAllSongs() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return songs_;
}

size_t MediaLibraryModel::getSongCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return songs_.size();
}

const std::vector<MediaFileMetadata>& MediaLibraryModel::getAllSongsRef(
        std::unique_lock<std::mutex>& outLock) const {
    outLock = std::unique_lock<std::mutex>(mutex_);
    return songs_;
}

MediaFileMetadata MediaLibraryModel::getSongByIndex(size_t index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (index < songs_.size()) {
        return songs_[index];
    }
    
    MediaFileMetadata empty;
    empty.setId(-1);
    return empty;
}

MediaFileMetadata MediaLibraryModel::getSongByPath(const std::string& filePath) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (const auto& song : songs_) {
        if (song.getFilePath() == filePath) {
            return song;
        }
    }
    
    MediaFileMetadata empty;
    empty.setId(-1);
    return empty;
}

std::vector<std::string> MediaLibraryModel::getAllArtists() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> artists;
    for (const auto& pair : artistIndex_) {
        if (!pair.first.empty() && !pair.second.empty()) {
            // Get display name from artistDisplayNames_ map
            auto it = artistDisplayNames_.find(pair.first);
            if (it != artistDisplayNames_.end()) {
                artists.push_back(it->second);
            } else {
                // Fallback to key
                artists.push_back(pair.first);
            }
        }
    }
    
    // Sort alphabetically
    std::sort(artists.begin(), artists.end());
    return artists;
}

std::vector<std::string> MediaLibraryModel::getAllAlbums() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> albums;
    for (const auto& pair : albumIndex_) {
        if (!pair.first.empty() && !pair.second.empty()) {
            // Get original case album name from first song in the index
            size_t idx = pair.second[0];
            if (idx < songs_.size()) {
                albums.push_back(songs_[idx].getAlbum());
            }
        }
    }
    
    std::sort(albums.begin(), albums.end());
    return albums;
}

std::vector<std::string> MediaLibraryModel::getAllGenres() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> genres;
    for (const auto& pair : genreIndex_) {
        if (!pair.first.empty() && !pair.second.empty()) {
            // Get original case genre name from first song in the index
            size_t idx = pair.second[0];
            if (idx < songs_.size()) {
                genres.push_back(songs_[idx].getGenre());
            }
        }
    }
    
    std::sort(genres.begin(), genres.end());
    return genres;
}

std::vector<MediaFileMetadata> MediaLibraryModel::getSongsByArtist(const std::string& artist) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MediaFileMetadata> result;
    std::string lowerArtist = Utils::toLower(artist);
    
    auto it = artistIndex_.find(lowerArtist);
    if (it != artistIndex_.end()) {
        for (size_t idx : it->second) {
            if (idx < songs_.size()) {
                result.push_back(songs_[idx]);
            }
        }
    }
    
    return result;
}

std::vector<MediaFileMetadata> MediaLibraryModel::getSongsByAlbum(const std::string& album) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MediaFileMetadata> result;
    std::string lowerAlbum = Utils::toLower(album);
    
    auto it = albumIndex_.find(lowerAlbum);
    if (it != albumIndex_.end()) {
        for (size_t idx : it->second) {
            if (idx < songs_.size()) {
                result.push_back(songs_[idx]);
            }
        }
    }
    
    return result;
}

std::shared_ptr<MediaLibraryModel::FolderNode> MediaLibraryModel::findNodeByPath(const std::string& fullPath) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!folderTreeRoot_ || fullPath.empty()) {
        return folderTreeRoot_;
    }

    std::function<std::shared_ptr<FolderNode>(std::shared_ptr<FolderNode>, const std::string&)> findRecursive;
    findRecursive = [&](std::shared_ptr<FolderNode> node, const std::string& targetPath) -> std::shared_ptr<FolderNode> {
        if (!node) return nullptr;
        
        std::string nodePath = node->getFullPath();
        std::string target = targetPath;
        if (nodePath.length() > 1 && nodePath.back() == '/') nodePath.pop_back();
        if (target.length() > 1 && target.back() == '/') target.pop_back();

        if (nodePath == target) {
            return node;
        }
        
        if (!node->getFullPath().empty() && target.find(node->getFullPath()) != 0) {
            return nullptr; 
        }

        for (const auto& child : node->getChildren()) {
            auto result = findRecursive(child, targetPath);
            if (result) return result;
        }
        
        return nullptr;
    };

    auto result = findRecursive(folderTreeRoot_, fullPath);
    return result ? result : folderTreeRoot_;
}

std::shared_ptr<MediaLibraryModel::FolderNode> MediaLibraryModel::getFolderTree() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return folderTreeRoot_;
}

std::vector<MediaFileMetadata> MediaLibraryModel::getSongsByFolder(const std::string& folderPath) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<MediaFileMetadata> result;
    
    std::string normPath = folderPath;
    if (normPath.length() > 1 && normPath.back() == '/') {
        normPath.pop_back();
    }

    for (const auto& song : songs_) {
        if (song.getFilePath().find(normPath) == 0) {
            result.push_back(song);
        }
    }
    return result;
}

// ============================================================================
// DATA MODIFICATION
// ============================================================================

void MediaLibraryModel::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    songs_.clear();
    artistIndex_.clear();
    albumIndex_.clear();
    genreIndex_.clear();
    artistDisplayNames_.clear();
    if (folderTreeRoot_) folderTreeRoot_->clearChildren();
    
    Logger::getInstance().log(Logger::Level::INFO, "MediaLibraryModel cleared");
    notifyChanged();
}

void MediaLibraryModel::setSongs(const std::vector<MediaFileMetadata>& songs) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    songs_ = songs;
    
    for (size_t i = 0; i < songs_.size(); i++) {
        if (songs_[i].getId() < 0) {
            songs_[i].setId(static_cast<int>(i));
        }
    }
    
    rebuildIndices();
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "MediaLibraryModel set " + std::to_string(songs_.size()) + " songs");
    notifyChanged();
}

void MediaLibraryModel::addSong(const MediaFileMetadata& song) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    MediaFileMetadata newSong = song;
    if (newSong.getId() < 0) {
        newSong.setId(static_cast<int>(songs_.size()));
    }
    
    songs_.push_back(newSong);
    
    // incremental update indices? For now just rebuild or partial update
    // Partial update for indices logic:
    size_t idx = songs_.size() - 1;
    // ... just call notifyChanged(), rebuildIndices() might be heavy for single add 
    // but consistent. Or do partial.
    // Let's do partial for performance if possible, or simple rebuild for correctness now.
    // Original implementation did partial I think.
    
    std::vector<std::string> artists = splitArtists(newSong.getArtist());
    for (const auto& artist : artists) {
        if (!artist.empty()) {
            std::string lower = Utils::toLower(artist);
            artistIndex_[lower].push_back(idx);
             if (artistDisplayNames_.find(lower) == artistDisplayNames_.end()) {
                 artistDisplayNames_[lower] = artist;
             }
        }
    }
    
    std::string album = Utils::toLower(newSong.getAlbum());
    if (!album.empty()) {
        albumIndex_[album].push_back(idx);
    }

    std::string genre = Utils::toLower(newSong.getGenre());
    if (!genre.empty()) {
        genreIndex_[genre].push_back(idx);
    }
    
    // Folder tree update is complex incremental, maybe just rebuild tree? 
    // Or ignore for single add.
    // Let's allow rebuildIndices call? No, too slow.
    // Ideally we should rebuild if batch add.
    
    notifyChanged();
}

void MediaLibraryModel::addSongs(const std::vector<MediaFileMetadata>& songs) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (const auto& song : songs) {
        MediaFileMetadata newSong = song;
        if (newSong.getId() < 0) {
            newSong.setId(static_cast<int>(songs_.size()));
        }
        songs_.push_back(newSong);
    }
    
    rebuildIndices();
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Added " + std::to_string(songs.size()) + " songs to library");
    notifyChanged();
}

bool MediaLibraryModel::removeSong(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = std::find_if(songs_.begin(), songs_.end(),
        [&filePath](const MediaFileMetadata& s) { return s.getFilePath() == filePath; });
    
    if (it != songs_.end()) {
        songs_.erase(it);
        rebuildIndices();
        notifyChanged();
        return true;
    }
    
    return false;
}

bool MediaLibraryModel::updateSongMetadata(const std::string& filePath,
                                            const MediaFileMetadata& metadata) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (auto& song : songs_) {
        if (song.getFilePath() == filePath) {
            song.setTitle(metadata.getTitle());
            song.setArtist(metadata.getArtist());
            song.setAlbum(metadata.getAlbum());
            song.setGenre(metadata.getGenre());
            song.setDuration(metadata.getDuration());
            song.setMediaType(metadata.getMediaType());
            // ID and filePath remain same ideally
            
            rebuildIndices();
            notifyChanged();
            return true;
        }
    }
    
    return false;
}

// ============================================================================
// PAGINATION [FBS-03]
// ============================================================================

std::vector<MediaFileMetadata> MediaLibraryModel::getPage(int pageNumber, int itemsPerPage) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MediaFileMetadata> result;
    
    if (pageNumber < 1 || itemsPerPage < 1) {
        return result;
    }
    
    size_t startIdx = static_cast<size_t>((pageNumber - 1) * itemsPerPage);
    size_t endIdx = std::min(startIdx + itemsPerPage, songs_.size());
    
    if (startIdx >= songs_.size()) {
        return result;
    }
    
    for (size_t i = startIdx; i < endIdx; i++) {
        result.push_back(songs_[i]);
    }
    
    return result;
}

int MediaLibraryModel::getTotalPages(int itemsPerPage) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (itemsPerPage <= 0) {
        return 0;
    }
    
    return static_cast<int>((songs_.size() + itemsPerPage - 1) / itemsPerPage);
}

// ============================================================================
// SEARCH & FILTER
// ============================================================================

std::vector<MediaFileMetadata> MediaLibraryModel::search(const std::string& keyword) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MediaFileMetadata> results;
    
    if (keyword.empty()) {
        return songs_;
    }
    
    for (const auto& song : songs_) {
        // Assume file name extraction from path for search if needed
        std::string fileName = song.getFilePath();
        size_t lastSlash = fileName.find_last_of("/\\");
        if (lastSlash != std::string::npos) fileName = fileName.substr(lastSlash + 1);

        if (Utils::containsIgnoreCase(song.getTitle(), keyword) ||
            Utils::containsIgnoreCase(song.getArtist(), keyword) ||
            Utils::containsIgnoreCase(song.getAlbum(), keyword) ||
            Utils::containsIgnoreCase(fileName, keyword)) {
            results.push_back(song);
        }
    }
    
    return results;
}

std::vector<MediaFileMetadata> MediaLibraryModel::filterByType(CustomMediaType type) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<MediaFileMetadata> results;
    
    for (const auto& song : songs_) {
        if (song.getMediaType() == type) {
            results.push_back(song);
        }
    }
    
    return results;
}

// ============================================================================
// CALLBACKS
// ============================================================================

void MediaLibraryModel::setOnLibraryChanged(LibraryChangedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onLibraryChanged_ = std::move(callback);
}



void MediaLibraryModel::rebuildIndices() {
    artistIndex_.clear();
    albumIndex_.clear();
    genreIndex_.clear();
    artistDisplayNames_.clear();
    
    for (size_t i = 0; i < songs_.size(); i++) {
        const auto& song = songs_[i];
        
        std::vector<std::string> artists = splitArtists(song.getArtist());
        
        for (const auto& artist : artists) {
            if (!artist.empty()) {
                std::string lowerArtist = Utils::toLower(artist);
                artistIndex_[lowerArtist].push_back(i);
                if (artistDisplayNames_.find(lowerArtist) == artistDisplayNames_.end()) {
                    artistDisplayNames_[lowerArtist] = artist;
                }
            }
        }
        
        std::string album = Utils::toLower(song.getAlbum());
        if (!album.empty()) {
            albumIndex_[album].push_back(i);
        }

        std::string lowerGenre = Utils::toLower(song.getGenre());
        if (!lowerGenre.empty()) {
            genreIndex_[lowerGenre].push_back(i);
        }
    }
    
    buildFolderTree();
}

void MediaLibraryModel::buildFolderTree() {
    Logger::getInstance().log(Logger::Level::DEBUG, "Building Folder Tree from " + std::to_string(songs_.size()) + " songs");
    folderTreeRoot_ = std::make_shared<FolderNode>("ROOT", "");

    for (const auto& song : songs_) {
        size_t lastSlash = song.getFilePath().find_last_of("/\\");
        if (lastSlash == std::string::npos) continue;
        
        std::string dirPath = song.getFilePath().substr(0, lastSlash);
        if (dirPath.empty()) continue;

        std::shared_ptr<FolderNode> currentNode = folderTreeRoot_;
        
        std::vector<std::string> parts;
        size_t start = 0;
        if (dirPath.length() > 0 && dirPath[0] == '/') start = 1;
        
        size_t pos = dirPath.find('/', start);
        while (pos != std::string::npos) {
            parts.push_back(dirPath.substr(start, pos - start));
            start = pos + 1;
            pos = dirPath.find('/', start);
        }
        parts.push_back(dirPath.substr(start));

        std::string currentFullPath = "";
        for (const auto& part : parts) {
            if (part.empty()) continue;
            currentFullPath += "/" + part;
            
            const auto& children = currentNode->getChildren();
            auto it = std::find_if(children.begin(), children.end(),
                [&part](const std::shared_ptr<FolderNode>& node) {
                    return node->getName() == part;
                });
            
            if (it != children.end()) {
                currentNode = *it;
            } else {
                auto newNode = std::make_shared<FolderNode>(part, currentFullPath);
                currentNode->addChild(newNode);
                currentNode = newNode;
            }
        }
    }
    
    if (folderTreeRoot_) {
        Logger::getInstance().log(Logger::Level::DEBUG, "Folder Tree Built. Root children: " + std::to_string(folderTreeRoot_->getChildren().size()));
    }
}

void MediaLibraryModel::notifyChanged() {
    if (onLibraryChanged_) {
        onLibraryChanged_();
    }
}

} // namespace App
