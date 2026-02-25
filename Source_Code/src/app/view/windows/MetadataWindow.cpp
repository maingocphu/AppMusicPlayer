#include "include/app/view/windows/MetadataWindow.h"
#include "include/utils/Logger.h"
#include "include/core/ITextureService.h" // [NEW] Use Interface
#include "include/utils/StringUtils.h"
#include "include/utils/IconsFontAwesome6.h"

#include <imgui.h>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

MetadataWindow::MetadataWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "MetadataWindow created");
}

MetadataWindow::~MetadataWindow() {
    Logger::getInstance().log(Logger::Level::INFO, "MetadataWindow destroyed");
}

// ============================================================================
// RENDERING
// ============================================================================

void MetadataWindow::render() {
    ImGui::Begin("Song Info", nullptr, 
                 ImGuiWindowFlags_NoCollapse | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove);

    renderContent();

    ImGui::End();
}

void MetadataWindow::renderContent() {
    if (showNowPlaying_) {
        updateFromNowPlaying();
    }

    if (hasData_) {
        renderCoverArt();
        ImGui::Separator();
        renderMetadata();
        ImGui::Separator();
        renderAudioProperties();
        ImGui::Separator();
        renderFileInfo();
    } else {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
                          "No song selected");
        ImGui::Text("Select or play a song to see its info");
    }
}

void MetadataWindow::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void MetadataWindow::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

// ============================================================================
// STATE
// ============================================================================

// ============================================================================
// STATE
// ============================================================================

/**
 * @brief Display metadata for a specific song.
 * 
 * Updates the internal state with the song details and triggers
 * loading of cover art if available.
 * 
 * @param song The song data to display.
 */
void MetadataWindow::showSong(const Core::FileDTO& song) {
    currentSong_ = song;
    hasData_ = (song.id >= 0);
    showNowPlaying_ = false;

    if (hasData_) {
        loadCoverArt();
    }
}

void MetadataWindow::showNowPlaying() {
    showNowPlaying_ = true;
}

void MetadataWindow::clear() {
    currentSong_ = Core::FileDTO();
    hasData_ = false;
    hasCover_ = false;
    coverTextureId_ = 0;
}

// ============================================================================
// PRIVATE - RENDERING
// ============================================================================

void MetadataWindow::renderCoverArt() {
    // Cover Art placeholder [MM-02]
    float coverSize = width_ - 20.0f;
    
    if (hasCover_ && coverTextureId_ != 0) {
        // Render actual cover art
        ImGui::Image((ImTextureID)(intptr_t)coverTextureId_, 
                     ImVec2(coverSize, coverSize));
    } else {
        // Placeholder
        ImGui::BeginChild("CoverPlaceholder", ImVec2(coverSize, coverSize), true);
        
        ImVec2 center = ImGui::GetWindowSize();
        center.x /= 2;
        center.y /= 2;
        
        ImGui::SetCursorPos(ImVec2(center.x - 30, center.y - 10));
        ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.4f, 1.0f), "No Cover");
        
        ImGui::EndChild();
    }
}

void MetadataWindow::renderMetadata() {
    const auto& meta = currentSong_.metadata;

    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "Metadata");

    // Title
    ImGui::Text("Title:");
    ImGui::SameLine(80);
    ImGui::TextWrapped("%s", currentSong_.getDisplayName().c_str());

    // Favorite Button
    ImGui::SameLine();
    bool isFav = false;
    if (controller_ && controller_->getPlaylistController()) {
        auto playlistController = controller_->getPlaylistController();
        isFav = playlistController->isFavorite(currentSong_.filePath);
        
        // [User Request] Heart Icon (Red if favorite, Grey if not)
        ImVec4 heartColor = isFav ? ImVec4(1.0f, 0.2f, 0.2f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, heartColor);
        if (ImGui::SmallButton(ICON_FA_HEART)) {
            // Needed to convert core::filedto from metadatawindow to mediafilemetadata? 
            // toggleFavorite takes MediaFileMetadata
            App::MediaFileMetadata meta(currentSong_); 
            playlistController->toggleFavorite(meta);
        }
        ImGui::PopStyleColor();

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(isFav ? "Remove from Favorites" : "Add to Favorites");
        }
    }

    // Artist
    ImGui::Text("Artist:");
    ImGui::SameLine(80);
    ImGui::TextWrapped("%s", meta.artist.empty() ? "Unknown" : meta.artist.c_str());

    // Album
    ImGui::Text("Album:");
    ImGui::SameLine(80);
    ImGui::TextWrapped("%s", meta.album.empty() ? "Unknown" : meta.album.c_str());

    // Year (string in Types.h)
    if (!meta.year.empty()) {
        ImGui::Text("Year:");
        ImGui::SameLine(80);
        ImGui::Text("%s", meta.year.c_str());
    }

    // Genre
    if (!meta.genre.empty()) {
        ImGui::Text("Genre:");
        ImGui::SameLine(80);
        ImGui::Text("%s", meta.genre.c_str());
    }
}

