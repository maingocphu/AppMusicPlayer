#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include <functional>
#include <vector>
#include <mutex>
#include <memory>
#include <algorithm>

/**
 * @file EventBus.h
 * @brief Generic Publish-Subscribe (Pub/Sub) mechanism for loosely-coupled
 *        inter-component communication.
 *
 * EventBus allows modules to communicate without direct dependencies.
 * For example, PlaybackController can publish a "SongChanged" event,
 * and InfoPanel will receive the notification to update the UI without
 * PlaybackController knowing about InfoPanel's existence.
 *
 * Thread-safety: All subscribe/unsubscribe/publish operations are
 * guarded by a mutex to satisfy [NFR-05] (Concurrency).
 *
 * @tparam EventType The data type of the event payload being transmitted.
 */

namespace Core {

/**
 * @brief Template class implementing a type-safe event bus.
 * @tparam EventType The data type of the event.
 */
template<typename EventType>
class EventBus {
public:
    /**
     * @brief Callback type for subscribers.
     *
     * Subscribers receive a const reference to the event payload.
     */
    using Callback = std::function<void(const EventType&)>;

    /**
     * @brief Unique identifier for each subscription (used to unsubscribe).
     */
    using SubscriptionId = size_t;

private:
    /**
     * @brief Internal structure holding a subscriber's ID and callback.
     */
    struct Subscriber {
        SubscriptionId id;
        Callback callback;
    };

    std::vector<Subscriber> subscribers_;   ///< Registered subscriber list.
    SubscriptionId nextId_ = 0;             ///< Next ID to assign.
    mutable std::mutex mutex_;              ///< Mutex protecting the subscriber list.

public:
    /**
     * @brief Default constructor.
     */
    EventBus() = default;

    /**
     * @brief Destructor.
     */
    ~EventBus() = default;

    // Non-copyable, non-movable to prevent issues with the internal mutex
    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;
    EventBus(EventBus&&) = delete;
    EventBus& operator=(EventBus&&) = delete;

    /**
     * @brief Register a callback to be invoked when an event is published.
     * @param callback The function to call when an event is published.
     * @return A SubscriptionId that can be used to unsubscribe later.
     *
     * Thread-safe: May be called from any thread.
     *
     * @code
     * auto id = songChangedBus.subscribe([this](const Song& song) {
     *     updateNowPlayingUI(song);
     * });
     * @endcode
     */
    SubscriptionId subscribe(Callback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        SubscriptionId id = nextId_++;
        subscribers_.push_back({id, std::move(callback)});
        return id;
    }

    /**
     * @brief Remove a previously registered subscription.
     * @param id The SubscriptionId returned by subscribe().
     * @return true if the subscription was found and removed; false otherwise.
     *
     * Thread-safe: May be called from any thread.
     *
     * @note Should be called when a subscriber is destroyed to prevent
     *       dangling callback references.
     */
    bool unsubscribe(SubscriptionId id) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = std::find_if(subscribers_.begin(), subscribers_.end(),
            [id](const Subscriber& sub) { return sub.id == id; });
        
        if (it != subscribers_.end()) {
            subscribers_.erase(it);
            return true;
        }
        return false;
    }

    /**
     * @brief Publish an event to all registered subscribers.
     * @param event The event data to broadcast.
     *
     * Thread-safe: May be called from any thread.
     *
     * @note Callbacks are invoked synchronously on the calling thread.
     *       A snapshot of the subscriber list is taken before invoking
     *       callbacks to avoid deadlocks if a callback calls
     *       subscribe/unsubscribe.
     *
     * @code
     * Song newSong = loadSong(path);
     * songChangedBus.publish(newSong);
     * @endcode
     */
    void publish(const EventType& event) {
        // Take a snapshot to avoid deadlock if callbacks modify subscriptions
        std::vector<Subscriber> subscribersCopy;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            subscribersCopy = subscribers_;
        }
        
        // Invoke callbacks outside the critical section
        for (const auto& subscriber : subscribersCopy) {
            subscriber.callback(event);
        }
    }

    /**
     * @brief Remove all registered subscribers.
     *
     * Typically used during application reset or when tearing down
     * the event bus manager.
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        subscribers_.clear();
    }

    /**
     * @brief Get the current number of registered subscribers.
     * @return The subscriber count.
     */
    size_t subscriberCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return subscribers_.size();
    }
};

// ============================================================================
// CONCRETE EVENT TYPE FORWARD DECLARATIONS
// ============================================================================

struct SongChangedEvent;
struct PlaybackStateChangedEvent;
struct VolumeChangedEvent;
struct HardwareCommandEvent;
struct PlaylistChangedEvent;

} // namespace Core

#endif // EVENT_BUS_H
