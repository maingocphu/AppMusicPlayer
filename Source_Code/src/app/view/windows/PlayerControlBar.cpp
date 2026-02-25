#include "include/app/view/windows/PlayerControlBar.h"
#include "include/utils/IconsFontAwesome6.h"
#include "include/utils/Logger.h"
#include "include/core/Constants.h"

#include <imgui.h>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

/**
 * @brief Construct a new Player Control Bar object.
 * 
 * @param controller Shared pointer to the central controller.
 */
PlayerControlBar::PlayerControlBar(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "PlayerControlBar created");
}

PlayerControlBar::~PlayerControlBar() {
    Logger::getInstance().log(Logger::Level::INFO, "PlayerControlBar destroyed");
}

// ============================================================================
// RENDERING
// ============================================================================

// ============================================================================
// RENDERING
// ============================================================================

/**
 * @brief Render the player control bar.
 * 
 * Draws the bottom bar containing:
 * - Left: Now Playing info (title, artist, cover placeholder).
 * - Center: Playback controls (Play, Pause, Next, Prev, Shuffle, Repeat) and Seek Bar.
 * - Right: Volume control and other toggles.
 * 
 * Uses a responsive layout with 3 main sections.
 */
void PlayerControlBar::render() {
    
    // Update state from controller
    updateState();

    ImGui::SetNextWindowPos(ImVec2(posX_, posY_), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(1.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Player Controls", nullptr, 
                 ImGuiWindowFlags_NoCollapse | 
                 ImGuiWindowFlags_NoTitleBar | 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    // Layout configuration
    float leftWidth = width_ * 0.30f;
    float centerWidth = width_ * 0.40f;
    float rightWidth = width_ * 0.30f;
    float mainHeight = height_;

    // 1. LEFT: Info (Album Art + Text) -- COMPACTED
    ImGui::SetCursorPos(ImVec2(0, 0));
    ImGui::BeginChild("LeftInfo", ImVec2(leftWidth, mainHeight), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::SetCursorPos(ImVec2(15, (mainHeight - 30) / 2)); // Shifted up slightly
    // Since we have a big header now, this bottom info can be simpler or just kept as small reminder
    renderNowPlaying();
    ImGui::EndChild();

    // 2. CENTER: Controls (Top) + Seek (Bottom) -- COMPACTED
    ImGui::SetCursorPos(ImVec2(leftWidth, 0));
    ImGui::BeginChild("CenterGroup", ImVec2(centerWidth, mainHeight), false, ImGuiWindowFlags_NoScrollbar);
    
    // Tighter vertical spacing
    float controlsHeight = 55.0f; // Increased for larger Play button
    float seekHeight = 15.0f;     // Slider
    float totalContentHeight = controlsHeight + seekHeight + 2.0f; // +2 spacing
    float startY = (mainHeight - totalContentHeight) / 2.0f;

    // A. Controls Row
    ImGui::SetCursorPosY(startY);
    
    // Calculate total width of all buttons to center them
    float buttonsWidth = 35 + 10 + 38 + 10 + 50 + 10 + 38 + 10 + 35; // Play button wider space
    float startX = (centerWidth - buttonsWidth) / 2.0f;
    if (startX < 0) startX = 0;

    ImGui::SetCursorPosX(startX);
    
    float playBtnSize = 55.0f; // [User Request] Proportional Large Play Button
    float otherBtnSize = 35.0f;
    float offset = (playBtnSize - otherBtnSize) / 2.0f;
    float baseY = startY;


    ImGui::SetCursorPosY(baseY + offset);
    renderShuffleButton();
    
    ImGui::SameLine(0, 10);
    ImGui::SetCursorPosY(baseY + offset);
    renderPreviousButton();
    
    ImGui::SameLine(0, 10);
    ImGui::SetCursorPosY(baseY); 
    
    // Render Play button manually here to support new size variable easily or update helper
    // Actually renderPlayPauseButton uses hardcoded 60, let's just adjust the helper or do it here.
    // For safety, let's keep using helper but we need to update it to use local size or global constants?
    // Helper `renderPlayPauseButton` sets WindowFontScale 1.5 and size 60,60.
    // We should modify the helper to take size or update it. 
    // For now, let's modify the helper method in a separate edit or override it here? 
    // Easiest is to modify the helper method in the same file later, or assume it adapts.
    // But since we are replacing `render()` I can't easily change `renderPlayPauseButton` inside this block perfectly if it's separate.
    // Wait, `renderPlayPauseButton` is a private method. I will assume I'll update it separately OR I can copy logic here?
    // Let's call the helper, but I will need to update the helper to be smaller.
    renderPlayPauseButton(); 
    
    ImGui::SameLine(0, 10);
    ImGui::SetCursorPosY(baseY + offset);
    renderNextButton();
    
    ImGui::SameLine(0, 10);
    ImGui::SetCursorPosY(baseY + offset);
    renderRepeatButton();

    // B. Seek Bar Row
    ImGui::SetCursorPosY(startY + controlsHeight); // Tighter
    
    // Compact seek bar logic
    float totalWidth = ImGui::GetContentRegionAvail().x;
    float timeWidth = 35.0f; // Slightly smaller allocation
    float spacing = 5.0f;
    float sliderWidth = totalWidth - (timeWidth * 2) - (spacing * 2);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing, 0)); // Tight spacing
    ImGui::Dummy(ImVec2(0, 2)); // Tiny spacer
    
    // Time
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", cachedState_.getCurrentTimeFormatted().c_str());
    ImGui::SameLine();
    
    // Slider
    ImGui::SetNextItemWidth(sliderWidth);
    static bool isDragging = false;
    static float dragValue = 0.0f;
    if (!isDragging) dragValue = cachedState_.getProgressPercent();
    if (ImGui::SliderFloat("##seek", &dragValue, 0.0f, 1.0f, "")) {
        if (controller_ && !isDragging) controller_->getPlaybackController()->seekPercent(dragValue);
    }
    if (ImGui::IsItemActive()) isDragging = true;
    if (ImGui::IsItemDeactivated()) { isDragging = false; if (controller_) controller_->getPlaybackController()->seekPercent(dragValue); }
    
    ImGui::SameLine();
    // Duration
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", cachedState_.getTotalTimeFormatted().c_str());
    
    ImGui::PopStyleVar();

    ImGui::EndChild();

    // 3. RIGHT: Volume + Extra -- COMPACTED
    ImGui::SetCursorPos(ImVec2(leftWidth + centerWidth, 0));
    ImGui::BeginChild("RightVolume", ImVec2(rightWidth, mainHeight), false, ImGuiWindowFlags_NoScrollbar);
    
    float volWidth = 140.0f;
    // [User Request] Shift Left for Balance (Increased offset from 20 to 60)
    float volX = rightWidth - volWidth - 60;   
    ImGui::SetCursorPos(ImVec2(volX, (mainHeight - 30) / 2));
    renderVolumeControl();
    
    ImGui::EndChild();

    ImGui::End();
}

void PlayerControlBar::renderCompact() {
    updateState();

    // Compact layout cho bottom bar
    ImGui::BeginChild("PlayerCompact", ImVec2(0, 80), true);

    // Row 1: Now playing + Buttons
    renderNowPlaying();
    ImGui::SameLine(300);
    renderPlaybackButtons();

    // Row 2: Seek bar
    renderSeekBar();

    // Row 3: Volume (compact)
    ImGui::SetNextItemWidth(150);
    int vol = cachedState_.getVolumePercent();
    if (ImGui::SliderInt("##vol", &vol, 0, 100, "%d%%")) {
        if (controller_) {
            controller_->setVolume(vol);
        }
    }

    ImGui::EndChild();
}

void PlayerControlBar::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void PlayerControlBar::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

// ============================================================================
// PRIVATE - RENDERING
// ============================================================================

void PlayerControlBar::renderNowPlaying() {
    if (cachedState_.hasSong()) {
        // Title
        ImGui::Text("%s", cachedState_.getCurrentSong().getDisplayName().c_str());
        
        // Artist
        ImGui::Text("%s", cachedState_.getCurrentSong().metadata.artist.c_str());
        
        // Time display [Moved inline to save vertical space]
        ImGui::SameLine(); 
        ImGui::TextDisabled(" • %s / %s", 
                cachedState_.getCurrentTimeFormatted().c_str(),
                cachedState_.getTotalTimeFormatted().c_str());
    } else {
        ImGui::Text("No song loaded");
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "---");
    }
}

