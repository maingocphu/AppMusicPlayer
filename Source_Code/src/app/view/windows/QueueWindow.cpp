#include "include/app/view/windows/QueueWindow.h"
#include "include/utils/Logger.h"

#include <imgui.h>

namespace App {

// ============================================================================

// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

/**
 * @brief Construct a new Queue Window object.
 * 
 * Registers a callback with the QueueController to handle 
 * automatic updates when the queue changes.
 * 
 * @param controller Shared pointer to the central application controller.
 */
QueueWindow::QueueWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "QueueWindow created");

    // Register callback for event-driven updates
    if (controller_) {
        auto queue = controller_->getQueueController();
        if (queue) {
            // Use weak_ptr if QueueWindow lifetime implies unregistration, 
            // but for now we assume QueueWindow lives with App or Controller.
            queue->addQueueChangedCallback([this]() {
                isDirty_ = true;
            });
        }
    }

    refresh();
}

QueueWindow::~QueueWindow() {
    Logger::getInstance().log(Logger::Level::INFO, "QueueWindow destroyed");
}

// ============================================================================
// RENDERING
// ============================================================================

// ============================================================================
// RENDERING
// ============================================================================

/**
 * @brief Render the queue window.
 * 
 * Sets up the window size and position, then renders the 
 * header, queue list, and playback controls.
 */
void QueueWindow::render() {
    updateState();

    ImGui::SetNextWindowPos(ImVec2(posX_, posY_), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Always);

    ImGui::Begin("Queue", nullptr, 
                 ImGuiWindowFlags_NoCollapse | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove);

    renderContent();

    ImGui::End();
}

/**
 * @brief Render the inner content of the queue window.
 * 
 * Orchestrates the rendering of the header, separator, logic list, 
 * and bottom controls.
 */
void QueueWindow::renderContent() {
    updateState();
    renderHeader();
    ImGui::Separator();
    renderQueueList();
    ImGui::Separator();
    renderControls();
}

void QueueWindow::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void QueueWindow::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

// ============================================================================
// STATE
// ============================================================================

void QueueWindow::refresh() {
    updateState();
}

// ============================================================================
// PRIVATE - RENDERING
// ============================================================================

void QueueWindow::renderHeader() {
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "Now Playing Queue");
    
    ImGui::SameLine(width_ - 80);
    
    if (ImGui::Button("Clear", ImVec2(60, 0))) {
        if (controller_) {
            auto queue = controller_->getQueueController();
            if (queue) {
                queue->clearQueue();
            }
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Clear all songs from queue");
    }

    // Queue info
    ImGui::Text("%zu songs", queueSongs_.size());
}

