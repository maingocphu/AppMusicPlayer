#pragma once
#include <gmock/gmock.h>
#include "service/multimedia/VideoDecoder.h"
#include "app/controller/playback/PlaybackController.h"

// Forward declarations
namespace Service {
    class MockVideoDecoderImpl {
    public:
        virtual ~MockVideoDecoderImpl() = default;
        MOCK_METHOD(bool, open, (const std::string&), ());
        MOCK_METHOD(void, close, (), ());
        MOCK_METHOD(bool, isOpen, (), (const));
        MOCK_METHOD(bool, getNextFrame, (VideoFrame&), ());
        MOCK_METHOD(bool, getNextAudioFrame, (AudioFrame&), ());
        MOCK_METHOD(bool, hasAudio, (), (const));
        MOCK_METHOD(int, getWidth, (), (const));
        MOCK_METHOD(int, getHeight, (), (const));
        MOCK_METHOD(double, getDuration, (), (const));
        MOCK_METHOD(double, getFrameRate, (), (const));
        MOCK_METHOD(bool, seek, (double), ());
        MOCK_METHOD(int, getAudioSampleRate, (), (const));
        MOCK_METHOD(int, getAudioChannels, (), (const));
    };
}

namespace App {
    class MockPlaybackControllerImpl {
    public:
        virtual ~MockPlaybackControllerImpl() = default;
        MOCK_METHOD(void, setVolume, (int), ());
        MOCK_METHOD(PlaybackState, getState, (), (const));
        
        // Add other methods if needed, currently VideoRenderController only uses setVolume and getState (for volume)
    };
}

// Global pointers to mock implementations
extern Service::MockVideoDecoderImpl* g_dummyVideoDecoderMock;
extern App::MockPlaybackControllerImpl* g_dummyPlaybackControllerMock;
