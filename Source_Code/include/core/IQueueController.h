#ifndef I_QUEUE_CONTROLLER_H
#define I_QUEUE_CONTROLLER_H

#include "Types.h"

/**
 * @file IQueueController.h
 * @brief Interface for QueueController to support testing and mocking.
 *
 * Defines the methods required to navigate the playback queue.
 * Used by HardwareController to reduce coupling and enable unit testing.
 */

namespace Core {

/**
 * @brief Interface for queue navigation operations.
 */
class IQueueController {
public:
    virtual ~IQueueController() = default;

    // Navigation
    // Navigation
    /**
     * @brief Move to the next song in the queue.
     * @return The next file DTO.
     */
    virtual FileDTO next() = 0;

    /**
     * @brief Move to the previous song in the queue.
     * @return The previous file DTO.
     */
    virtual FileDTO previous() = 0;
};

} // namespace Core

#endif // I_QUEUE_CONTROLLER_H
