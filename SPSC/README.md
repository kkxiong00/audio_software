# SPSC Audio Ring Buffer

A high-performance, lock-free Single Producer, Single Consumer (SPSC) ring buffer implementation designed for real-time audio applications.

## Overview

This module provides a thread-safe, lock-free circular buffer specifically optimized for audio streaming scenarios where one thread produces audio data (e.g., microphone input) and another thread consumes it (e.g., speaker output).

## Features

- **Lock-Free Design**: Uses atomic operations for thread-safe synchronization without locks
- **Template-Based**: Works with any data type `T` (typically `float` for audio samples)
- **Memory Efficient**: Single contiguous memory allocation with wrap-around semantics
- **Real-Time Safe**: No dynamic memory allocation after construction
- **Thread-Safe**: Dedicated producer and consumer thread operations

## Architecture

### Components

- **SPSCAudioRingBuffer.h**: Core template class implementing the lock-free ring buffer
  - `write()`: Producer thread writes audio samples
  - `read()`: Consumer thread reads audio samples
  - `getAvailableRead()`: Query available data to read
  - `getAvailableWrite()`: Query available space to write

- **main.cpp**: Demonstration with simulated producer/consumer threads
  - Mic thread (producer): Simulates microphone input at ~5.3ms intervals
  - Speaker thread (consumer): Simulates speaker output at ~10ms intervals
  - Priming mechanism: Ensures buffer has sufficient data before playback

## Usage

### Basic Example

```cpp
#include "SPSCAudioRingBuffer.h"

// Create a ring buffer with capacity of 2048 samples
SPSCAudioRingBuffer<float> buffer(2048);

// Producer thread: write audio samples
std::vector<float> audioData(256);
size_t written = buffer.write(audioData.data(), audioData.size());

// Consumer thread: read audio samples
std::vector<float> outputData(480);
size_t read = buffer.read(outputData.data(), outputData.size());
```

## Thread Safety Guarantees

- **Producer Only**: The `write()` method must be called only from the producer thread
- **Consumer Only**: The `read()` method must be called only from the consumer thread
- **Memory Ordering**: Uses appropriate atomic memory orders (`acquire`, `release`) for efficient synchronization
- **No Copying**: Copy and move constructors are deleted to prevent accidental thread safety violations

## Implementation Details

### Empty vs. Full State

The buffer allocates `capacity + 1` slots to distinguish between empty and full states:
- When `head == tail`: Buffer is empty
- When `(head + 1) % capacity == tail`: Buffer is full

### Circular Wrap-Around

Data wraps around the end of the buffer:
```
[0] [1] [2] ... [n-1] [0] [1] ...
^tail          ^head  (wraps to start)
```

## Building

```bash
cd SPSC
mkdir build
cd build
cmake ..
make
./audio_spsc_demo
```

## Performance Considerations

- **Lock-Free**: Avoids mutex overhead, enabling true real-time operation
- **Memory Order**: Uses relaxed operations where safe to reduce synchronization overhead
- **Buffer Sizing**: Choose capacity based on producer/consumer frame size differences

## Example Output

```
[Mic Thread] Buffer primed successfully.
[Speaker Thread] Processed 100 blocks seamlessly.
[Speaker Thread] Processed 200 blocks seamlessly.
```

## Notes

- This implementation assumes a single producer and single consumer
- For multiple producers or consumers, use a different synchronization mechanism
- Audio underruns trigger re-priming with silence to maintain audio continuity
