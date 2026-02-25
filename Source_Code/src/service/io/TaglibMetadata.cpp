#include "include/service/io/TaglibMetadata.h"
#include "include/utils/StringUtils.h"
#include "include/utils/Logger.h"

#include <filesystem>
#include <sstream>
#include <iomanip>

#ifdef USE_TAGLIB
#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/mpegfile.h>
#include <taglib/id3v2tag.h>
#include <taglib/attachedpictureframe.h>
#endif

#ifdef USE_FFMPEG
extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/dict.h>
}
#endif

namespace fs = std::filesystem;

namespace Service {

#ifdef USE_FFMPEG
// RAII deleter for AVFormatContext
struct AVFormatContextDeleter {
    void operator()(AVFormatContext* ctx) const {
        if (ctx) {
            avformat_close_input(&ctx);
        }
    }
};
using AVFormatContextPtr = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;

static Core::MediaMetadata extractMetadataFromFFmpeg(const std::string& filePath) {
    Core::MediaMetadata metadata;
    
    Logger::getInstance().log(Logger::Level::DEBUG, "FFmpeg: Opening input: " + filePath);
    
    AVFormatContext* rawCtx = nullptr;
    if (avformat_open_input(&rawCtx, filePath.c_str(), nullptr, nullptr) != 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "FFmpeg: Failed to open input: " + filePath);
        return metadata;
    }
    
    // RAII: formatContext will be closed automatically when going out of scope
    AVFormatContextPtr formatContext(rawCtx);
    
    if (avformat_find_stream_info(formatContext.get(), nullptr) < 0) {
        Logger::getInstance().log(Logger::Level::ERROR, "FFmpeg: Failed to find stream info for: " + filePath);
        return metadata;
    }
    
    // Duration
    if (formatContext->duration != AV_NOPTS_VALUE) {
        metadata.durationSeconds = static_cast<int>(formatContext->duration / AV_TIME_BASE);
        metadata.durationFormatted = Utils::formatDuration(metadata.durationSeconds);
        Logger::getInstance().log(Logger::Level::DEBUG, "FFmpeg: Duration found: " + std::to_string(metadata.durationSeconds) + "s");
    } else {
        Logger::getInstance().log(Logger::Level::WARNING, "FFmpeg: Duration is AV_NOPTS_VALUE");
    }

    // Metadata tags
    AVDictionaryEntry* tag = nullptr;
    while ((tag = av_dict_get(formatContext->metadata, "", tag, AV_DICT_IGNORE_SUFFIX))) {
        std::string key = Utils::toLower(tag->key);
        if (key == "title") metadata.title = tag->value;
        else if (key == "artist") metadata.artist = tag->value;
        else if (key == "album") metadata.album = tag->value;
        else if (key == "genre") metadata.genre = tag->value;
        else if (key == "date") metadata.year = tag->value;
    }
    
    // Bitrate
    if (formatContext->bit_rate > 0) {
        metadata.bitrate = static_cast<int>(formatContext->bit_rate / 1000);
    }
    
    return metadata;
}
#endif



TaglibMetadata::TaglibMetadata() {
    Logger::getInstance().log(Logger::Level::INFO, "TaglibMetadata initialized");
}

TaglibMetadata::~TaglibMetadata() {
    Logger::getInstance().log(Logger::Level::INFO, "TaglibMetadata destroyed");
}

/**
 * @brief Extract album art from a file.
 * 
 * Uses TagLib to find ID3v2 APIC frames (covers).
 * Currently supports extracting the first available cover art image.
 * 
 * @param filePath Path to the media file.
 * @return Vector of bytes containing the image data, or empty if none found.
 */
std::vector<uint8_t> TaglibMetadata::extractCoverArt(const std::string& filePath) {
    std::vector<uint8_t> imageData;

#ifdef USE_TAGLIB
    // Try to open as MPEG file for ID3v2 tags
    TagLib::MPEG::File file(filePath.c_str());
    
    if (file.isValid() && file.ID3v2Tag()) {
        TagLib::ID3v2::Tag* tag = file.ID3v2Tag();
        TagLib::ID3v2::FrameList frames = tag->frameListMap()["APIC"];
        
        if (!frames.isEmpty()) {
            TagLib::ID3v2::AttachedPictureFrame* frame = 
                dynamic_cast<TagLib::ID3v2::AttachedPictureFrame*>(frames.front());
            
            if (frame) {
                TagLib::ByteVector data = frame->picture();
                imageData.assign(data.begin(), data.end());
                Logger::getInstance().log(Logger::Level::DEBUG, 
                    "Found cover art in " + filePath + " (" + std::to_string(imageData.size()) + " bytes)");
            }
        }
    }
    // TODO: Add support for FLAC/Ogg etc.
#endif

    return imageData;
}

