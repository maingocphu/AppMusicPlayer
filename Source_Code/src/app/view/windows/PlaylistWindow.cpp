#include "include/app/view/windows/PlaylistWindow.h"
#include "include/app/controller/PlaylistController.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"

#include <imgui.h>
#include <cstring>
#include <algorithm>
#include <fstream>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

PlaylistWindow::PlaylistWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "PlaylistWindow created");
    refresh();
}

PlaylistWindow::~PlaylistWindow() {
    Logger::getInstance().log(Logger::Level::INFO, "PlaylistWindow destroyed");
}

// ============================================================================
// RENDERING
// ============================================================================

void PlaylistWindow::render() {
    updateData();

    ImGui::SetNextWindowPos(ImVec2(posX_, posY_), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Always);

    ImGui::Begin("Playlists", nullptr, 
                 ImGuiWindowFlags_NoCollapse | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove);

    // Tab bar for switching views
    if (ImGui::BeginTabBar("PlaylistTabs")) {
        if (ImGui::BeginTabItem("Playlists")) {
            if (viewMode_ == PlaylistViewMode::DETAIL_VIEW) {
                renderDetailView();
            } else {
                viewMode_ = PlaylistViewMode::LIST_VIEW;
                renderListView();
            }
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("History")) {
            viewMode_ = PlaylistViewMode::HISTORY_VIEW;
            renderHistoryView();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }

    // Create dialog popup
    if (showCreateDialog_) {
        renderCreateDialog();
    }

    ImGui::End();
}

void PlaylistWindow::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void PlaylistWindow::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

// ============================================================================
// STATE
// ============================================================================

void PlaylistWindow::refresh() {
    updateData();
}

void PlaylistWindow::showListView() {
    viewMode_ = PlaylistViewMode::LIST_VIEW;
    selectedPlaylistIndex_ = -1;
}

void PlaylistWindow::showPlaylistDetail(int playlistId) {
    if (!controller_) return;
    
    auto playlistController = controller_->getPlaylistController();
    if (playlistController) {
        currentPlaylist_ = playlistController->getPlaylistById(playlistId);
        
        if (currentPlaylist_.getId() >= 0) {
            viewMode_ = PlaylistViewMode::DETAIL_VIEW;
        }
    }
}

void PlaylistWindow::showHistory() {
    viewMode_ = PlaylistViewMode::HISTORY_VIEW;
}

void PlaylistWindow::setOnSongDoubleClick(std::function<void(const MediaFileMetadata&)> callback) {
    onSongDoubleClick_ = std::move(callback);
}

void PlaylistWindow::setOnPlaylistSelected(std::function<void(int)> callback) {
    onPlaylistSelected_ = std::move(callback);
}

// ============================================================================
// PRIVATE - RENDERING
// ============================================================================

/**
 * @brief Render the list of all playlists.
 * 
 * Shows a search bar, create button, and a table of playlists.
 * Handles filtering by search term (deep search in songs) and
 * context menu actions (Play, Delete).
 */
void PlaylistWindow::renderListView() {
    // Search bar
    ImGui::SetNextItemWidth(200);
    ImGui::InputTextWithHint("##search", "Search playlists...", searchBuffer_, sizeof(searchBuffer_));
    
    ImGui::SameLine();

    // Header with the Create button
    if (ImGui::Button("+ Create Playlist", ImVec2(130, 0))) {
        showCreateDialog_ = true;
        memset(newPlaylistNameBuffer_, 0, sizeof(newPlaylistNameBuffer_));
    }

    ImGui::SameLine();
    
    // Smart Playlist button
    if (ImGui::Button("Smart Playlist", ImVec2(110, 0))) {
        showSmartPlaylistDialog_ = true;
        smartPlaylistFilterType_ = 0;
        selectedArtistIndex_ = -1;
        selectedAlbumIndex_ = -1;
        selectedGenreIndex_ = -1;
        memset(smartPlaylistNameBuffer_, 0, sizeof(smartPlaylistNameBuffer_));
        memset(smartPlaylistSearchBuffer_, 0, sizeof(smartPlaylistSearchBuffer_));
        smartPlaylistError_.clear();
        
        // Cache artist/album/genre lists
        if (controller_) {
            auto library = controller_->getLibraryController();
            if (library) {
                artistList_ = library->getAllArtists();
                albumList_ = library->getAllAlbums();
                genreList_ = library->getAllGenres();
            }
        }
    }

    ImGui::SameLine();
    ImGui::Text("Total: %zu", playlists_.size());

    ImGui::Separator();

    // Filter playlists by search (Deep Search: name, artist, album)
    std::string searchTerm(searchBuffer_);
    std::vector<Playlist> displayPlaylists;
    
    if (searchTerm.empty()) {
        displayPlaylists = playlists_;
    } else {
        std::string searchLower = searchTerm;
        std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);
        
        for (const auto& pl : playlists_) {
            bool matches = false;
            
            // Check playlist name
            std::string nameLower = pl.getName();
            std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
            if (nameLower.find(searchLower) != std::string::npos) {
                matches = true;
            }
            
            // Deep Search: Check songs inside playlist (artist, album)
            if (!matches) {
                const auto& songs = pl.getSongs();
                for (const auto& song : songs) {
                    std::string artistLower = song.getArtist();
                    std::string albumLower = song.getAlbum();
                    std::transform(artistLower.begin(), artistLower.end(), artistLower.begin(), ::tolower);
                    std::transform(albumLower.begin(), albumLower.end(), albumLower.begin(), ::tolower);
                    
                    if (artistLower.find(searchLower) != std::string::npos ||
                        albumLower.find(searchLower) != std::string::npos) {
                        matches = true;
                        break;
                    }
                }
            }
            
            if (matches) {
                displayPlaylists.push_back(pl);
            }
        }
    }

    // Playlist list
    float listHeight = height_ - 120.0f;
    ImGui::BeginChild("PlaylistList", ImVec2(0, listHeight), true);

    if (displayPlaylists.empty()) {
        if (searchTerm.empty()) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No playlists yet");
            ImGui::TextWrapped("Click 'Create Playlist' to get started");
        } else {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No playlists match '%s'", searchBuffer_);
        }
    } else {
        for (size_t i = 0; i < displayPlaylists.size(); i++) {
            const auto& playlist = displayPlaylists[i];
            
            bool isSelected = (selectedPlaylistIndex_ == static_cast<int>(i));
            
            // Display: Name | Song count | Creation date
            std::string label = playlist.getName() + "  |  " + 
                std::to_string(playlist.getSongCount()) + " songs  |  " +
                (playlist.getCreatedAt().empty() ? "Unknown date" : playlist.getCreatedAt().substr(0, 10));

            if (ImGui::Selectable(label.c_str(), isSelected,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                selectedPlaylistIndex_ = static_cast<int>(i);
                
                // Double-click to view details
                if (ImGui::IsMouseDoubleClicked(0)) {
                    showPlaylistDetail(playlist.getId());
                }
            }

            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Open")) {
                    showPlaylistDetail(playlist.getId());
                }
                if (ImGui::MenuItem("Play All")) {
                    if (controller_ && !playlist.getSongs().empty()) {
                        std::vector<Core::FileDTO> dtoSongs;
                        const auto& songs = playlist.getSongs();
                        dtoSongs.reserve(songs.size());
                        for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
                        controller_->playPlaylist(dtoSongs, 0);
                    }
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Delete")) {
                    if (controller_) {
                        auto playlistController = controller_->getPlaylistController();
                        if (playlistController) {
                            playlistController->deletePlaylist(playlist.getId());
                            refresh();
                        }
                    }
                }
                ImGui::EndPopup();
            }
        }
    }

    ImGui::EndChild();
}

