#ifndef SERVICE_MULTIMEDIA_OPENGL_VIDEO_RENDERER_H
#define SERVICE_MULTIMEDIA_OPENGL_VIDEO_RENDERER_H

#include "include/core/IVideoRenderService.h"
#include <GL/gl.h>
#include <vector>

namespace Service {

/**
 * @brief OpenGL implementation of Video Renderer
 * Handles texture creation and binding using GLAD/OpenGL.
 */
class OpenGLVideoRenderer : public Core::IVideoRenderService {
public:
    OpenGLVideoRenderer();
    ~OpenGLVideoRenderer() override;

    void updateTexture(int width, int height, const std::vector<uint8_t>& data) override;
    uint32_t getTextureId() const override;
    void clear() override;

private:
    GLuint textureId_ = 0;
    int textureWidth_ = 0;
    int textureHeight_ = 0;

    void createTexture(int width, int height);
};

} // namespace Service

#endif // SERVICE_MULTIMEDIA_OPENGL_VIDEO_RENDERER_H