void MetadataWindow::renderAudioProperties() {
    const auto& meta = currentSong_.metadata;

    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "Audio");

    // Duration - [FIX] Compute from durationSeconds if durationFormatted is default
    ImGui::Text("Duration:");
    ImGui::SameLine(80);
    std::string durationStr = meta.durationFormatted;
    if (durationStr.empty() || durationStr == "00:00") {
        // Compute from durationSeconds
        int totalSecs = meta.durationSeconds;
        int mins = totalSecs / 60;
        int secs = totalSecs % 60;
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
        durationStr = buf;
    }
    ImGui::Text("%s", durationStr.c_str());

    // Bitrate
    if (meta.bitrate > 0) {
        ImGui::Text("Bitrate:");
        ImGui::SameLine(80);
        ImGui::Text("%d kbps", meta.bitrate);
    }

    // Codec (if available)
    if (!meta.codec.empty()) {
        ImGui::Text("Codec:");
        ImGui::SameLine(80);
        ImGui::Text("%s", meta.codec.c_str());
    }

    // Resolution (for video)
    if (!meta.resolution.empty()) {
        ImGui::Text("Resolution:");
        ImGui::SameLine(80);
        ImGui::Text("%s", meta.resolution.c_str());
    }
}

void MetadataWindow::renderFileInfo() {
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "File");

    // File name
    ImGui::Text("Name:");
    ImGui::SameLine(80);
    ImGui::TextWrapped("%s", currentSong_.fileName.c_str());

    // Media Type
    ImGui::Text("Type:");
    ImGui::SameLine(80);
    const char* typeStr = "Unknown";
    switch (currentSong_.type) {
        case Core::MediaType::AUDIO: typeStr = "Audio"; break;
        case Core::MediaType::VIDEO: typeStr = "Video"; break;
        default: break;
    }
    ImGui::Text("%s", typeStr);

    // Full path (truncated)
    ImGui::Text("Path:");
    ImGui::SameLine(80);
    
    // Tooltip cho full path
    std::string truncatedPath = currentSong_.filePath;
    if (truncatedPath.length() > 30) {
        truncatedPath = "..." + truncatedPath.substr(truncatedPath.length() - 27);
    }
    ImGui::Text("%s", truncatedPath.c_str());
    
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", currentSong_.filePath.c_str());
    }
}

void MetadataWindow::loadCoverArt() {
    hasCover_ = false;
    coverTextureId_ = 0;

    if (currentSong_.filePath.empty() || !controller_) {
        return;
    }

    // 1. Extract raw image data
    auto metaService = controller_->getMetadataService();
    if (!metaService) return;

    std::vector<uint8_t> data = metaService->extractCoverArt(currentSong_.filePath);

    if (data.empty()) {
        Logger::getInstance().log(Logger::Level::DEBUG, "No cover art found for: " + currentSong_.filePath);
        return;
    }

    // 2. Decode to Texture
    auto textureService = controller_->getTextureService();
    if (!textureService) return;

    coverTextureId_ = textureService->createTextureFromData(data.data(), data.size());
    if (coverTextureId_ != 0) {
        hasCover_ = true;
    }
}

void MetadataWindow::updateFromNowPlaying() {
    if (!controller_) return;

    auto state = controller_->getPlaybackState();
    
    if (state.hasSong()) {
        if (currentSong_.filePath != state.getCurrentSong().filePath) {
            // New song
            currentSong_ = state.getCurrentSong();
            hasData_ = true;
            loadCoverArt();
        }
    } else {
        hasData_ = false;
    }
}

} // namespace App