/**
 * @brief Extract metadata (Title, Artist, Album, etc.) from a file.
 * 
 * prioritized extraction strategy:
 * 1. TagLib (ID3v2/Vorbis tags)
 * 2. FFmpeg (Probe format)
 * 3. Filename parsing (Fallback)
 * 
 * @param filePath Path to the media file.
 * @return MediaMetadata struct populated with found data.
 */
Core::MediaMetadata TaglibMetadata::extractMetadata(const std::string& filePath) {
    Core::MediaMetadata metadata;
    lastError_.clear();

    // Check that the file exists
    if (!fs::exists(filePath)) {
        lastError_ = "File not found: " + filePath;
        Logger::getInstance().log(Logger::Level::ERROR, lastError_);
        return metadata;
    }

#ifdef USE_TAGLIB
    // Use TagLib to read metadata
    TagLib::FileRef file(filePath.c_str());
    
    if (file.isNull() || !file.tag()) {
        // File has no tags or is not supported by TagLib
        Logger::getInstance().log(Logger::Level::WARNING, 
            "TagLib could not open file or found no tag: " + filePath);

#ifdef USE_FFMPEG
        // Fallback: Try FFmpeg
        Core::MediaMetadata ffmpegMeta = extractMetadataFromFFmpeg(filePath);
        if (ffmpegMeta.durationSeconds > 0 || !ffmpegMeta.title.empty()) {
             if (ffmpegMeta.title.empty()) {
                 ffmpegMeta.title = extractTitleFromFilename(filePath);
             }
             return ffmpegMeta;
        }
#endif

        // Fallback: extract title from the filename
        metadata.title = extractTitleFromFilename(filePath);
        Logger::getInstance().log(Logger::Level::WARNING, 
            "No metadata found (TagLib & FFmpeg failed), using filename: " + metadata.title);
        return metadata;
    }

    TagLib::Tag* tag = file.tag();
    
    // Read the basic tag fields
    if (!tag->title().isEmpty()) {
        metadata.title = tag->title().toCString(true);
    } else {
        metadata.title = extractTitleFromFilename(filePath);
    }
    
    if (!tag->artist().isEmpty()) {
        metadata.artist = tag->artist().toCString(true);
    }
    
    if (!tag->album().isEmpty()) {
        metadata.album = tag->album().toCString(true);
    }
    
    if (!tag->genre().isEmpty()) {
        metadata.genre = tag->genre().toCString(true);
    }
    
    if (tag->year() > 0) {
        metadata.year = std::to_string(tag->year());
    }

    // Read audio properties
    if (file.audioProperties()) {
        TagLib::AudioProperties* props = file.audioProperties();
        metadata.durationSeconds = props->lengthInSeconds();
        metadata.durationFormatted = formatDuration(metadata.durationSeconds);
        metadata.bitrate = props->bitrate();
    }

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Extracted metadata for: " + metadata.title + " by " + metadata.artist);

    // [New] Check if duration is missing (e.g. video files), try FFmpeg
    if (metadata.durationSeconds == 0) {
#ifdef USE_FFMPEG
        Core::MediaMetadata ffmpegMeta = extractMetadataFromFFmpeg(filePath);
        if (ffmpegMeta.durationSeconds > 0) {
            metadata.durationSeconds = ffmpegMeta.durationSeconds;
            metadata.durationFormatted = ffmpegMeta.durationFormatted;
            
            // Also fill other missing fields if TagLib failed
            if (metadata.title.empty() && !ffmpegMeta.title.empty()) metadata.title = ffmpegMeta.title;
            if (metadata.artist.empty() && !ffmpegMeta.artist.empty()) metadata.artist = ffmpegMeta.artist;
            if (metadata.album.empty() && !ffmpegMeta.album.empty()) metadata.album = ffmpegMeta.album;
            if (metadata.bitrate == 0 && ffmpegMeta.bitrate > 0) metadata.bitrate = ffmpegMeta.bitrate;
            
             Logger::getInstance().log(Logger::Level::DEBUG, 
                "Used FFmpeg for metadata/duration: " + filePath);
        }
#endif
    }

#else
    // TagLib not available — fallback mode
    // ... (existing fallback) ...
#endif

#if !defined(USE_TAGLIB) && defined(USE_FFMPEG)
    // If TagLib is not available but FFmpeg is, try FFmpeg first
    Core::MediaMetadata ffmpegMeta = extractMetadataFromFFmpeg(filePath);
    if (ffmpegMeta.durationSeconds > 0) {
        metadata = ffmpegMeta;
    }
#endif

#ifndef USE_TAGLIB
    // Only extract basic info from the filename (original fallback)
    if (metadata.title.empty()) {
        metadata.title = extractTitleFromFilename(filePath);
        
        // Try to guess artist from the pattern "Artist - Title.mp3"
        std::string filename = fs::path(filePath).stem().string();
        size_t dashPos = filename.find(" - ");
        if (dashPos != std::string::npos) {
            metadata.artist = filename.substr(0, dashPos);
            metadata.title = filename.substr(dashPos + 3);
            Utils::trim(metadata.artist);
            Utils::trim(metadata.title);
        }
    }

    Logger::getInstance().log(Logger::Level::WARNING, 
        "TagLib not available, using fallback metadata extraction");
#endif

    return metadata;
}

