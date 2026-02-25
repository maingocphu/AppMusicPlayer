#ifndef MOCK_MEDIA_PLAYER_SERVICE_H
#define MOCK_MEDIA_PLAYER_SERVICE_H

#include "gmock/gmock.h"
#include "core/IMediaPlayerService.h"

namespace Core {

class MockMediaPlayerService : public IMediaPlayerService {
public:
    MOCK_METHOD(bool, initialize, (), (override));
    MOCK_METHOD(void, shutdown, (), (override));
    MOCK_METHOD(bool, load, (const std::string&), (override));
    MOCK_METHOD(bool, play, (), (override));
    MOCK_METHOD(void, pause, (), (override));
    MOCK_METHOD(void, resume, (), (override));
    MOCK_METHOD(void, stop, (), (override));
    MOCK_METHOD(void, togglePlayPause, (), (override));
    MOCK_METHOD(bool, seek, (int), (override));
    MOCK_METHOD(bool, seekRelative, (int), (override));
    MOCK_METHOD(void, setVolume, (int), (override));
    MOCK_METHOD(int, getVolume, (), (const, override));
    MOCK_METHOD(void, volumeUp, (int), (override));
    MOCK_METHOD(void, volumeDown, (int), (override));
    MOCK_METHOD(void, toggleMute, (), (override));
    MOCK_METHOD(bool, isMuted, (), (const, override));
    MOCK_METHOD(PlayerState, getState, (), (const, override));
    MOCK_METHOD(int, getCurrentPosition, (), (const, override));
    MOCK_METHOD(int, getDuration, (), (const, override));
    MOCK_METHOD(bool, isLoaded, (), (const, override));
    MOCK_METHOD(void, setStateCallback, (PlaybackStateCallback), (override));
    MOCK_METHOD(void, setSongEndedCallback, (SongEndedCallback), (override));
    MOCK_METHOD(void, setPositionCallback, (PositionUpdateCallback, int), (override));
    MOCK_METHOD(std::string, getLastError, (), (const, override));
};

} // namespace Core

#endif // MOCK_MEDIA_PLAYER_SERVICE_H
