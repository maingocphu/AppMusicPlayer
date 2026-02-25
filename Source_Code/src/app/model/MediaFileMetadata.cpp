#include "app/model/MediaFileMetadata.h"

namespace App {

MediaFileMetadata::MediaFileMetadata() 
    : id_(-1), duration_(0), mediaType_(CustomMediaType::Unknown) {
}

MediaFileMetadata::MediaFileMetadata(const Core::FileDTO& dto) {
    id_ = dto.id;
    filePath_ = dto.filePath;
    
    // Determine the display name
    if (!dto.metadata.title.empty()) {
        title_ = dto.metadata.title;
    } else {
        // Fallback to filename if title is empty
        if (!dto.fileName.empty()) {
            title_ = dto.fileName;
        } else {
            size_t lastSlash = filePath_.find_last_of("/\\");
            if (lastSlash != std::string::npos) {
                title_ = filePath_.substr(lastSlash + 1);
            } else {
                title_ = filePath_;
            }
        }
    }

    artist_ = dto.metadata.artist;
    album_ = dto.metadata.album;
    genre_ = dto.metadata.genre;
    duration_ = dto.metadata.durationSeconds;
    
    switch (dto.type) {
        case Core::MediaType::AUDIO: mediaType_ = CustomMediaType::Audio; break;
        case Core::MediaType::VIDEO: mediaType_ = CustomMediaType::Video; break;
        default: mediaType_ = CustomMediaType::Unknown; break;
    }
}

Core::FileDTO MediaFileMetadata::toFileDTO() const {
    Core::FileDTO dto;
    dto.id = id_;
    dto.filePath = filePath_;
    
    // Infer filename from path
    size_t lastSlash = filePath_.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        dto.fileName = filePath_.substr(lastSlash + 1);
    } else {
        dto.fileName = filePath_;
    }

    switch (mediaType_) {
        case CustomMediaType::Audio: dto.type = Core::MediaType::AUDIO; break;
        case CustomMediaType::Video: dto.type = Core::MediaType::VIDEO; break;
        default: dto.type = Core::MediaType::UNKNOWN; break;
    }

    dto.metadata.title = title_;
    dto.metadata.artist = artist_;
    dto.metadata.album = album_;
    dto.metadata.genre = genre_;
    dto.metadata.durationSeconds = duration_;

    return dto;
}

} // namespace App
