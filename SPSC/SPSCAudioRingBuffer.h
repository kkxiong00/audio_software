#ifndef SPSC_AUDIO_RING_BUFFER_H
#define SPSC_AUDIO_RING_BUFFER_H

#include <vector>
#include <atomic>
#include <cstddef>
#include <algorithm>

template <typename T>
class SPSCAudioRingBuffer {
public:
    explicit SPSCAudioRingBuffer(size_t capacity)
        : buffer_(capacity + 1) // +1 slot to differentiate between empty and full states
        , capacity_(capacity + 1)
        , head_(0)
        , tail_(0) {}

    ~SPSCAudioRingBuffer() = default;

    // Delete copy/move to prevent accidental thread safety violations
    SPSCAudioRingBuffer(const SPSCAudioRingBuffer&) = delete;
    SPSCAudioRingBuffer& operator=(const SPSCAudioRingBuffer&) = delete;

    /**
     * Pushes data into the ring buffer. Called ONLY by the Mic (Producer) thread.
     */
    size_t write(const T* data, size_t count) {
        if (count == 0) return 0;

        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);

        size_t available_space = getAvailableWriteSpace(head, tail);
        size_t to_write = std::min(count, available_space);

        if (to_write == 0) return 0;

        size_t first_chunk = std::min(to_write, capacity_ - head);
        std::copy(data, data + first_chunk, buffer_.data() + head);
        if (to_write > first_chunk) {
            std::copy(data + first_chunk, data + to_write, buffer_.data());
        }

        size_t new_head = (head + to_write) % capacity_;
        head_.store(new_head, std::memory_order_release);

        return to_write;
    }

    /**
     * Pulls data from the ring buffer. Called ONLY by the Speaker (Consumer) thread.
     */
    size_t read(T* data, size_t count) {
        if (count == 0) return 0;

        const size_t head = head_.load(std::memory_order_acquire);
        const size_t tail = tail_.load(std::memory_order_relaxed);

        size_t available_data = getAvailableReadData(head, tail);
        size_t to_read = std::min(count, available_data);

        if (to_read == 0) return 0;

        size_t first_chunk = std::min(to_read, capacity_ - tail);
        std::copy(buffer_.data() + tail, buffer_.data() + tail + first_chunk, data);
        if (to_read > first_chunk) {
            std::copy(buffer_.data(), buffer_.data() + (to_read - first_chunk), data + first_chunk);
        }

        size_t new_tail = (tail + to_read) % capacity_;
        tail_.store(new_tail, std::memory_order_release);

        return to_read;
    }

    size_t getAvailableRead() const {
        return getAvailableReadData(head_.load(std::memory_order_acquire), tail_.load(std::memory_order_relaxed));
    }

    size_t getAvailableWrite() const {
        return getAvailableWriteSpace(head_.load(std::memory_order_relaxed), tail_.load(std::memory_order_acquire));
    }

private:
    inline size_t getAvailableWriteSpace(size_t head, size_t tail) const {
        if (head >= tail) {
            return capacity_ - 1 - (head - tail);
        }
        return tail - head - 1;
    }

    inline size_t getAvailableReadData(size_t head, size_t tail) const {
        if (head >= tail) {
            return head - tail;
        }
        return capacity_ - (tail - head);
    }

    std::vector<T> buffer_;
    const size_t capacity_;

    alignas(64) std::atomic<size_t> head_;
    alignas(64) std::atomic<size_t> tail_;
};

#endif // SPSC_AUDIO_RING_BUFFER_H