// Helper methods for individual buttons to support flexible layout
void PlayerControlBar::renderShuffleButton() {
    bool shuffleOn = cachedState_.getShuffleMode() == Core::ShuffleMode::ON;
    ImVec4 textColor = shuffleOn ? ImVec4(0.18f, 0.72f, 0.47f, 1.0f) : ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    
    // Transparent background
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
    
    if (ImGui::Button(ICON_FA_SHUFFLE, ImVec2(35, 35))) {
        if (controller_ && controller_->getQueueController()) {
            controller_->getQueueController()->toggleShuffle();
        }
    }
    
    ImGui::PopStyleColor(4);
}

void PlayerControlBar::renderPreviousButton() {
     // Transparent background
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
    
    // Use Backward Step (|<<) for Previous Song
    if (ImGui::Button(ICON_FA_BACKWARD_STEP, ImVec2(35, 35))) {
        if (controller_) controller_->previousSong();
    }
    ImGui::PopStyleColor(3);
}

void PlayerControlBar::renderPlayPauseButton() {
    // Transparent background - Icon itself is the circle
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0)); 
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f)); // Subtle hover
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
    
    // Use Circle Play/Pause icons
    const char* icon = cachedState_.isPlaying() ? ICON_FA_CIRCLE_PAUSE : ICON_FA_CIRCLE_PLAY;
    
    // Increase font scale slightly
    ImGui::SetWindowFontScale(1.4f); // Larger Icon
    if (ImGui::Button(icon, ImVec2(55, 55))) { // Size matched to playBtnSize
        if (controller_) controller_->togglePlayPause();
    }
    ImGui::SetWindowFontScale(1.0f); // Reset scale
    
    ImGui::PopStyleColor(3);
}

