#ifndef MOCK_TEXTURE_SERVICE_H
#define MOCK_TEXTURE_SERVICE_H

#include "gmock/gmock.h"
#include "core/ITextureService.h"

namespace Core {

class MockTextureService : public ITextureService {
public:
    MOCK_METHOD(unsigned int, createTextureFromData, (const uint8_t*, size_t), (override));
};

} // namespace Core

#endif // MOCK_TEXTURE_SERVICE_H
