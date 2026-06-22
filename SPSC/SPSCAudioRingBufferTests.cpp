#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>
#include "SPSCAudioRingBuffer.h"

static bool reportFailure(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return false;
}

static bool checkCondition(bool condition, const char* message) {
    return condition ? true : reportFailure(message);
}

bool testRealTime48kHzTwoChannelFloat() {
    const size_t channelCount = 2;
    const size_t producerFrameSamples = 480 * channelCount;
    const size_t consumerFrameSamples = 384 * channelCount;
    const size_t bufferCapacity = 8192;
    const size_t consumerIterations = 128;

    SPSCAudioRingBuffer<float> ring(bufferCapacity);
    std::vector<float> writeBuffer(producerFrameSamples);
    std::vector<float> readBuffer(consumerFrameSamples);

    std::atomic<bool> keepRunning{true};
    std::atomic<bool> failure{false};
    std::atomic<size_t> producedFrames{0};
    std::atomic<size_t> consumedFrames{0};

    std::thread producer([&] {
        uint64_t frameCounter = 0;
        while (keepRunning.load(std::memory_order_acquire)) {
            while (ring.getAvailableWrite() < producerFrameSamples) {
                if (!keepRunning.load(std::memory_order_acquire)) {
                    return;
                }
                std::this_thread::yield();
            }

            for (size_t frame = 0; frame < 480; ++frame) {
                const size_t base = frame * channelCount;
                writeBuffer[base] = float(frameCounter * 2u);
                writeBuffer[base + 1] = float(frameCounter * 2u + 1u);
                frameCounter += 1u;
            }

            const size_t written = ring.write(writeBuffer.data(), producerFrameSamples);
            if (written != producerFrameSamples) {
                failure.store(true, std::memory_order_relaxed);
                return;
            }

            producedFrames.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    });

    std::thread consumer([&] {
        uint64_t expectedFrameCounter = 0;
        for (size_t iteration = 0; iteration < consumerIterations; ++iteration) {
            while (ring.getAvailableRead() < consumerFrameSamples) {
                std::this_thread::yield();
            }

            const size_t read = ring.read(readBuffer.data(), consumerFrameSamples);
            if (read != consumerFrameSamples) {
                failure.store(true, std::memory_order_relaxed);
                keepRunning.store(false, std::memory_order_release);
                return;
            }

            for (size_t frame = 0; frame < 384; ++frame) {
                const size_t base = frame * channelCount;
                const float left = readBuffer[base];
                const float right = readBuffer[base + 1];
                const float expectedLeft = float(expectedFrameCounter * 2u);
                const float expectedRight = float(expectedFrameCounter * 2u + 1u);

                if (left != expectedLeft || right != expectedRight) {
                    std::cerr << "[FAIL] Data mismatch at frame " << expectedFrameCounter
                              << ": got (" << left << ", " << right << ") expected ("
                              << expectedLeft << ", " << expectedRight << ")\n";
                    failure.store(true, std::memory_order_relaxed);
                    keepRunning.store(false, std::memory_order_release);
                    return;
                }

                expectedFrameCounter += 1u;
            }

            consumedFrames.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }

        keepRunning.store(false, std::memory_order_release);
    });

    producer.join();
    consumer.join();

    if (failure.load(std::memory_order_relaxed)) {
        return false;
    }

    if (!checkCondition(consumedFrames.load() == consumerIterations, "Consumer did not complete expected iterations")) {
        return false;
    }

    if (!checkCondition(producedFrames.load() > 0, "Producer did not write any frames")) {
        return false;
    }

    std::cout << "[PASS] Real-time 48kHz 2-channel float test passed. "
              << producedFrames.load() << " producer frames and "
              << consumedFrames.load() << " consumer frames processed.\n";
    return true;
}

bool testWrapAroundAndCapacity() {
    const size_t bufferCapacity = 16;
    SPSCAudioRingBuffer<float> ring(bufferCapacity);

    std::vector<float> source1(10);
    for (size_t i = 0; i < source1.size(); ++i) {
        source1[i] = float(i);
    }

    const size_t written1 = ring.write(source1.data(), source1.size());
    if (!checkCondition(written1 == source1.size(), "Initial write size mismatch")) {
        return false;
    }

    std::vector<float> target1(7);
    const size_t read1 = ring.read(target1.data(), target1.size());
    if (!checkCondition(read1 == target1.size(), "Initial read size mismatch")) {
        return false;
    }

    for (size_t i = 0; i < target1.size(); ++i) {
        if (!checkCondition(target1[i] == float(i), "Initial read content mismatch")) {
            return false;
        }
    }

    std::vector<float> source2(7);
    for (size_t i = 0; i < source2.size(); ++i) {
        source2[i] = float(10 + i);
    }

    const size_t written2 = ring.write(source2.data(), source2.size());
    if (!checkCondition(written2 == source2.size(), "Second write size mismatch")) {
        return false;
    }

    std::vector<float> target2(10);
    const size_t read2 = ring.read(target2.data(), target2.size());
    if (!checkCondition(read2 == target2.size(), "Second read size mismatch")) {
        return false;
    }

    for (size_t i = 0; i < target2.size(); ++i) {
        const float expected = float(7 + i);
        if (!checkCondition(target2[i] == expected, "Second read content mismatch")) {
            return false;
        }
    }

    std::cout << "[PASS] Wrap-around and capacity test passed.\n";
    return true;
}

int main() {
    bool success = true;
    success &= testRealTime48kHzTwoChannelFloat();
    success &= testWrapAroundAndCapacity();

    if (!success) {
        std::cerr << "One or more SPSCAudioRingBuffer tests failed.\n";
        return 1;
    }

    std::cout << "All SPSCAudioRingBuffer tests passed.\n";
    return 0;
}
