#ifndef MOCK_FILE_SYSTEM_SERVICE_H
#define MOCK_FILE_SYSTEM_SERVICE_H

#include "core/IFileSystemService.h"
#include <gmock/gmock.h>

class MockFileSystemService : public Core::IFileSystemService {
public:
    MOCK_METHOD(Core::ScanResult, scanDirectory, (const std::string&, bool), (override));
    MOCK_METHOD(Core::ScanResult, scanDirectoryWithProgress, (const std::string&, bool, Core::ScanProgressCallback), (override));
    
    MOCK_METHOD(bool, isSupportedFormat, (const std::string&) , (const, override));
    MOCK_METHOD(Core::MediaType, getMediaType, (const std::string&) , (const, override));
    MOCK_METHOD(bool, fileExists, (const std::string&) , (const, override));
    MOCK_METHOD(bool, directoryExists, (const std::string&) , (const, override));
    MOCK_METHOD(bool, createDirectory, (const std::string&) , (override));
    MOCK_METHOD(std::string, getFileName, (const std::string&) , (const, override));
    MOCK_METHOD(std::string, getFileExtension, (const std::string&) , (const, override));
    MOCK_METHOD(long long, getFileSize, (const std::string&) , (const, override));
    MOCK_METHOD(std::vector<std::string>, listFiles, (const std::string&) , (const, override));
    MOCK_METHOD(std::vector<std::string>, listDirectories, (const std::string&) , (const, override));

    MOCK_METHOD(bool, startUSBMonitoring, (const std::string&, int), (override));
    MOCK_METHOD(void, stopUSBMonitoring, (), (override));
    MOCK_METHOD(bool, isUSBMonitoring, (), (const, override));
    MOCK_METHOD(std::vector<Core::USBStorageSource>, getConnectedUSBDevices, (), (const, override));
    MOCK_METHOD(Core::USBStorageSource, getUSBDeviceById, (const std::string&), (const, override));
    MOCK_METHOD(bool, hasConnectedUSBDevices, (), (const, override));
    MOCK_METHOD(void, updateUSBPlaybackState, (const std::string&, const std::string&, int), (override));
    MOCK_METHOD(void, setOnUSBConnected, (Core::USBConnectedCallback), (override));
    MOCK_METHOD(void, setOnUSBDisconnected, (Core::USBDisconnectedCallback), (override));
    MOCK_METHOD(void, scanUSBNow, (), (override));
    MOCK_METHOD(void, markUSBAsKnown, (const std::string&), (override));
};

#endif // MOCK_FILE_SYSTEM_SERVICE_H
