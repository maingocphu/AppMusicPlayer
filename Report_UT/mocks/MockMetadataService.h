#ifndef MOCK_METADATA_SERVICE_H
#define MOCK_METADATA_SERVICE_H

#include "include/core/IMetadataService.h"
#include <gmock/gmock.h>

class MockMetadataService : public Core::IMetadataService {
public:
    MOCK_METHOD(Core::MediaMetadata, extractMetadata, (const std::string& filePath), (override));
    MOCK_METHOD(std::vector<uint8_t>, extractCoverArt, (const std::string& filePath), (override));
    MOCK_METHOD(int, getDuration, (const std::string& filePath), (override));
    MOCK_METHOD(int, getBitrate, (const std::string& filePath), (override));
    MOCK_METHOD(int, getSampleRate, (const std::string& filePath), (override));
    MOCK_METHOD(int, getChannels, (const std::string& filePath), (override));
    MOCK_METHOD(bool, updateMetadata, (const std::string& filePath, const Core::MediaMetadata& metadata), (override));
    MOCK_METHOD(bool, updateField, (const std::string& filePath, const std::string& field, const std::string& value), (override));
    MOCK_METHOD(bool, hasMetadata, (const std::string& filePath), (override));
    MOCK_METHOD(std::string, formatDuration, (int durationSeconds), (override));
    MOCK_METHOD(std::string, getLastError, (), (const, override));
};

#endif // MOCK_METADATA_SERVICE_H