void PlayerControlBar::renderNextButton() {
    // Transparent background
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));

    // Use Forward Step (>>|) for Next Song
    if (ImGui::Button(ICON_FA_FORWARD_STEP, ImVec2(35, 35))) {
        if (controller_) controller_->nextSong();
    }
    ImGui::PopStyleColor(3);
}

void PlayerControlBar::renderRepeatButton() {
    bool isActive = cachedState_.getRepeatMode() != Core::RepeatMode::OFF;
    ImVec4 textColor = isActive ? ImVec4(0.18f, 0.72f, 0.47f, 1.0f) : ImVec4(0.6f, 0.6f, 0.6f, 1.0f);

    // Transparent background
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
    ImGui::PushStyleColor(ImGuiCol_Text, textColor);

    // Determine Icon and Overlay Badge
    // User wants "1" for ONE and "All" for ALL.
    // We can use the button text for the badge if we font scale it, but ImGui Button text is uniform.
    // Instead, we'll draw the icon, and if needed, draw the small text overlay manually or just append text.
    // Simpler approach: Use just text string combination "Icon" or "Icon 1"
    
    std::string label;
    if (cachedState_.getRepeatMode() == Core::RepeatMode::REPEAT_ONE) {
        label = std::string(ICON_FA_REPEAT) + " 1";
    } else if (cachedState_.getRepeatMode() == Core::RepeatMode::REPEAT_ALL) {
        label = std::string(ICON_FA_REPEAT); // User asked for "All" like "1". Maybe " All"?
        // Let's try adding " All" small? ImGui font scaling applies to whole text.
        // Let's just use " All" if requested, or just Icon.
        // "Repeat All: add a small 'All' label like the number 1"
        // I will attempt " All".
        label = std::string(ICON_FA_REPEAT) + " All";
    } else {
        label = ICON_FA_REPEAT;
    }
    
    // Note: To make "1" or "All" small, we'd need complex rendering. 
    // For now, normal size text next to icon is the clean standard way in ImGui buttons.
    
    if (ImGui::Button(label.c_str(), ImVec2(50, 35))) { // Slightly wider for text
        if (controller_ && controller_->getQueueController()) {
            controller_->getQueueController()->cycleRepeatMode();
        }
    }
    ImGui::PopStyleColor(4);
}

void PlayerControlBar::renderPlaybackButtons() {
    // Kept for compatibility but now we use individual methods
    renderPreviousButton();
    ImGui::SameLine();
    renderPlayPauseButton();
    ImGui::SameLine();
    renderNextButton();
}