void PlaylistWindow::renderDetailView() {
    // Back button
    if (ImGui::Button("<< Back")) {
        showListView();
        return;
    }

    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "%s", currentPlaylist_.getName().c_str());

    // Toolbar buttons
    ImGui::Separator();
    
    if (ImGui::Button("Play All")) {
        if (controller_ && !currentPlaylist_.getSongs().empty()) {
            std::vector<Core::FileDTO> dtoSongs;
            const auto& songs = currentPlaylist_.getSongs();
            dtoSongs.reserve(songs.size());
            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
            controller_->playPlaylist(dtoSongs, 0);
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Loop")) {
        if (controller_ && !currentPlaylist_.getSongs().empty()) {
            std::vector<Core::FileDTO> dtoSongs;
            const auto& songs = currentPlaylist_.getSongs();
            dtoSongs.reserve(songs.size());
            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
            // Play with loop enabled
            controller_->playPlaylist(dtoSongs, 0);
            auto queue = controller_->getQueueController();
            if (queue) {
                queue->setRepeatMode(Core::RepeatMode::REPEAT_ALL);
            }
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Shuffle")) {
        if (controller_ && !currentPlaylist_.getSongs().empty()) {
            // Play with shuffle - start from random position
            const auto& songs = currentPlaylist_.getSongs();
            int randomStart = rand() % songs.size();
            std::vector<Core::FileDTO> dtoSongs;
            dtoSongs.reserve(songs.size());
            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
            controller_->playPlaylist(dtoSongs, randomStart);
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("+ Add Song")) {
        showAddSongDialog_ = true;
        selectedSongsToAdd_.clear();
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Delete Playlist")) {
        showDeleteConfirmDialog_ = true;
    }

    ImGui::Text("%zu songs", currentPlaylist_.getSongCount());
    ImGui::Separator();

    // Song list
    float listHeight = height_ - 140.0f;
    ImGui::BeginChild("PlaylistSongs", ImVec2(0, listHeight), true);

    if (currentPlaylist_.getSongs().empty()) {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Playlist is empty");
        ImGui::TextWrapped("Click '+ Add Song' to add songs from your library");
    } else {
        const auto& songs = currentPlaylist_.getSongs();
        for (size_t i = 0; i < songs.size(); i++) {
            const auto& song = songs[i];
            bool isSelected = (selectedSongIndex_ == static_cast<int>(i));

            // Check if file exists
            bool fileExists = !song.getFilePath().empty() && 
                std::ifstream(song.getFilePath()).good();

            // Display: Index. Title - Artist (Duration) or (File missing)
            std::string label;
            if (fileExists) {
                label = std::to_string(i + 1) + ". " + 
                    song.getTitle() + " - " + song.getArtist() + 
                    " (" + Utils::formatDuration(song.getDuration()) + ")";
            } else {
                label = std::to_string(i + 1) + ". " + 
                    song.getTitle() + " (File missing)";
            }

            // Grey out if file missing
            if (!fileExists) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
            }

            if (ImGui::Selectable(label.c_str(), isSelected,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                selectedSongIndex_ = static_cast<int>(i);

                // Double-click to play
                if (ImGui::IsMouseDoubleClicked(0)) {
                    if (fileExists) {
                        if (controller_) {
                            std::vector<Core::FileDTO> dtoSongs;
                            const auto& songs = currentPlaylist_.getSongs();
                            dtoSongs.reserve(songs.size());
                            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
                            controller_->playPlaylist(dtoSongs, static_cast<int>(i));
                        }
                        if (onSongDoubleClick_) {
                            onSongDoubleClick_(song);
                        }
                    } else {
                        Logger::getInstance().log(Logger::Level::WARNING, 
                            "File not found: " + song.getTitle());
                    }
                }
            }

            if (!fileExists) {
                ImGui::PopStyleColor();
            }

            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (fileExists) {
                    if (ImGui::MenuItem("Play")) {
                        if (controller_) {
                            std::vector<Core::FileDTO> dtoSongs;
                            const auto& songs = currentPlaylist_.getSongs();
                            dtoSongs.reserve(songs.size());
                            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
                            controller_->playPlaylist(dtoSongs, static_cast<int>(i));
                        }
                    }
                    if (ImGui::MenuItem("Add to Queue")) {
                        if (controller_) {
                            auto queue = controller_->getQueueController();
                            if (queue) {
                                queue->addToQueue(song.toFileDTO());
                            }
                        }
                    }
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "File not found");
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Remove from Playlist")) {
                    if (controller_) {
                        auto playlistController = controller_->getPlaylistController();
                        if (playlistController) {
                            playlistController->removeSongFromPlaylist(currentPlaylist_.getId(), static_cast<int>(i));
                            // Refresh current playlist
                            currentPlaylist_ = playlistController->getPlaylistById(currentPlaylist_.getId());
                        }
                    }
                }
                ImGui::EndPopup();
            }
        }
    }

    ImGui::EndChild();

    // Add Song Dialog
    if (showAddSongDialog_) {
        renderAddSongDialog();
    }

    // Delete Confirmation Dialog
    if (showDeleteConfirmDialog_) {
        ImGui::OpenPopup("Confirm Delete");
    }
    
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    
    if (ImGui::BeginPopupModal("Confirm Delete", nullptr, 
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Are you sure you want to delete this playlist?");
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "\"%s\"", currentPlaylist_.getName().c_str());
        ImGui::Separator();
        
        if (ImGui::Button("Yes, Delete", ImVec2(120, 0))) {
            if (controller_) {
                auto playlistController = controller_->getPlaylistController();
                if (playlistController) {
                    playlistController->deletePlaylist(currentPlaylist_.getId());
                }
            }
            showDeleteConfirmDialog_ = false;
            ImGui::CloseCurrentPopup();
            showListView();
        }
        
        ImGui::SameLine();
        
        if (ImGui::Button("No, Cancel", ImVec2(120, 0))) {
            showDeleteConfirmDialog_ = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

void PlaylistWindow::renderHistoryView() {
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "Recently Played");

    ImGui::SameLine(width_ - 100);
    if (ImGui::Button("Clear", ImVec2(80, 0))) {
        if (controller_) {
            auto playlistController = controller_->getPlaylistController();
            if (playlistController) {
                playlistController->clearHistory();
                historySongs_.clear();
            }
        }
    }

    ImGui::Separator();

    float listHeight = height_ - 100.0f;
    ImGui::BeginChild("HistoryList", ImVec2(0, listHeight), true);

    if (historySongs_.empty()) {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No history yet");
        ImGui::TextWrapped("Songs you play will appear here");
    } else {
        for (size_t i = 0; i < historySongs_.size(); i++) {
            const auto& song = historySongs_[i];

            std::string label = song.getTitle() + " - " + song.getArtist();

            if (ImGui::Selectable(label.c_str(), false,
                                  ImGuiSelectableFlags_AllowDoubleClick)) {
                // Double-click to replay
                if (ImGui::IsMouseDoubleClicked(0)) {
                    if (controller_) {
                        auto playback = controller_->getPlaybackController();
                        if (playback) {
                            playback->playSong(song.toFileDTO());
                        }
                    }
                }
            }

            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Play Again")) {
                    if (controller_) {
                        auto playback = controller_->getPlaybackController();
                        if (playback) {
                            playback->playSong(song.toFileDTO());
                        }
                    }
                }
                if (ImGui::MenuItem("Add to Queue")) {
                    if (controller_) {
                        auto queue = controller_->getQueueController();
                        if (queue) {
                            queue->addToQueue(song.toFileDTO());
                        }
                    }
                }
                // Add to Playlist submenu
                if (ImGui::BeginMenu("Add to Playlist")) {
                    if (playlists_.empty()) {
                        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No playlists");
                    } else {
                        for (const auto& pl : playlists_) {
                            if (ImGui::MenuItem(pl.getName().c_str())) {
                                if (controller_) {
                                    auto playlistController = controller_->getPlaylistController();
                                    if (playlistController) {
                                        playlistController->addSongToPlaylist(pl.getId(), song);
                                    }
                                }
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndPopup();
            }
        }
    }

    ImGui::EndChild();
}

void PlaylistWindow::renderCreateDialog() {
    ImGui::OpenPopup("Create Playlist");

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Create Playlist", nullptr, 
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter playlist name:");
        ImGui::SetNextItemWidth(250);
        if (ImGui::InputText("##playlistname", newPlaylistNameBuffer_, 
                         sizeof(newPlaylistNameBuffer_))) {
            createPlaylistError_.clear();
        }

        // Error message
        if (!createPlaylistError_.empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", createPlaylistError_.c_str());
        }

        ImGui::Separator();

        if (ImGui::Button("Create", ImVec2(120, 0))) {
            std::string name(newPlaylistNameBuffer_);
            if (!name.empty() && controller_) {
                auto playlistController = controller_->getPlaylistController();
                if (playlistController) {
                    // Check for duplicate name
                    if (playlistController->playlistNameExists(name)) {
                        createPlaylistError_ = "Playlist name already exists!";
                    } else {
                        playlistController->createPlaylist(name);
                        refresh();
                        showCreateDialog_ = false;
                        createPlaylistError_.clear();
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showCreateDialog_ = false;
            createPlaylistError_.clear();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void PlaylistWindow::renderAddSongDialog() {
    ImGui::OpenPopup("Add Song to Playlist");

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(400, 400), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("Add Song to Playlist", nullptr, 
                                ImGuiWindowFlags_NoResize)) {
        ImGui::Text("Select songs from your library:");
        ImGui::Separator();

        // Get all songs from library
        std::vector<MediaFileMetadata> librarySongs;
        if (controller_) {
            auto library = controller_->getLibraryController();
            if (library) {
                librarySongs = library->getAllSongs();
            }
        }

        ImGui::Text("Selected: %zu songs", selectedSongsToAdd_.size());
        
        ImGui::BeginChild("SongList", ImVec2(0, 260), true);
        
        if (librarySongs.empty()) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
                "No songs in library. Open a folder first.");
        } else {
            for (const auto& song : librarySongs) {
                // Check if song is selected
                bool isSelected = false;
                for (const auto& s : selectedSongsToAdd_) {
                    if (s.getFilePath() == song.getFilePath()) {
                        isSelected = true;
                        break;
                    }
                }
                
                std::string label = song.getTitle() + " - " + song.getArtist();
                
                if (ImGui::Checkbox(("##" + song.getFilePath()).c_str(), &isSelected)) {
                    if (isSelected) {
                        selectedSongsToAdd_.push_back(song);
                    } else {
                        // Remove from selection
                        selectedSongsToAdd_.erase(
                            std::remove_if(selectedSongsToAdd_.begin(), selectedSongsToAdd_.end(),
                                [&song](const MediaFileMetadata& s) { return s.getFilePath() == song.getFilePath(); }),
                            selectedSongsToAdd_.end());
                    }
                }
                ImGui::SameLine();
                ImGui::Text("%s", label.c_str());
            }
        }
        
        ImGui::EndChild();

        ImGui::Separator();

        if (ImGui::Button("Confirm Add", ImVec2(120, 0))) {
            // Add all selected songs
            if (controller_ && !selectedSongsToAdd_.empty()) {
                auto playlistController = controller_->getPlaylistController();
                if (playlistController) {
                    for (const auto& song : selectedSongsToAdd_) {
                        playlistController->addSongToPlaylist(currentPlaylist_.getId(), song);
                    }
                    currentPlaylist_ = playlistController->getPlaylistById(currentPlaylist_.getId());
                }
            }
            selectedSongsToAdd_.clear();
            showAddSongDialog_ = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            selectedSongsToAdd_.clear();
            showAddSongDialog_ = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void PlaylistWindow::renderSmartPlaylistDialog() {
    ImGui::OpenPopup("Create Smart Playlist");

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("Create Smart Playlist", nullptr, 
                                ImGuiWindowFlags_NoResize)) {
        ImGui::Text("Create a playlist from songs matching Artist, Album, or Genre:");
        ImGui::Separator();

        // Filter type selection
        ImGui::Text("Filter by:");
        ImGui::SameLine();
        ImGui::RadioButton("Artist", &smartPlaylistFilterType_, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Album", &smartPlaylistFilterType_, 1);
        ImGui::SameLine();
        ImGui::RadioButton("Genre", &smartPlaylistFilterType_, 2);

        ImGui::Separator();

        // Search box
        ImGui::Text("Search:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(200);
        ImGui::InputTextWithHint("##smartsearch", "Type to filter...", 
                                 smartPlaylistSearchBuffer_, sizeof(smartPlaylistSearchBuffer_));

        // List of Artists, Albums, or Genres
        const std::vector<std::string>* currentListPtr = nullptr;
        int* selectedIndexPtr = nullptr;
        const char* emptyMsg = "";
        
        if (smartPlaylistFilterType_ == 0) {
            currentListPtr = &artistList_;
            selectedIndexPtr = &selectedArtistIndex_;
            emptyMsg = "No artists found. Open a music folder first.";
        } else if (smartPlaylistFilterType_ == 1) {
            currentListPtr = &albumList_;
            selectedIndexPtr = &selectedAlbumIndex_;
            emptyMsg = "No albums found. Open a music folder first.";
        } else {
            currentListPtr = &genreList_;
            selectedIndexPtr = &selectedGenreIndex_;
            emptyMsg = "No genres found. Open a music folder first.";
        }
        
        const std::vector<std::string>& currentList = *currentListPtr;
        int& selectedIndex = *selectedIndexPtr;
        
        const char* filterNames[] = {"Artist", "Album", "Genre"};
        ImGui::Text("Select %s:", filterNames[smartPlaylistFilterType_]);
        
        ImGui::BeginChild("FilterList", ImVec2(0, 160), true);
        
        // Filter list by search term
        std::string searchTerm(smartPlaylistSearchBuffer_);
        std::string searchLower = searchTerm;
        std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);
        
        if (currentList.empty()) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "%s", emptyMsg);
        } else {
            for (size_t i = 0; i < currentList.size(); ++i) {
                // Apply search filter
                if (!searchTerm.empty()) {
                    std::string itemLower = currentList[i];
                    std::transform(itemLower.begin(), itemLower.end(), itemLower.begin(), ::tolower);
                    if (itemLower.find(searchLower) == std::string::npos) {
                        continue; // Skip items that don't match
                    }
                }
                
                bool isSelected = (selectedIndex == static_cast<int>(i));
                if (ImGui::Selectable(currentList[i].c_str(), isSelected)) {
                    selectedIndex = static_cast<int>(i);
                    
                    // Auto-suggest playlist name
                    std::string suggested = currentList[i] + " Playlist";
                    strncpy(smartPlaylistNameBuffer_, suggested.c_str(), 
                            sizeof(smartPlaylistNameBuffer_) - 1);
                    smartPlaylistError_.clear();
                }
            }
        }
        
        ImGui::EndChild();

        ImGui::Separator();

        // Playlist name input
        ImGui::Text("Playlist Name:");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##smartname", smartPlaylistNameBuffer_, 
                             sizeof(smartPlaylistNameBuffer_))) {
            smartPlaylistError_.clear();
        }

        // Error message
        if (!smartPlaylistError_.empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", smartPlaylistError_.c_str());
        }

        ImGui::Separator();

        // Buttons
        bool canCreate = (selectedIndex >= 0) && 
                         (strlen(smartPlaylistNameBuffer_) > 0);
        
        if (!canCreate) {
            ImGui::BeginDisabled();
        }
        
        if (ImGui::Button("Create", ImVec2(120, 0))) {
            std::string name(smartPlaylistNameBuffer_);
            
            // Check for duplicate name
            if (controller_) {
                auto playlistController = controller_->getPlaylistController();
                if (playlistController) {
                    if (playlistController->playlistNameExists(name)) {
                        smartPlaylistError_ = "Playlist name already exists!";
                    } else {
                        // Create smart playlist
                        const char* filterTypes[] = {"artist", "album", "genre"};
                        std::string filterType = filterTypes[smartPlaylistFilterType_];
                        std::string filterValue = currentList[selectedIndex];
                        
                        playlistController->createSmartPlaylist(name, filterType, filterValue);
                        refresh();
                        
                        showSmartPlaylistDialog_ = false;
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
        }
        
        if (!canCreate) {
            ImGui::EndDisabled();
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showSmartPlaylistDialog_ = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

// ============================================================================
// PRIVATE - DATA
// ============================================================================

void PlaylistWindow::updateData() {
    if (!controller_) return;

    auto playlistController = controller_->getPlaylistController();
    if (playlistController) {
        playlists_ = playlistController->getAllPlaylists();
        // historySongs_ = manager->getHistory(50); // Old logic

        // Refresh the current playlist if detail view is open
        if (viewMode_ == PlaylistViewMode::DETAIL_VIEW && currentPlaylist_.getId() >= 0) {
            currentPlaylist_ = playlistController->getPlaylistById(currentPlaylist_.getId());
        }
        
        historySongs_ = playlistController->getHistory();
    }
}


void PlaylistWindow::renderSidebarList() {
    updateData();
    
    // Header - New Playlist
    if (ImGui::Button("+ New Playlist", ImVec2(-1, 0))) {
        showCreateDialog_ = true;
        memset(newPlaylistNameBuffer_, 0, sizeof(newPlaylistNameBuffer_));
        createPlaylistError_.clear();
    }
    
    // Smart Playlist Button
    if (ImGui::Button("Smart Playlist", ImVec2(-1, 0))) {
        showSmartPlaylistDialog_ = true;
        smartPlaylistFilterType_ = 0;
        selectedArtistIndex_ = -1;
        selectedAlbumIndex_ = -1;
        selectedGenreIndex_ = -1;
        memset(smartPlaylistNameBuffer_, 0, sizeof(smartPlaylistNameBuffer_));
        memset(smartPlaylistSearchBuffer_, 0, sizeof(smartPlaylistSearchBuffer_));
        smartPlaylistError_.clear();
        
        // Cache artist/album/genre lists
        if (controller_) {
            auto library = controller_->getLibraryController();
            if (library) {
                artistList_ = library->getAllArtists();
                albumList_ = library->getAllAlbums();
                genreList_ = library->getAllGenres();
            }
        }
    }
    
    ImGui::Separator();
    
    // Favorites playlist (first in list) - always shows
    {
        bool isFavSelected = (currentPlaylist_.getId() == App::PlaylistController::FAVORITES_PLAYLIST_ID);
        if (ImGui::Selectable("❤ Favorites", isFavSelected)) {
            if (!isFavSelected) {
                // Load Favorites playlist
                if (controller_) {
                    auto playlistController = controller_->getPlaylistController();
                    if (playlistController) {
                        currentPlaylist_ = playlistController->getFavoritesPlaylist();
                        if (onPlaylistSelected_) {
                            onPlaylistSelected_(App::PlaylistController::FAVORITES_PLAYLIST_ID);
                        }
                    }
                }
            }
        }
    }
    
    // User-created playlists
    if (playlists_.empty()) {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "(No other playlists)");
    } else {
        for (const auto& playlist : playlists_) {
            bool isSelected = (currentPlaylist_.getId() == playlist.getId());
            if (ImGui::Selectable(playlist.getName().c_str(), isSelected)) {
                // Switch to detail view logic handled by MainWindow via callback
                if (isSelected) {
                    // Already selected
                } else {
                    currentPlaylist_ = playlist;
                    if (onPlaylistSelected_) {
                        onPlaylistSelected_(playlist.getId());
                    }
                }
            }
            
            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Play")) {
                     if (controller_ && !playlist.getSongs().empty()) {
                        std::vector<Core::FileDTO> dtoSongs;
                        const auto& songs = playlist.getSongs();
                        dtoSongs.reserve(songs.size());
                        for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
                        controller_->playPlaylist(dtoSongs, 0);
                    }
                }
                if (ImGui::MenuItem("Delete")) {
                     if (controller_) {
                        auto playlistController = controller_->getPlaylistController();
                        if (playlistController) {
                            playlistController->deletePlaylist(playlist.getId());
                            refresh();
                        }
                    }
                }
                ImGui::EndPopup();
            }
        }
    }

    // Dialogs
    if (showCreateDialog_) {
        renderCreateDialog();
    }
    if (showSmartPlaylistDialog_) {
        renderSmartPlaylistDialog();
    }
}

void PlaylistWindow::renderDetailContent() {
    // Render detail view logic reuse
    // We can reuse renderDetailView() but we need to ensure it fits the container
    // renderDetailView() uses BeginChild internally? Yes.
    
    if (currentPlaylist_.getId() < 0) {
        ImGui::Text("Select a playlist to view details");
        return;
    }
    
    // Check if this is Favorites playlist and refresh it dynamically
    bool isFavorites = (currentPlaylist_.getId() == App::PlaylistController::FAVORITES_PLAYLIST_ID);
    if (isFavorites && controller_) {
        auto playlistController = controller_->getPlaylistController();
        if (playlistController) {
            currentPlaylist_ = playlistController->getFavoritesPlaylist();
        }
    }
    
    // Reuse renderDetailView logic directly inside the parent window
    // Modify renderDetailView to be "Content" focused
    
    ImGui::TextColored(ImVec4(0.3f, 0.7f, 1.0f, 1.0f), "%s", currentPlaylist_.getName().c_str());
    ImGui::Text("%zu songs%s", 
        currentPlaylist_.getSongCount(),
        isFavorites ? "" : (" | Created: " + currentPlaylist_.getCreatedAt().substr(0, 10)).c_str());
        
    ImGui::Separator();
    
    // Toolbar
    if (ImGui::Button("Play All")) {
         if (controller_ && !currentPlaylist_.getSongs().empty()) {
            std::vector<Core::FileDTO> dtoSongs;
            const auto& songs = currentPlaylist_.getSongs();
            dtoSongs.reserve(songs.size());
            for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
            controller_->playPlaylist(dtoSongs, 0);
        }
    }
    
    // Hide "Add Song" and "Delete" buttons for Favorites playlist
    if (!isFavorites) {
        ImGui::SameLine();
        if (ImGui::Button("Add Song")) {
            showAddSongDialog_ = true;
            selectedSongsToAdd_.clear();
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete")) {
            showDeleteConfirmDialog_ = true;
        }
    }
    
    ImGui::Separator();
    
    // Song List Table
    ImGui::BeginChild("PlaylistSongsContent", ImVec2(0, 0), true);
    
     if (currentPlaylist_.getSongs().empty()) {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
            isFavorites ? "No favorite songs yet. Right-click songs to add to favorites." 
                       : "Playlist is empty");
    } else {
        // Reuse list logic... simplified
        const auto& songs = currentPlaylist_.getSongs();
        for (size_t i = 0; i < songs.size(); i++) {
             const auto& song = songs[i];
             // Render simple list item
             std::string label = std::to_string(i + 1) + ". " + song.getTitle() + " - " + song.getArtist();
             if (ImGui::Selectable(label.c_str(), selectedSongIndex_ == (int)i, ImGuiSelectableFlags_AllowDoubleClick)) {
                 selectedSongIndex_ = (int)i;
                 if (ImGui::IsMouseDoubleClicked(0)) {
                      if (controller_) {
                          std::vector<Core::FileDTO> dtoSongs;
                          const auto& songs = currentPlaylist_.getSongs();
                          dtoSongs.reserve(songs.size());
                          for (const auto& s : songs) dtoSongs.push_back(s.toFileDTO());
                          controller_->playPlaylist(dtoSongs, (int)i);
                      }
                 }
             }
             
             // Context menu for Favorites - allow removing from favorites
             if (isFavorites && ImGui::BeginPopupContextItem()) {
                 if (ImGui::MenuItem("Play")) {
                     if (controller_) {
                           std::vector<Core::FileDTO> dtoSongs;
                           dtoSongs.reserve(currentPlaylist_.getSongs().size());
                           for (const auto& s : currentPlaylist_.getSongs()) dtoSongs.push_back(s.toFileDTO());
                          controller_->playPlaylist(dtoSongs, (int)i);
                     }
                 }
                 if (ImGui::MenuItem("Remove from Favorites")) {
                     if (controller_) {
                         auto playlistController = controller_->getPlaylistController();
                         if (playlistController) {
                             playlistController->toggleFavorite(song);
                         }
                     }
                 }
                 ImGui::EndPopup();
             }
        }
    }
    ImGui::EndChild();
    
    // Dialogs
    if (showAddSongDialog_) renderAddSongDialog();
    if (showDeleteConfirmDialog_ && !isFavorites) {
          // Simplified delete confirm
          if (controller_) {
             auto playlistController = controller_->getPlaylistController();
             if (playlistController) playlistController->deletePlaylist(currentPlaylist_.getId());
          }
          showDeleteConfirmDialog_ = false;
          // Notify main window to switch back if needed? 
          // For now just clear current
          currentPlaylist_ = Playlist();
    }
}


} // namespace App