void QueueWindow::renderQueueList() {
    // Calculate available height for the list (minus header and controls)
    float listHeight = height_ - 150.0f;
    
    ImGui::BeginChild("QueueList", ImVec2(0, listHeight), true);

    if (queueSongs_.empty()) {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Queue is empty");
        ImGui::TextWrapped("Add songs from Library or play a playlist");
    } else {
        // Hint for drag-and-drop
        if (queueSongs_.size() >= 2) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 0.7f), "Drag to reorder");
        }
        
        for (size_t i = 0; i < queueSongs_.size(); i++) {
            const auto& song = queueSongs_[i];
            bool isCurrent = (static_cast<int>(i) == currentPlayingIndex_);
            int itemIndex = static_cast<int>(i);

            ImGui::PushID(itemIndex);
            
            // Highlight the currently playing song
            if (isCurrent) {
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.18f, 0.72f, 0.47f, 0.7f));
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.23f, 0.77f, 0.52f, 0.8f));
            }

            // Selectable item for each song
            std::string label = std::to_string(i + 1) + ". " + song.getDisplayName();
            if (label.length() > 30) {
                label = label.substr(0, 27) + "...";
            }

            bool isSelected = ImGui::Selectable(label.c_str(), isCurrent, 
                                  ImGuiSelectableFlags_AllowDoubleClick);
            
            // Handle double-click to play
            if (isSelected && ImGui::IsMouseDoubleClicked(0)) {
                if (controller_) {
                    auto queue = controller_->getQueueController();
                    if (queue) {
                        auto targetSong = queue->jumpTo(itemIndex);
                        if (targetSong.id >= 0) {
                            auto playback = controller_->getPlaybackController();
                            if (playback) {
                                playback->playSong(targetSong);
                            }
                        }
                    }
                }
            }

            // ============================================================
            // DRAG SOURCE - Start dragging this item
            // ============================================================
            if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
                // Store in member variable to avoid lifetime issues
                dragSourceIndex_ = itemIndex;
                
                // Set payload with the member variable (stable address)
                ImGui::SetDragDropPayload("QUEUE_ITEM", &dragSourceIndex_, sizeof(int));
                
                // Drag preview tooltip
                ImGui::Text("Moving: %s", song.getDisplayName().c_str());
                
                ImGui::EndDragDropSource();
            }

            // ============================================================
            // DROP TARGET - Accept drops on this item
            // ============================================================
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("QUEUE_ITEM")) {
                    int sourceIndex = *(const int*)payload->Data;
                    
                    // Perform the move operation
                    if (sourceIndex != itemIndex && sourceIndex >= 0 && controller_) {
                        auto queue = controller_->getQueueController();
                        if (queue) {
                            queue->moveInQueue(sourceIndex, itemIndex);
                            Logger::getInstance().log(Logger::Level::DEBUG,
                                "Queue reordered: " + std::to_string(sourceIndex) + 
                                " -> " + std::to_string(itemIndex));
                        }
                    }
                    
                    // Reset drag state
                    dragSourceIndex_ = -1;
                }
                
                ImGui::EndDragDropTarget();
            }

            if (isCurrent) {
                ImGui::PopStyleColor(2);
            }

            // Tooltip with full info (only when not dragging)
            if (ImGui::IsItemHovered() && dragSourceIndex_ < 0) {
                ImGui::SetTooltip("%s\n%s", 
                    song.getDisplayName().c_str(),
                    song.metadata.artist.c_str());
            }

            // Context menu for each song
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Remove from Queue")) {
                    if (controller_) {
                        auto queue = controller_->getQueueController();
                        if (queue) {
                            queue->removeFromQueue(itemIndex);
                        }
                    }
                }
                if (ImGui::MenuItem("Play Next")) {
                    // Move up, right after the currently playing song
                    if (controller_ && currentPlayingIndex_ >= 0) {
                        auto queue = controller_->getQueueController();
                        if (queue && itemIndex != currentPlayingIndex_ + 1) {
                            queue->moveInQueue(itemIndex, currentPlayingIndex_ + 1);
                        }
                    }
                }
                ImGui::EndPopup();
            }

            ImGui::PopID();
        }
    }

    ImGui::EndChild();
}

void QueueWindow::renderControls() {
    if (!controller_) return;

    auto queue = controller_->getQueueController();
    if (!queue) return;

    // Shuffle toggle
    bool shuffleOn = (queue->getShuffleMode() == Core::ShuffleMode::ON);
    if (ImGui::Checkbox("Shuffle", &shuffleOn)) {
        queue->toggleShuffle();
    }

    ImGui::SameLine();

    // Repeat button (cycle through modes)
    Core::RepeatMode repeatMode = queue->getRepeatMode();
    std::string repeatLabel;
    switch (repeatMode) {
        case Core::RepeatMode::OFF:
            repeatLabel = "Repeat: Off";
            break;
        case Core::RepeatMode::REPEAT_ONE:
            repeatLabel = "Repeat: One";
            break;
        case Core::RepeatMode::REPEAT_ALL:
            repeatLabel = "Repeat: All";
            break;
    }

    if (ImGui::Button(repeatLabel.c_str())) {
        queue->cycleRepeatMode();
    }
}

// ============================================================================
// PRIVATE - STATE
// ============================================================================

void QueueWindow::updateState() {
    if (!controller_) return;

    // Only update if dirty (Event-Driven)
    if (isDirty_) {
        auto queue = controller_->getQueueController();
        if (queue) {
            queueSongs_ = queue->getQueue();
            currentPlayingIndex_ = queue->getCurrentIndex();
            isDirty_ = false; // Reset flag
        }
    }
}

} // namespace App
