#ifndef VIDEO_FRAME_DTO_H
#define VIDEO_FRAME_DTO_H

#include <vector>
#include <cstdint>

namespace App {

/**
 * @brief Data Transfer Object for video frame pixel data.
 *
 * Used to transfer decoded video frame data from the Service Layer
 * to the View Layer through the Controller.
 */
class VideoFrameDTO {
public:
    VideoFrameDTO() : width_(0), height_(0) {}
    VideoFrameDTO(int w, int h) : width_(w), height_(h) {}

    // Getters
    /**
     * @brief Get the pixel data buffer.
     * @return Const reference to the vector of bytes.
     */
    const std::vector<uint8_t>& getPixelBuffer() const { return pixelBuffer_; }

    /**
     * @brief Get the frame width.
     * @return Width in pixels.
     */
    int getWidth() const { return width_; }

    /**
     * @brief Get the frame height.
     * @return Height in pixels.
     */
    int getHeight() const { return height_; }

    // Setters
    /**
     * @brief Set the pixel data buffer.
     * @param buffer Vector of bytes containing pixel data.
     */
    void setPixelBuffer(const std::vector<uint8_t>& buffer) { pixelBuffer_ = buffer; }

    /**
     * @brief Set the pixel data buffer (move semantics).
     * @param buffer R-value vector of bytes.
     */
    void setPixelBuffer(std::vector<uint8_t>&& buffer) { pixelBuffer_ = std::move(buffer); }

    /**
     * @brief Set the frame width.
     * @param w Width in pixels.
     */
    void setWidth(int w) { width_ = w; }

    /**
     * @brief Set the frame height.
     * @param h Height in pixels.
     */
    void setHeight(int h) { height_ = h; }

    // Mutable access for direct buffer manipulation (performance)
    /**
     * @brief Get mutable access to the pixel buffer.
     * @return Reference to the vector of bytes.
     */
    std::vector<uint8_t>& pixelBuffer() { return pixelBuffer_; }

private:
    std::vector<uint8_t> pixelBuffer_; ///< Raw pixel data (typically RGB or RGBA).
    int width_;                         ///< Frame width in pixels.
    int height_;                        ///< Frame height in pixels.
};

} // namespace App

#endif // VIDEO_FRAME_DTO_H
