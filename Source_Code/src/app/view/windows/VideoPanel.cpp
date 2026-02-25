#include "include/app/view/windows/VideoPanel.h"
#include "include/core/IVideoRenderService.h"
#include <iostream>
#include <imgui.h>

namespace App {

VideoPanel::VideoPanel() {
}

VideoPanel::~VideoPanel() {
}

void VideoPanel::setVideoController(std::shared_ptr<VideoRenderController> controller) {
    videoController_ = controller;
}

void VideoPanel::setVideoRenderService(std::shared_ptr<Core::IVideoRenderService> service) {
    renderService_ = service;
}

void VideoPanel::setOnBack(BackCallback callback) {
    onBack_ = std::move(callback);
}

void VideoPanel::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void VideoPanel::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

/**
 * @brief Render the video panel.
 * 
 * Draws the video frame using the TextureService.
 * Controls spacing and renders the video control bar (play/pause, seek, volume).
 * Handles resizing to maintain aspect ratio while fitting within bounds.
 */
void VideoPanel::render() {
    ImGui::SetNextWindowPos(ImVec2(posX_, posY_));
    ImGui::SetNextWindowSize(ImVec2(width_, height_));
    
    ImGui::Begin("VideoPanel", nullptr, 
        ImGuiWindowFlags_NoTitleBar | 
        ImGuiWindowFlags_NoResize | 
        ImGuiWindowFlags_NoMove | 
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBackground);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 pMin = ImGui::GetCursorScreenPos();
    float contentWidth = width_ - 16;
    
    // Reserve space for control bar (60px at bottom)
    float controlBarHeight = 60.0f;
    float videoHeight = height_ - 16 - controlBarHeight;
    ImVec2 pMax = ImVec2(pMin.x + contentWidth, pMin.y + videoHeight);
    
    bool isPlaying = videoController_ && videoController_->isPlaying();
    bool isPaused = videoController_ && videoController_->isPaused();

    // Draw background for video area (Theme Dependent)
    ImU32 bgColor = ImGui::GetColorU32(ImGuiCol_ChildBg); 
    if (isPlaying || isPaused) {
        bgColor = IM_COL32(0, 0, 0, 255); // Keep black ONLY when actually playing for contrast
    }
    drawList->AddRectFilled(pMin, pMax, bgColor);

    // Render video frame
    if (videoController_ && (isPlaying || isPaused) && renderService_) {
        Core::VideoFrameData frame;
        if (videoController_->getLatestFrame(frame)) {
            // DELEGATE: Update texture via service
            renderService_->updateTexture(frame.width, frame.height, frame.data);

            float videoAspect = static_cast<float>(frame.width) / frame.height;
            float panelAspect = contentWidth / videoHeight;

            float renderWidth, renderHeight;
            float offsetX = 0, offsetY = 0;

            if (videoAspect > panelAspect) {
                renderWidth = contentWidth;
                renderHeight = contentWidth / videoAspect;
                offsetY = (videoHeight - renderHeight) / 2;
            } else {
                renderHeight = videoHeight;
                renderWidth = videoHeight * videoAspect;
                offsetX = (contentWidth - renderWidth) / 2;
            }

            ImVec2 uvMin(0.0f, 0.0f);
            ImVec2 uvMax(1.0f, 1.0f);
            ImVec2 videoMin(pMin.x + offsetX, pMin.y + offsetY);
            ImVec2 videoMax(videoMin.x + renderWidth, videoMin.y + renderHeight);

            // DELEGATE: Get texture ID from service
            uint32_t texID = renderService_->getTextureId();
            if (texID != 0) {
                 drawList->AddImage(
                    (ImTextureID)(uintptr_t)texID,
                    videoMin, videoMax, uvMin, uvMax
                );
            }
        }
    } else {
        std::string text = "Double-click a video to play";
        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
        ImVec2 textPos = ImVec2(
            pMin.x + (contentWidth - textSize.x) * 0.5f,
            pMin.y + (videoHeight - textSize.y) * 0.5f
        );
        drawList->AddText(textPos, ImGui::GetColorU32(ImGuiCol_TextDisabled), text.c_str());
    }

    // ==== Video Control Bar ====
    ImVec2 controlPos = ImVec2(pMin.x, pMin.y + videoHeight + 5);
    ImGui::SetCursorScreenPos(controlPos);
    
    // Control bar background
    ImU32 ctrlBg = ImGui::GetColorU32(ImGuiCol_FrameBg); 
    ImVec2 ctrlMax = ImVec2(controlPos.x + contentWidth, controlPos.y + controlBarHeight - 10);
    drawList->AddRectFilled(controlPos, ctrlMax, ctrlBg, 8.0f);

    if (videoController_) {
        float duration = static_cast<float>(videoController_->getDuration());
        float currentPos = static_cast<float>(videoController_->getCurrentPosition());
        
        // ==== Row 1: Seek bar (full width) ====
        ImGui::SetCursorScreenPos(ImVec2(controlPos.x + 10, controlPos.y + 5));
        ImGui::SetNextItemWidth(contentWidth - 20);
        
        float progress = (duration > 0) ? currentPos / duration : 0.0f;
        if (ImGui::SliderFloat("##seek", &progress, 0.0f, 1.0f, "")) {
            if (duration > 0 && (isPlaying || isPaused)) {
                videoController_->seek(progress * duration);
            }
        }
        
        // ==== Row 2: Controls ====
        ImGui::SetCursorScreenPos(ImVec2(controlPos.x + 10, controlPos.y + 28));
        
        // Play/Pause button
        if (isPaused) {
            if (ImGui::Button("Play", ImVec2(50, 22))) {
                videoController_->resumeVideo();
            }
        } else if (isPlaying) {
            if (ImGui::Button("Pause", ImVec2(50, 22))) {
                videoController_->pauseVideo();
            }
        } else {
            ImGui::BeginDisabled();
            ImGui::Button("Play", ImVec2(50, 22));
            ImGui::EndDisabled();
        }
        
        ImGui::SameLine();
        
        // Stop button
        if (isPlaying || isPaused) {
            if (ImGui::Button("Stop", ImVec2(50, 22))) {
                videoController_->stopVideo();
            }
        } else {
            ImGui::BeginDisabled();
            ImGui::Button("Stop", ImVec2(50, 22));
            ImGui::EndDisabled();
        }

        ImGui::SameLine();
        ImGui::Spacing();
        ImGui::SameLine();
        
        // Time display
        int currentSec = static_cast<int>(currentPos);
        int totalSec = static_cast<int>(duration);
        char timeStr[32];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d / %02d:%02d", 
                 currentSec / 60, currentSec % 60,
                 totalSec / 60, totalSec % 60);
        ImGui::Text("%s", timeStr);
        
        ImGui::SameLine();
        
        // Volume control (right side)
        float volumeX = controlPos.x + contentWidth - 160;
        ImGui::SetCursorScreenPos(ImVec2(volumeX, controlPos.y + 28));
        
        ImGui::Text("Vol:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100);
        int volumePercent = videoController_->getVolume();
        if (ImGui::SliderInt("##volume", &volumePercent, 0, 100, "%d%%")) {
            videoController_->setVolume(volumePercent);
        }
        
        // Back button (right-aligned)
        ImGui::SameLine();
        float backBtnX = controlPos.x + contentWidth - 50;
        ImGui::SetCursorScreenPos(ImVec2(backBtnX, controlPos.y + 28));
        if (ImGui::Button("Back", ImVec2(40, 22))) {
            // Stop video and go back
            if (videoController_) {
                videoController_->stopVideo();
            }
            if (onBack_) {
                onBack_();
            }
        }
    } else {
        ImGui::SetCursorScreenPos(ImVec2(controlPos.x + 10, controlPos.y + 15));
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No video loaded");
        
        // Back button even when no video
        ImGui::SameLine();
        float backBtnX = controlPos.x + contentWidth - 50;
        ImGui::SetCursorScreenPos(ImVec2(backBtnX, controlPos.y + 15));
        if (ImGui::Button("Back", ImVec2(40, 22))) {
            if (onBack_) {
                onBack_();
            }
        }
    }

    ImGui::End();
}

} // namespace App
