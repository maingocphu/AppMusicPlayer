#ifndef CORE_IVIDEO_RENDER_SERVICE_H
#define CORE_IVIDEO_RENDER_SERVICE_H

#include <cstdint>
#include <vector>

namespace Core {

/**
 * @brief Interface for Video Rendering Service
 * Abstracts the low-level rendering API (e.g., OpenGL) from the View.
 */
class IVideoRenderService {
public:
    virtual ~IVideoRenderService() = default;

    /**
     * @brief Updates the video texture with new frame data.
     * @param width Width of the video frame.
     * @param height Height of the video frame.
     * @param data Raw RGB/RGBA pixel data.
     */
    virtual void updateTexture(int width, int height, const std::vector<uint8_t>& data) = 0;

    /**
     * @brief Gets the generic Texture ID (cast to ImTextureID for ImGui).
     * @return Texture ID handle. Returns 0 if no texture exists.
     */
    virtual uint32_t getTextureId() const = 0;

    /**
     * @brief Clears/Destroys the current texture resources.
     */
    virtual void clear() = 0;
};

} // namespace Core

#endif // CORE_IVIDEO_RENDER_SERVICE_H
