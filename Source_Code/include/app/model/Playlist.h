#ifndef APP_PLAYLIST_H
#define APP_PLAYLIST_H

#include <string>
#include <vector>
#include "MediaFileMetadata.h"
#include "../../core/Types.h"

namespace App {

/**
 * @file Playlist.h
 * @brief Playlist entity in the application model layer.
 *
 * Represents a playlist at the application level.
 * Similar to Core::Playlist but uses MediaFileMetadata instead of FileDTO.
 */
class Playlist {
public:
    /**
     * @brief Default constructor.
     */
    Playlist();

    /**
     * @brief Construct from a Core::Playlist (DTO -> Entity mapping).
     * @param corePlaylist The core-layer playlist to convert.
     */
    explicit Playlist(const Core::Playlist& corePlaylist);

    // Getters
    /**
     * @brief Get the unique playlist ID.
     * @return Playlist ID.
     */
    int getId() const { return id_; }

    /**
     * @brief Get the playlist name.
     * @return Name string.
     */
    const std::string& getName() const { return name_; }

    /**
     * @brief Get the creation timestamp.
     * @return ISO 8601 date string.
     */
    const std::string& getCreatedAt() const { return createdAt_; }

    /**
     * @brief Get the last update timestamp.
     * @return ISO 8601 date string.
     */
    const std::string& getUpdatedAt() const { return updatedAt_; }

    /**
     * @brief Get the list of songs in the playlist.
     * @return Vector of MediaFileMetadata.
     */
    const std::vector<MediaFileMetadata>& getSongs() const { return songs_; }

    // Setters
    /**
     * @brief Set the playlist ID.
     * @param id Unique ID.
     */
    void setId(int id) { id_ = id; }

    /**
     * @brief Set the playlist name.
     * @param name Name string.
     */
    void setName(const std::string& name) { name_ = name; }

    /**
     * @brief Set the creation timestamp.
     * @param createdAt Date string.
     */
    void setCreatedAt(const std::string& createdAt) { createdAt_ = createdAt; }

    /**
     * @brief Set the last update timestamp.
     * @param updatedAt Date string.
     */
    void setUpdatedAt(const std::string& updatedAt) { updatedAt_ = updatedAt; }

    /**
     * @brief Set the list of songs.
     * @param songs Vector of MediaFileMetadata.
     */
    void setSongs(const std::vector<MediaFileMetadata>& songs) { songs_ = songs; }

    // Song management
    /**
     * @brief Append a song to the playlist.
     * @param song MediaFileMetadata object.
     */
    void addSong(const MediaFileMetadata& song) { songs_.push_back(song); }

    /**
     * @brief Remove all songs from the playlist.
     */
    void clearSongs() { songs_.clear(); }

    /**
     * @brief Get the number of songs in this playlist.
     * @return Song count.
     */
    size_t getSongCount() const;

    /**
     * @brief Convert this entity back to a Core::Playlist (Entity -> DTO).
     * @return A Core::Playlist suitable for the service layer.
     */
    Core::Playlist toCore() const;

private:
    int id_ = -1;
    std::string name_;
    std::string createdAt_;
    std::string updatedAt_;
    std::vector<MediaFileMetadata> songs_;
};

} // namespace App

#endif // APP_PLAYLIST_H
