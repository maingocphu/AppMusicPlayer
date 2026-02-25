#ifndef MOCK_VIDEO_RENDER_SERVICE_H
#define MOCK_VIDEO_RENDER_SERVICE_H

#include "gmock/gmock.h"
#include "core/IVideoRenderService.h"

namespace Core {

class MockVideoRenderService : public IVideoRenderService {
public:
    MOCK_METHOD(void, updateTexture, (int, int, const std::vector<uint8_t>&), (override));
    MOCK_METHOD(uint32_t, getTextureId, (), (const, override));
    MOCK_METHOD(void, clear, (), (override));
};

} // namespace Core

#endif // MOCK_VIDEO_RENDER_SERVICE_H
