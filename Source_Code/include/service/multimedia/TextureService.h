#ifndef TEXTURE_SERVICE_H
#define TEXTURE_SERVICE_H

#include <string>
#include <memory>
#include "../../core/Types.h"

#include "../../core/ITextureService.h"

namespace Service {

/**
 * @file TextureService.h
 * @brief Service for OpenGL texture management.
 *
 * Creates GPU textures from raw image data (e.g., cover art).
 * Implements Core::ITextureService for testability.
 */
class TextureService : public Core::ITextureService {
public:
    TextureService();
    virtual ~TextureService();

    // Non-copyable
    TextureService(const TextureService&) = delete;
    TextureService& operator=(const TextureService&) = delete;

    bool initialize();
    void shutdown();

    // ITextureService implementation
    unsigned int createTextureFromData(const uint8_t* data, size_t size) override;
};

} // namespace Service

#endif // TEXTURE_SERVICE_H
