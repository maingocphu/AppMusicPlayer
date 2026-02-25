#ifndef MOCK_LIBRARY_CONTROLLER_INTERFACE_H
#define MOCK_LIBRARY_CONTROLLER_INTERFACE_H

#include <gmock/gmock.h>
#include <string>
#include <vector>
#include "core/Types.h"
#include "app/model/MediaFileMetadata.h"

// Interface defining the methods of LibraryController that we want to mock.
// Since LibraryController is a concrete class, we use this interface in our Link Seam stub.
class ILibraryControllerMock {
public:
    virtual ~ILibraryControllerMock() = default;

    virtual std::vector<std::string> getSubDirectories(const std::string& path) = 0;
    virtual void scanDirectoryAsync(const std::string& path, bool recursive) = 0;
    virtual std::vector<App::MediaFileMetadata> getAllSongs() const = 0; // Added for PlaylistController
    
    // Add other methods if SystemController uses them
};

extern ILibraryControllerMock* g_libraryControllerMock;

class MockLibraryController : public ILibraryControllerMock {
public:
    MOCK_METHOD(std::vector<std::string>, getSubDirectories, (const std::string&), (override));
    MOCK_METHOD(void, scanDirectoryAsync, (const std::string&, bool), (override));
    MOCK_METHOD(std::vector<App::MediaFileMetadata>, getAllSongs, (), (const, override));
};

#endif // MOCK_LIBRARY_CONTROLLER_INTERFACE_H