int TaglibMetadata::getDuration(const std::string& filePath) {
#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    if (!file.isNull() && file.audioProperties()) {
        int duration = file.audioProperties()->lengthInSeconds();
        if (duration > 0) {
            return duration;
        }
    }
#endif

#ifdef USE_FFMPEG
    // Fallback to FFmpeg
    Core::MediaMetadata meta = extractMetadataFromFFmpeg(filePath);
    if (meta.durationSeconds > 0) return meta.durationSeconds;
#endif

    return 0;
}

int TaglibMetadata::getBitrate(const std::string& filePath) {
#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    if (!file.isNull() && file.audioProperties()) {
        return file.audioProperties()->bitrate();
    }
#endif
    return 0;
}

int TaglibMetadata::getSampleRate(const std::string& filePath) {
#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    if (!file.isNull() && file.audioProperties()) {
        return file.audioProperties()->sampleRate();
    }
#endif
    return 0;
}

int TaglibMetadata::getChannels(const std::string& filePath) {
#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    if (!file.isNull() && file.audioProperties()) {
        return file.audioProperties()->channels();
    }
#endif
    return 0;
}

bool TaglibMetadata::updateMetadata(const std::string& filePath, 
                                    const Core::MediaMetadata& metadata) {
    lastError_.clear();

#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    
    if (file.isNull()) {
        lastError_ = "Cannot open file for writing: " + filePath;
        Logger::getInstance().log(Logger::Level::ERROR, lastError_);
        return false;
    }

    TagLib::Tag* tag = file.tag();
    if (!tag) {
        lastError_ = "Cannot access tag in file: " + filePath;
        Logger::getInstance().log(Logger::Level::ERROR, lastError_);
        return false;
    }

    // Update the fields (only update non-empty values)
    if (!metadata.title.empty()) {
        tag->setTitle(TagLib::String(metadata.title, TagLib::String::UTF8));
    }
    if (!metadata.artist.empty()) {
        tag->setArtist(TagLib::String(metadata.artist, TagLib::String::UTF8));
    }
    if (!metadata.album.empty()) {
        tag->setAlbum(TagLib::String(metadata.album, TagLib::String::UTF8));
    }
    if (!metadata.genre.empty()) {
        tag->setGenre(TagLib::String(metadata.genre, TagLib::String::UTF8));
    }
    if (!metadata.year.empty()) {
        try {
            tag->setYear(std::stoi(metadata.year));
        } catch (...) {
            // Ignore invalid year
        }
    }

    // Save the file
    if (file.save()) {
        Logger::getInstance().log(Logger::Level::INFO, 
            "Metadata updated successfully: " + filePath);
        return true;
    } else {
        lastError_ = "Failed to save metadata to file";
        Logger::getInstance().log(Logger::Level::ERROR, lastError_);
        return false;
    }

#else
    lastError_ = "TagLib not available, cannot update metadata";
    Logger::getInstance().log(Logger::Level::ERROR, lastError_);
    return false;
#endif
}

bool TaglibMetadata::updateField(const std::string& filePath,
                                  const std::string& field,
                                  const std::string& value) {
    Core::MediaMetadata metadata;
    std::string lowerField = Utils::toLower(field);

    if (lowerField == "title") {
        metadata.title = value;
    } else if (lowerField == "artist") {
        metadata.artist = value;
    } else if (lowerField == "album") {
        metadata.album = value;
    } else if (lowerField == "year") {
        metadata.year = value;
    } else if (lowerField == "genre") {
        metadata.genre = value;
    } else {
        lastError_ = "Unknown field: " + field;
        return false;
    }

    return updateMetadata(filePath, metadata);
}

bool TaglibMetadata::hasMetadata(const std::string& filePath) {
#ifdef USE_TAGLIB
    TagLib::FileRef file(filePath.c_str());
    if (!file.isNull() && file.tag()) {
        TagLib::Tag* tag = file.tag();
        // Check if at least one field is non-empty
        return !tag->title().isEmpty() || 
               !tag->artist().isEmpty() || 
               !tag->album().isEmpty();
    }
#endif
    return false;
}

std::string TaglibMetadata::formatDuration(int durationSeconds) {
    // Use the utility from StringUtils
    return Utils::formatDuration(durationSeconds);
}

std::string TaglibMetadata::getLastError() const {
    return lastError_;
}

std::string TaglibMetadata::extractTitleFromFilename(const std::string& filePath) {
    // Get the filename without its extension
    std::string stem = fs::path(filePath).stem().string();
    
    // Remove unwanted characters such as underscores
    std::replace(stem.begin(), stem.end(), '_', ' ');
    
    // Trim whitespace
    Utils::trim(stem);
    
    return stem;
}

} // namespace Service
