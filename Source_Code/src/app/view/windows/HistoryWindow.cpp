#include "include/app/view/windows/HistoryWindow.h"
#include "include/utils/Logger.h"
#include "include/app/controller/playback/HistoryManager.h"
#include <imgui.h>
#include <set>

namespace App {

HistoryWindow::HistoryWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "HistoryWindow created");
}

HistoryWindow::~HistoryWindow() {
    Logger::getInstance().log(Logger::Level::INFO, "HistoryWindow destroyed");
}

// ============================================================================
// PUBLIC METHODS
// ============================================================================

/**
 * @brief Refresh the history list from the controller.
 * 
 * Fetches the latest history from HistoryManager, filters out duplicates,
 * and updates the internal list for display.
 */
void HistoryWindow::refresh() {
    if (controller_) {
        auto historyManager = controller_->getHistoryManager();
        if (historyManager) {
            auto rawHistory = historyManager->getHistory();
            
            // Filter out ALL duplicates from raw data (keep first/most recent occurrence)
            historySongs_.clear();
            std::set<std::string> seenPaths;
            for (const auto& song : rawHistory) {
                // Only add if we haven't seen this filePath before
                if (seenPaths.find(song.filePath) == seenPaths.end()) {
                    historySongs_.push_back(song);
                    seenPaths.insert(song.filePath);
                }
            }
            
            std::string topSong = historySongs_.empty() ? "None" : historySongs_.front().getDisplayName();
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "HistoryWindow::refresh() - Raw: " + std::to_string(rawHistory.size()) +
                ", Filtered: " + std::to_string(historySongs_.size()) + 
                ", Top: " + topSong);
        }
    }
}

void HistoryWindow::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void HistoryWindow::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

void HistoryWindow::render() {
    // Refresh data on every render to ensure "Move to Top" is seen immediately? 
    // Or optimize by only refreshing when notified?
    // For now, let's trust MainWindow to call refresh() via notifyViewUpdate -> refresh mechanism if we hooked it up.
    // But MainWindow only calls refresh() on LibraryWindow currently. 
    // We'll need to update that.
    
    // Begin Child
    if (ImGui::BeginChild("HistoryWindow", ImVec2(width_, height_), true)) {
        renderHeader();
        ImGui::Separator();
        renderTable();
    }
    ImGui::EndChild();
}

void HistoryWindow::renderHeader() {
    ImGui::Text("History (Recently Played)");
    ImGui::SameLine();
    
    // Make it clear this is chronological
    ImGui::TextDisabled("(Newest to Oldest)");

    ImGui::SameLine();
    float space = ImGui::GetContentRegionAvail().x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + space - 100.0f);
    
    if (ImGui::Button("Clear History")) {
        if (controller_) {
            auto historyManager = controller_->getHistoryManager();
            if (historyManager) {
                historyManager->clear();
                refresh();
            }
        }
    }
}

void HistoryWindow::renderTable() {
    if (historySongs_.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "No history available.");
        return;
    }

    ImGuiTableFlags tableFlags = 
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_SizingStretchProp;
        
    if (ImGui::BeginTable("HistoryTable", 3, tableFlags)) {
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Artist", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (size_t i = 0; i < historySongs_.size(); ++i) {
            const auto& song = historySongs_[i];
            
            ImGui::TableNextRow();
            
            // #
            ImGui::TableNextColumn();
            ImGui::Text("%zu", i + 1);
            
            // Title
            ImGui::TableNextColumn();
            bool isSelected = (selectedIndex_ == static_cast<int>(i));
            if (ImGui::Selectable(song.getDisplayName().c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                selectedIndex_ = static_cast<int>(i);
                
                // Double click to play
                if (ImGui::IsMouseDoubleClicked(0)) {
                    if (controller_) {
                        controller_->playSong(song);
                        // Refresh will happen automatically due to previous fix in AppCentralController
                    }
                }
            }

            // Context Menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Play Now")) {
                    if (controller_) controller_->playSong(song);
                }
                
                if (ImGui::MenuItem("Add to Queue")) {
                    if (controller_) {
                        auto queue = controller_->getQueueController();
                        if (queue) queue->addToQueue(song);
                    }
                }

                if (ImGui::BeginMenu("Add to Playlist")) {
                    if (controller_) {
                        auto playlistController = controller_->getPlaylistController();
                        if (playlistController) {
                            auto playlists = playlistController->getAllPlaylists();
                            if (playlists.empty()) {
                                ImGui::MenuItem("No playlists", nullptr, false, false);
                            } else {
                                for (const auto& pl : playlists) {
                                    if (ImGui::MenuItem(pl.getName().c_str())) {
                                        // History stores FileDTO, PlaylistController expects MediaFileMetadata
                                        // Need to convert
                                        App::MediaFileMetadata metaSong(song);
                                        playlistController->addSongToPlaylist(pl.getId(), metaSong);
                                    }
                                }
                            }
                        }
                    }
                    ImGui::EndMenu();
                }

                ImGui::EndPopup();
            }

            // Artist
            ImGui::TableNextColumn();
            ImGui::Text("%s", song.metadata.artist.c_str());
        }
        ImGui::EndTable();
    }
}

} // namespace App
