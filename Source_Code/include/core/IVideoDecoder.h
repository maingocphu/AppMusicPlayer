#ifndef I_VIDEO_DECODER_H
#define I_VIDEO_DECODER_H

#include <string>
#include <vector>
#include <cstdint>

/**
 * @file IVideoDecoder.h
 * @brief Interface for video decoding services
 * 
 * Follows Dependency Inversion Principle:
 * - High-level modules depend on this interface
 * - Low-level VideoDecoder implements this interface
 */

namespace Core {

/**
 * @brief Video frame data in RGB format for rendering
 */
struct VideoFrameData {
    std::vector<uint8_t> data;
    int width = 0;
    int height = 0;
    double pts = 0.0; // Presentation timestamp in seconds
};

/**
 * @brief Audio frame data for playback
 */
struct AudioFrameData {
    std::vector<uint8_t> data;
    int sampleRate = 44100;
    int channels = 2;
    int samples = 0;
    double pts = 0.0;
};

/**
 * @brief Interface for video decoder
 */
class IVideoDecoder {
public:
    virtual ~IVideoDecoder() = default;

    // ========================================================================
    // LIFECYCLE
    // ========================================================================

    virtual bool open(const std::string& filePath) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;

    // ========================================================================
    // FRAME ACCESS
    // ========================================================================

    virtual bool getNextFrame(VideoFrameData& frame) = 0;
    virtual bool getNextAudioFrame(AudioFrameData& audioFrame) = 0;
    virtual bool hasAudio() const = 0;

    // ========================================================================
    // VIDEO INFO
    // ========================================================================

    virtual int getWidth() const = 0;
    virtual int getHeight() const = 0;
    virtual double getDuration() const = 0;
    virtual double getFrameRate() const = 0;
    virtual bool seek(double seconds) = 0;

    // ========================================================================
    // AUDIO INFO
    // ========================================================================

    virtual int getAudioSampleRate() const = 0;
    virtual int getAudioChannels() const = 0;
};

} // namespace Core

#endif // I_VIDEO_DECODER_H
