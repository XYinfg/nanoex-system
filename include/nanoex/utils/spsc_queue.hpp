#pragma once

#include <atomic>
#include <array>
#include <cstddef>
#include <optional>

namespace nanoex {

/**
 * Lock-free Single Producer Single Consumer (SPSC) queue
 *
 * Features:
 * - Wait-free for both producer and consumer
 * - Cache-line padding to prevent false sharing
 * - Power-of-2 capacity for fast modulo via bitwise AND
 * - Fixed capacity determined at compile time
 *
 * Template parameters:
 * - T: Element type (should be trivially copyable for best performance)
 * - Capacity: Must be power of 2
 */
template<typename T, size_t Capacity>
class SPSCQueue {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");
    static_assert(Capacity > 1, "Capacity must be greater than 1");

private:
    // Cache line size (typical for x86-64)
    static constexpr size_t CACHE_LINE_SIZE = 64;

    // Storage for elements
    std::array<T, Capacity> buffer_;

    // Mask for fast modulo operation
    static constexpr size_t INDEX_MASK = Capacity - 1;

    // Head and tail with cache line padding to prevent false sharing
    struct alignas(CACHE_LINE_SIZE) AlignedAtomic {
        std::atomic<size_t> value{0};
    };

    AlignedAtomic head_;  // Read by consumer, written by consumer
    AlignedAtomic tail_;  // Read by producer, written by producer

    // Cache last read values to minimize atomic loads
    size_t cached_head_{0};
    size_t cached_tail_{0};

public:
    SPSCQueue() = default;

    // Non-copyable, non-movable
    SPSCQueue(const SPSCQueue&) = delete;
    SPSCQueue& operator=(const SPSCQueue&) = delete;
    SPSCQueue(SPSCQueue&&) = delete;
    SPSCQueue& operator=(SPSCQueue&&) = delete;

    /**
     * Try to push an element (producer side)
     * Returns true if successful, false if queue is full
     */
    bool try_push(const T& item) {
        const size_t tail = cached_tail_;
        const size_t next_tail = (tail + 1) & INDEX_MASK;

        // Check if queue is full
        // We need to read head with acquire semantics
        const size_t head = head_.value.load(std::memory_order_acquire);
        if (next_tail == head) {
            return false;  // Queue is full
        }

        // Write the element
        buffer_[tail] = item;

        // Update tail with release semantics to ensure element is visible
        tail_.value.store(next_tail, std::memory_order_release);
        cached_tail_ = next_tail;

        return true;
    }

    /**
     * Try to push an element (move version)
     */
    bool try_push(T&& item) {
        const size_t tail = cached_tail_;
        const size_t next_tail = (tail + 1) & INDEX_MASK;

        const size_t head = head_.value.load(std::memory_order_acquire);
        if (next_tail == head) {
            return false;
        }

        buffer_[tail] = std::move(item);
        tail_.value.store(next_tail, std::memory_order_release);
        cached_tail_ = next_tail;

        return true;
    }

    /**
     * Try to pop an element (consumer side)
     * Returns std::optional with the element if successful, std::nullopt if queue is empty
     */
    std::optional<T> try_pop() {
        const size_t head = cached_head_;

        // Check if queue is empty
        // We need to read tail with acquire semantics
        const size_t tail = tail_.value.load(std::memory_order_acquire);
        if (head == tail) {
            return std::nullopt;  // Queue is empty
        }

        // Read the element
        T item = std::move(buffer_[head]);

        // Update head with release semantics
        const size_t next_head = (head + 1) & INDEX_MASK;
        head_.value.store(next_head, std::memory_order_release);
        cached_head_ = next_head;

        return item;
    }

    /**
     * Check if queue is empty (consumer side)
     */
    bool empty() const {
        const size_t head = head_.value.load(std::memory_order_acquire);
        const size_t tail = tail_.value.load(std::memory_order_acquire);
        return head == tail;
    }

    /**
     * Get approximate size (can be stale due to concurrent access)
     */
    size_t size() const {
        const size_t head = head_.value.load(std::memory_order_acquire);
        const size_t tail = tail_.value.load(std::memory_order_acquire);

        if (tail >= head) {
            return tail - head;
        } else {
            return Capacity - (head - tail);
        }
    }

    /**
     * Get capacity
     */
    static constexpr size_t capacity() {
        return Capacity - 1;  // Actual usable capacity is N-1
    }
};

// Common queue sizes (powers of 2)
template<typename T>
using SPSCQueue1K = SPSCQueue<T, 1024>;

template<typename T>
using SPSCQueue4K = SPSCQueue<T, 4096>;

template<typename T>
using SPSCQueue16K = SPSCQueue<T, 16384>;

template<typename T>
using SPSCQueue64K = SPSCQueue<T, 65536>;

} // namespace nanoex
