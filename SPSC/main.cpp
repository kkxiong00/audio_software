#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include "SPSCAudioRingBuffer.h"

// Global shared context
SPSCAudioRingBuffer<float> audioRingBuffer(2048);
std::atomic<bool> isPrimed{false};
std::atomic<bool> running{true};

void micThreadLoop() {
    std::vector<float> mockMicData(256, 0.5f); // Dummy audio signal
    while (running.load()) {
        audioRingBuffer.write(mockMicData.data(), mockMicData.size());

        if (!isPrimed.load(std::memory_order_relaxed) && audioRingBuffer.getAvailableRead() >= 480) {
            isPrimed.store(true, std::memory_order_relaxed);
            std::cout << "[Mic Thread] Buffer primed successfully.\n";
        }
        
        // Simulating ~5.3ms frame interval for 256 samples @ 48kHz
        std::this_thread::sleep_for(std::chrono::microseconds(5333));
    }
}

void speakerThreadLoop() {
    std::vector<float> mockSpeakerData(480, 0.0f);
    int successfulReads = 0;

    while (running.load()) {
        if (!isPrimed.load(std::memory_order_relaxed)) {
            std::fill_n(mockSpeakerData.data(), mockSpeakerData.size(), 0.0f);
        } else {
            size_t samplesRead = audioRingBuffer.read(mockSpeakerData.data(), mockSpeakerData.size());
            if (samplesRead < mockSpeakerData.size()) {
                // Fill remainder with silence & re-prime on underrun
                std::fill_n(mockSpeakerData.data() + samplesRead, mockSpeakerData.size() - samplesRead, 0.0f);
                isPrimed.store(false, std::memory_order_relaxed);
                std::cout << "[Speaker Thread] Audio underrun! Re-priming...\n";
            } else {
                successfulReads++;
                if (successfulReads % 100 == 0) {
                    std::cout << "[Speaker Thread] Processed " << successfulReads << " blocks seamlessly.\n";
                }
            }
        }
        // Simulating ~10ms frame interval for 480 samples @ 48kHz
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

int main() {
    std::cout << "Starting SPSC Real-Time Audio Simulation...\n";
    
    std::thread mic(micThreadLoop);
    std::thread speaker(speakerThreadLoop);

    // Let the simulation run for 3 seconds
    std::this_thread::sleep_for(std::chrono::seconds(3));

    running.store(false);
    mic.join();
    speaker.join();

    std::cout << "Simulation completed safely.\n";
    return 0;
}
