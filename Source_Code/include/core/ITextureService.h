#ifndef I_TEXTURE_SERVICE_H
#define I_TEXTURE_SERVICE_H

#include <cstdint>
#include <cstddef>

namespace Core {

/**
 * @brief Interface for Texture Management Service
 * Allows Views to create textures without depending on concrete Service implementation.
 */
class ITextureService {
public:
    virtual ~ITextureService() = default;

    /**
     * @brief Create OpenGL texture from image data (JPEG/PNG bytes)
     * @param data      Pointer to raw image data
     * @param size      Size of data in bytes
     * @return          OpenGL Texture ID (0 if failed)
     */
    virtual unsigned int createTextureFromData(const uint8_t* data, size_t size) = 0;
};

} // namespace Core

#endif // I_TEXTURE_SERVICE_H
