#ifndef MEDIA_FILE_METADATA_H
#define MEDIA_FILE_METADATA_H

#include "../../core/Types.h"
#include <string>

namespace App {

/**
 * @brief Media type classification for the application model layer.
 */
enum class CustomMediaType {
    Audio,
    Video,
    Unknown
};

/**
 * @brief Entity class representing a media file's metadata (Model Layer).
 *
 * This is the primary data object used by the Model and View layers.
 * Created from Core::FileDTO via the mapping constructor.
 */
class MediaFileMetadata {
public:
    /**
     * @brief Default constructor.
     */
    MediaFileMetadata();

    /**
     * @brief Construct from a Core::FileDTO (DTO -> Entity mapping).
     * @param dto The data transfer object from the Service layer.
     */
    explicit MediaFileMetadata(const Core::FileDTO& dto);

    // Getters
    int getId() const { return id_; }
    const std::string& getTitle() const { return title_; }
    const std::string& getArtist() const { return artist_; }
    const std::string& getAlbum() const { return album_; }
    const std::string& getGenre() const { return genre_; }
    const std::string& getFilePath() const { return filePath_; }
    int getDuration() const { return duration_; }
    CustomMediaType getMediaType() const { return mediaType_; }

    // Setters
    void setId(int id) { id_ = id; }
    void setTitle(const std::string& title) { title_ = title; }
    void setArtist(const std::string& artist) { artist_ = artist; }
    void setAlbum(const std::string& album) { album_ = album; }
    void setGenre(const std::string& genre) { genre_ = genre; }
    void setFilePath(const std::string& path) { filePath_ = path; }
    void setDuration(int duration) { duration_ = duration; }
    void setMediaType(CustomMediaType type) { mediaType_ = type; }

    /**
     * @brief Convert this entity back to a Core::FileDTO (Entity -> DTO).
     * @return A FileDTO suitable for passing back to the Service/Controller layers.
     */
    Core::FileDTO toFileDTO() const;

private:
    int id_ = -1;
    std::string title_;
    std::string artist_;
    std::string album_;
    std::string genre_;
    std::string filePath_;
    int duration_ = 0;
    CustomMediaType mediaType_ = CustomMediaType::Unknown;
};

} // namespace App

#endif // MEDIA_FILE_METADATA_H
