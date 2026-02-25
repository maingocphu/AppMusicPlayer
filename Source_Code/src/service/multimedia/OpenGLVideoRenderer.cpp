#include "include/service/multimedia/OpenGLVideoRenderer.h"
#include "include/utils/Logger.h"
#include <iostream>

namespace Service {

OpenGLVideoRenderer::OpenGLVideoRenderer() {
}

OpenGLVideoRenderer::~OpenGLVideoRenderer() {
    clear();
}

/**
 * @brief Update the video texture with new frame data.
 * 
 * If the dimensions change, the existing texture is destroyed and recreated.
 * 
 * @param width Width of the video frame.
 * @param height Height of the video frame.
 * @param data Raw pixel data (RGB).
 */
void OpenGLVideoRenderer::updateTexture(int width, int height, const std::vector<uint8_t>& data) {
    if (data.empty()) return;

    if (textureId_ == 0 || textureWidth_ != width || textureHeight_ != height) {
        createTexture(width, height);
    }

    if (textureId_ != 0) {
        glBindTexture(GL_TEXTURE_2D, textureId_);
        // Assuming RGB data from VideoDecoder. If RGBA, change format.
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height,
                        GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }
}

uint32_t OpenGLVideoRenderer::getTextureId() const {
    return static_cast<uint32_t>(textureId_);
}

void OpenGLVideoRenderer::clear() {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
        textureWidth_ = 0;
        textureHeight_ = 0;
        Logger::getInstance().log(Logger::Level::DEBUG, "OpenGLVideoRenderer: Texture destroyed");
    }
}

void OpenGLVideoRenderer::createTexture(int width, int height) {
    clear();

    glGenTextures(1, &textureId_);
    glBindTexture(GL_TEXTURE_2D, textureId_);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Allocate storage
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    textureWidth_ = width;
    textureHeight_ = height;

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "OpenGLVideoRenderer: Created texture: " + std::to_string(width) + "x" + std::to_string(height));
}

} // namespace Service