void PlayerControlBar::renderSeekBar() {
    float totalWidth = ImGui::GetContentRegionAvail().x;
    float timeWidth = 40.0f;
    float spacing = 8.0f;
    float sliderWidth = totalWidth - (timeWidth * 2) - (spacing * 2);

    // Current Time
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", cachedState_.getCurrentTimeFormatted().c_str());
    
    ImGui::SameLine(0, spacing);

    // Seek Slider
    ImGui::SetNextItemWidth(sliderWidth);
    
    static bool isDragging = false;
    static float dragValue = 0.0f;

    if (!isDragging) {
        dragValue = cachedState_.getProgressPercent();
    }
    
    if (ImGui::SliderFloat("##seek", &dragValue, 0.0f, 1.0f, "")) {
        if (controller_ && !isDragging) {
             controller_->getPlaybackController()->seekPercent(dragValue);
        }
    }
    
    if (ImGui::IsItemActive()) isDragging = true;
    if (ImGui::IsItemDeactivated()) {
        isDragging = false;
        if (controller_) controller_->getPlaybackController()->seekPercent(dragValue);
    }
    
    ImGui::SameLine(0, spacing);

    // Total Time
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s", cachedState_.getTotalTimeFormatted().c_str());
}


void PlayerControlBar::renderVolumeControl() {
    // Mute button - balanced size
    float touchButtonSize = 35.0f;
    const char* muteLabel = cachedState_.isMuted() ? ICON_FA_VOLUME_XMARK : ICON_FA_VOLUME_HIGH;
    if (ImGui::Button(muteLabel, ImVec2(touchButtonSize, touchButtonSize))) {
        if (controller_) {
            auto playback = controller_->getPlaybackController();
            if (playback) {
                playback->toggleMute();
            }
        }
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(cachedState_.isMuted() ? "Unmute" : "Mute");
    }

    ImGui::SameLine();

    // Volume slider - wider for easier touch
    ImGui::SetNextItemWidth(150);
    int vol = cachedState_.getVolumePercent();
    if (ImGui::SliderInt("##volume", &vol, Config::MIN_VOLUME, Config::MAX_VOLUME, "%d%%")) {
        if (controller_) {
            controller_->setVolume(vol);
        }
    }
}

void PlayerControlBar::renderModeToggles() {
    float touchButtonSize = 35.0f;
    
    // Shuffle toggle [QM-03]
    bool shuffleOn = cachedState_.getShuffleMode() == Core::ShuffleMode::ON;
    ImVec4 shuffleColor = shuffleOn ? ImVec4(0.18f, 0.72f, 0.47f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, shuffleColor);
    if (ImGui::Button(ICON_FA_SHUFFLE, ImVec2(touchButtonSize, touchButtonSize))) {
        if (controller_) {
            auto queue = controller_->getQueueController();
            if (queue) {
                queue->toggleShuffle();
            }
        }
    }
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(shuffleOn ? "Shuffle: ON" : "Shuffle: OFF");

    ImGui::SameLine();

    // Repeat button [QM-03]
    const char* repeatIcon = ICON_FA_REPEAT;
    ImVec4 repeatColor = (cachedState_.getRepeatMode() != Core::RepeatMode::OFF) 
        ? ImVec4(0.18f, 0.72f, 0.47f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, repeatColor);
    if (ImGui::Button(repeatIcon, ImVec2(touchButtonSize, touchButtonSize))) {
        if (controller_) {
            auto queue = controller_->getQueueController();
            if (queue) {
                queue->cycleRepeatMode();
            }
        }
    }
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Repeat: %s", cachedState_.getRepeatModeText().c_str());
    }

    ImGui::SameLine();

    // Queue info - inline with buttons
    ImGui::AlignTextToFramePadding();
    if (cachedState_.getCurrentQueueIndex() >= 0) {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.7f, 1.0f), 
            ICON_FA_LIST " %d/%d", 
            cachedState_.getCurrentQueueIndex() + 1, 
            cachedState_.getTotalQueueSize());
    }
}

// ============================================================================
// PRIVATE - STATE
// ============================================================================

void PlayerControlBar::updateState() {
    if (controller_) {
        cachedState_ = controller_->getPlaybackState();

        // Update queue info
        auto queue = controller_->getQueueController();
        if (queue) {
            cachedState_.setCurrentQueueIndex(queue->getCurrentIndex());
            cachedState_.setTotalQueueSize(queue->getQueueSize());
            cachedState_.setShuffleMode(queue->getShuffleMode());
            cachedState_.setRepeatMode(queue->getRepeatMode());
        }
    }
}

} // namespace App
