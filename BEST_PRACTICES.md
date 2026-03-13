# DAW-AI Coding Best Practices Guide

> **Note:** This document outlines the coding standards and best practices for the DAW-AI project. All contributors should follow these guidelines.

---

## Table of Contents

1. [Naming Conventions](#naming-conventions)
2. [Constants and Magic Numbers](#constants-and-magic-numbers)
3. [String Management](#string-management)
4. [Error Handling](#error-handling)
5. [Logging](#logging)
6. [Memory Management](#memory-management)
7. [Code Organization](#code-organization)
8. [Audio Processing Guidelines](#audio-processing-guidelines)
9. [UI Development](#ui-development)
10. [Testing](#testing)

---

## Naming Conventions

### General Rules

| Element | Convention | Example |
|---------|------------|---------|
| Classes/Structs | PascalCase | `AudioEngine`, `TimelineView` |
| Functions/Methods | PascalCase | `loadAudioFile()`, `processBlock()` |
| Variables | camelCase | `currentPosition`, `clipDuration` |
| Constants | kPrefix + PascalCase | `kMaxTrackHeight`, `kDefaultBPM` |
| Enum values | PascalCase | `TrackType::Audio`, `StemModel::FourStem` |
| Member variables | m prefix + camelCase | `mAudioBuffer`, `mTransport` |
| Static variables | s prefix + camelCase | `sInstance`, `sCounter` |

### Examples

```cpp
// Good
class AudioClipPlayer {
private:
    int mPlayerId = 0;
    juce::AudioBuffer<float> mAudioBuffer;
    
public:
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);
    bool loadAudioFile(const juce::File& file);
};

// Constants
static constexpr int kMaxTrackHeight = 100;
static constexpr double kDefaultBPM = 120.0;
```

```cpp
// Bad - inconsistent naming
class audio_player {  // Class should be PascalCase
    int player_id = 0;  // Should be mPlayerId
    int PlayerID = 0;   // Inconsistent casing
};
```

---

## Constants and Magic Numbers

### Rule: Never Use Magic Numbers

All numeric values should be defined as constants in `Constants.h`.

### How to Add New Constants

1. Open `src/app/Constants.h`
2. Find the appropriate namespace (UI, Audio, Transport, etc.)
3. Add your constant with descriptive name

```cpp
// Good - use constants
void setTrackHeight(int height) {
    mTrackHeight = juce::jmax(Constants::UI::kMinTrackHeight, 
                             juce::jmin(Constants::UI::kMaxTrackHeight, height));
}

// Bad - magic numbers
void setTrackHeight(int height) {
    mTrackHeight = juce::jmax(20, juce::jmin(100, height));
}
```

### Constants Namespaces

| Namespace | Contents |
|-----------|----------|
| `Constants::UI` | Track heights, mixer dimensions, colors |
| `Constants::Timeline` | Zoom levels, view durations |
| `Constants::Audio` | Sample rates, buffer sizes, FFT sizes |
| `Constants::Transport` | BPM, quantization, metronome settings |
| `Constants::MIDI` | Note ranges, durations |
| `Constants::Files` | Path limits, backup settings |
| `Constants::Colors` | Track colors |

---

## String Management

### Rule: Use UIStrings for User-Facing Text

All user-facing strings should be defined in `UIStrings.h`.

```cpp
// Good - use UIStrings
#include "app/UIStrings.h"

void showError() {
    notifyUser(UIStrings::Errors::loadFailed());
}

// Bad - hardcoded strings
void showError() {
    notifyUser("Failed to load file");
}
```

### When to Use UIStrings

- Menu items
- Button labels
- Dialog titles
- Error messages
- Status messages
- Tooltips

### When NOT to Use UIStrings

- Internal identifiers
- File paths
- Console/log messages
- Non-user-facing debug text

---

## Error Handling

### Rule: Always Check Return Values

Critical operations must check their return values and handle failures appropriately.

```cpp
// Good - check return value
bool AudioClipPlayer::loadAudioFile(const juce::File& file) {
    auto reader = formatManager.createReaderFor(file);
    if (reader == nullptr) {
        LOG_ERROR("Failed to create reader for: " + file.getFullPathName());
        return false;
    }
    
    bool readResult = reader->read(&buffer, ...);
    if (!readResult) {
        LOG_ERROR("Failed to read audio data from: " + file.getFullPathName());
        return false;
    }
    
    return true;
}
```

```cpp
// Bad - ignore return value
bool loadAudioFile(const juce::File& file) {
    auto reader = formatManager.createReaderFor(file);
    reader->read(&buffer, ...);  // Result not checked!
    return true;
}
```

### Error Handling Patterns

1. **Return bool for functions that can fail**
   ```cpp
   bool saveProject(const File& file);
   ```

2. **Use exceptions sparingly** (prefer return values for expected failures)

3. **Log errors at the point of failure**
   ```cpp
   LOG_ERROR("Failed to load audio: " + file.getFullPathName());
   ```

4. **Provide context in error messages**
   ```cpp
   // Good
   LOG_ERROR("AudioEngine: Failed to initialize device - " + errorMessage);
   
   // Bad
   LOG_ERROR("Failed");
   ```

---

## Logging

### Rule: Use Appropriate Log Levels

| Level | When to Use |
|-------|-------------|
| `LOG_ERROR` | Failures that prevent operation |
| `LOG_WARN` | Unexpected but recoverable issues |
| `LOG_INFO` | Normal operation milestones |
| `LOG_DEBUG` | Detailed debugging info |

### Audio Callback Logging

**CRITICAL:** Never log in real-time audio callback paths in release builds!

```cpp
// Good - guard with #ifdef DEBUG
void processBlock(AudioBuffer& buffer, MidiBuffer&) {
#ifdef DEBUG
    LOG_INFO("Processing block with " + String(buffer.getNumSamples()) + " samples");
#endif
    // Audio processing code...
}

// Or use static counter to limit logging
void processBlock(AudioBuffer& buffer, MidiBuffer&) {
    static int callCount = 0;
    if (callCount < 3) {
        LOG_DEBUG("First call #" + String(callCount++));
    }
    // Audio processing code...
}
```

### Where NOT to Log

- Audio callback paths (processBlock, audioDeviceIOCallback)
- Timer callbacks that fire frequently
- Locked sections of code

---

## Memory Management

### Smart Pointers

Use JUCE smart pointers instead of raw pointers where possible:

| Pointer Type | Use When |
|-------------|----------|
| `std::unique_ptr` | Exclusive ownership, memory lifecycle managed by one object |
| `std::shared_ptr` | Shared ownership, reference counted |
| `std::weak_ptr` | Observing without ownership, check with `expired()` before use |

```cpp
// Good - use smart pointers
class AudioEngine {
private:
    std::unique_ptr<AudioProcessorGraph> mGraph;
    std::shared_ptr<Transport> mTransport;
    std::weak_ptr<AudioClipPlayer> mPlayer;  // Observing, not owning
    
public:
    void setPlayer(std::shared_ptr<AudioClipPlayer> player) {
        mPlayer = player;
        if (auto p = mPlayer.lock()) {
            p->reset();
        }
    }
};
```

### Raw Pointers

Raw pointers are acceptable when:
- Ownership is clearly external (e.g., callbacks from JUCE)
- Lifetime is guaranteed by the application (singletons)
- Clear documentation of ownership model

```cpp
// Acceptable - JUCE owns the callback
class AudioEngine : public AudioIODeviceCallback {
private:
    juce::AudioDeviceManager* mDeviceManager;  // JUCE manages lifetime
};
```

---

## Code Organization

### File Structure

```
src/
├── app/
│   ├── Constants.h      # All magic numbers
│   ├── UIStrings.h      # All UI strings
│   └── DawLogger.h      # Logging utilities
├── engine/
│   ├── AudioEngine.h    # Core audio processing
│   ├── Transport.h       # Transport control
│   └── ...
├── project/
│   ├── Project.h        # Project data model
│   ├── Track.h          # Track data model
│   └── ...
└── ui/
    ├── DAWLayout.h     # Main layout
    ├── TimelineView.h   # Timeline UI
    └── ...
```

### Class Organization

Each header file should follow this order:

1. Include guards
2. Includes (alphabetical)
3. Forward declarations
4. Constants/Types
5. Class declaration
   - Public types
   - Constructor/Destructor
   - Public methods
   - Public members
   - Protected methods
   - Protected members
   - Private methods (implementations inline at bottom)
   - Private members
6. Inline implementations

---

## Audio Processing Guidelines

### Real-Time Safety

1. **Never allocate memory in audio callbacks**
   ```cpp
   // Bad - allocation in callback
   void processBlock(AudioBuffer& buffer, MidiBuffer&) {
       std::vector<float> temp(buffer.getNumSamples());  // NO!
   }
   
   // Good - use pre-allocated buffers
   void processBlock(AudioBuffer& buffer, MidiBuffer&) {
       mTempBuffer.setSize(1, buffer.getNumSamples());  // Pre-allocated
   }
   ```

2. **Avoid locks in audio callbacks**
   ```cpp
   // Bad - lock in callback
   void processBlock(AudioBuffer& buffer, MidiBuffer&) {
       std::lock_guard<std::mutex> lock(mMutex);  // Can cause audio glitches
   }
   
   // Good - lock-free or double-buffer
   void processBlock(AudioBuffer& buffer, MidiBuffer&) {
       // Use atomic operations or separate buffers
   }
   ```

3. **Keep processing deterministic**
   ```cpp
   // Avoid - non-deterministic operations
   void processBlock(AudioBuffer& buffer, MidiBuffer&) {
       if (someExternalVariable) {  // Can cause glitches
           buffer.applyGain(0.5f);
       }
   }
   ```

### Buffer Processing

```cpp
// Standard audio processing pattern
void AudioClipPlayer::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    if (!isLoaded() || mClipDuration <= 0) {
        buffer.clear();
        return;
    }
    
    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();
    
    for (int ch = 0; ch < numChannels && ch < mAudioBuffer.getNumChannels(); ++ch) {
        auto* outData = buffer.getWritePointer(ch);
        auto* inData = mAudioBuffer.getReadPointer(ch);
        
        for (int s = 0; s < numSamples; ++s) {
            outData[s] = inData[s] * mGain;
        }
    }
}
```

---

## UI Development

### JUCE Component Guidelines

1. **Use RAII for component ownership**
   ```cpp
   // Good - OwnedArray manages lifetime
   class MyComponent : public Component {
   private:
       OwnedArray<Slider> mSliders;
       
   public:
       MyComponent() {
           mSliders.add(new Slider());
       }
   };
   ```

2. **Handle resize properly**
   ```cpp
   void resized() override {
       mButton.setBounds(10, 10, 100, 30);
       mSlider.setBounds(10, 50, getWidth() - 20, 20);
   }
   ```

3. **Repaint efficiently**
   ```cpp
   // Good - only repaint when needed
   void timerCallback() override {
       if (hasChanged) {
           repaint();  // Only when data changed
       }
   }
   ```

### Performance Tips

1. **Cache expensive computations**
   ```cpp
   // Bad - recalculate on every paint
   void paint(Graphics& g) {
       auto waveform = calculateWaveform();  // Expensive!
       g.drawImage(waveform, ...);
   }
   
   // Good - cache the waveform
   void paint(Graphics& g) {
       g.drawImage(mCachedWaveform, ...);  // Pre-computed
   }
   ```

2. **Use dirty flags**
   ```cpp
   bool mNeedsUpdate = true;
   
   void update() {
       mNeedsUpdate = true;
       repaint();
   }
   
   void paint(Graphics& g) {
       if (mNeedsUpdate) {
           recalculate();
           mNeedsUpdate = false;
       }
       // ... draw
   }
   ```

---

## Testing

### Unit Testing Guidelines

1. **Test one thing per test**
   ```cpp
   void testClipTiming() {
       AudioClipPlayer player;
       player.setClipTiming(1000, 5000, 44100.0);
       expect(player.getClipStart() == 1000);
       expect(player.getClipDuration() == 5000);
   }
   ```

2. **Use meaningful assertions**
   ```cpp
   // Good
       expectEquals(actualPosition, expectedPosition, 
                    "Playhead should be at expected position after 100ms");
   
   // Bad
       expect(actualPosition == expectedPosition);
   ```

3. **Test edge cases**
   ```cpp
   void testEmptyBuffer() {
       AudioBuffer<float> buffer(0, 0);
       // Should handle gracefully
       expectNotThrows(processBuffer(buffer));
   }
   ```

---

## Quick Reference

### Do's and Don'ts

| Do | Don't |
|----|-------|
| Use `Constants.h` for numbers | Use magic numbers |
| Use `UIStrings.h` for UI text | Hardcode strings |
| Check return values | Ignore failures |
| Guard audio logging with `#ifdef DEBUG` | Log in real-time callbacks |
| Use smart pointers | Use raw `new`/`delete` |
| Pre-allocate audio buffers | Allocate in audio callbacks |
| Use `juce::jmax`/`juce::jmin` | Use raw `std::max`/`std::min` |
| Keep classes focused | Create god classes |
| Document ownership | Leave raw pointers undocumented |
| Pre-allocate audio buffers | Allocate in audio callbacks |

---

## Implementation Notes (March 2026)

### Changes Implemented from Code Review

1. **Constants.h** - Created centralized constants file
   - `Constants::UI` - Track heights, mixer dimensions
   - `Constants::Audio` - Sample rates, buffer sizes
   - `Constants::Transport` - BPM, quantization settings
   - `Constants::Timeline` - Zoom levels, view durations

2. **UIStrings.h** - Created centralized UI strings
   - Menu names, button labels, error messages
   - Status messages, effect names

3. **Track helper methods** - Added to Track.h
   - `getNumClipsWithSources()` - Count clips with audio
   - `getClipWithSourceAtIndex()` - Get clip by index among clips with sources
   - `getClipIndexWithSource()` - Get index of a specific clip

4. **Audio callback optimization**
   - All debug logging guarded with `#ifdef DEBUG`
   - Pre-allocated buffer in AudioEngine (`mPreallocatedBuffer`)
   - Buffer resized in `audioDeviceAboutToStart()`

5. **Error handling improvement**
   - Added `readResult` check in AudioClipPlayer::loadAudioFile()

### Files Modified/Created

| File | Action |
|------|--------|
| `src/app/Constants.h` | Created |
| `src/app/UIStrings.h` | Created |
| `src/project/Track.h` | Modified - added helper methods |
| `src/engine/AudioClipPlayer.h` | Modified - error handling, debug guards |
| `src/engine/AudioEngine.h` | Modified - pre-allocated buffer, debug guards |
| `src/engine/ProjectAudioGraph.h` | Modified - debug guards |

---

## Related Documents

- [CODE_REVIEW.md](./CODE_REVIEW.md) - Known issues and technical debt
- [Constants.h](./src/app/Constants.h) - All defined constants
- [UIStrings.h](./src/app/UIStrings.h) - All UI strings

---

*Last updated: March 12, 2026*
