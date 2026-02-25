#include "app/model/Playlist.h"

namespace App {

Playlist::Playlist() : id_(-1) {
}

size_t Playlist::getSongCount() const {
    return songs_.size();
}

Playlist::Playlist(const Core::Playlist& corePlaylist) {
    id_ = corePlaylist.id;
    name_ = corePlaylist.name;
    createdAt_ = corePlaylist.createdAt;
    updatedAt_ = corePlaylist.updatedAt;
    
    songs_.reserve(corePlaylist.songs.size());
    for (const auto& dto : corePlaylist.songs) {
        songs_.emplace_back(dto);
    }
}

Core::Playlist Playlist::toCore() const {
    Core::Playlist core;
    core.id = id_;
    core.name = name_;
    core.createdAt = createdAt_;
    core.updatedAt = updatedAt_;
    
    core.songs.reserve(songs_.size());
    for (const auto& song : songs_) {
        core.songs.push_back(song.toFileDTO());
    }
    return core;
}

} // namespace App
