#pragma once

#include <atomic>
#include <array>
#include <cstdint>

template<typename T, size_t N>
class LockFreeRingBuffer {
public:
    static_assert(N > 1, "Ring buffer size must be greater than 1");

    LockFreeRingBuffer() {
        buffer.fill(T{});
    }

    bool write(const T& item) {
        size_t w = writeIndex.load(std::memory_order_relaxed);
        size_t r = readIndex.load(std::memory_order_acquire);
        if ((w + 1) % N == r) return false;

        buffer[w] = item;
        writeIndex.store((w + 1) % N, std::memory_order_release);
        return true;
    }

    bool read(T& item) {
        size_t r = readIndex.load(std::memory_order_relaxed);
        size_t w = writeIndex.load(std::memory_order_acquire);
        if (r == w) return false;

        item = buffer[r];
        readIndex.store((r + 1) % N, std::memory_order_release);
        return true;
    }

    size_t count() const {
        size_t w = writeIndex.load(std::memory_order_acquire);
        size_t r = readIndex.load(std::memory_order_acquire);
        return (w >= r) ? (w - r) : (N - r + w);
    }

    bool isEmpty() const { return count() == 0; }
    bool isFull() const { return count() == N - 1; }

    void clear() {
        writeIndex.store(0, std::memory_order_release);
        readIndex.store(0, std::memory_order_release);
    }

    size_t capacity() const { return N - 1; }

private:
    std::array<T, N> buffer;
    std::atomic<size_t> writeIndex{0};
    std::atomic<size_t> readIndex{0};
};

template<typename T, size_t N>
class LockFreePointerRingBuffer {
public:
    static_assert(N > 1, "Ring buffer size must be greater than 1");

    LockFreePointerRingBuffer() = default;

    bool write(T* item) {
        size_t w = writeIndex.load(std::memory_order_relaxed);
        size_t r = readIndex.load(std::memory_order_acquire);
        if ((w + 1) % N == r) return false;

        buffer[w] = item;
        writeIndex.store((w + 1) % N, std::memory_order_release);
        return true;
    }

    bool read(T*& item) {
        size_t r = readIndex.load(std::memory_order_relaxed);
        size_t w = writeIndex.load(std::memory_order_acquire);
        if (r == w) return false;

        item = buffer[r];
        readIndex.store((r + 1) % N, std::memory_order_release);
        return true;
    }

    size_t count() const {
        size_t w = writeIndex.load(std::memory_order_acquire);
        size_t r = readIndex.load(std::memory_order_acquire);
        return (w >= r) ? (w - r) : (N - r + w);
    }

    bool isEmpty() const { return count() == 0; }
    bool isFull() const { return count() == N - 1; }

    void clear() {
        writeIndex.store(0, std::memory_order_release);
        readIndex.store(0, std::memory_order_release);
    }

    size_t capacity() const { return N - 1; }

private:
    std::array<T*, N> buffer;
    std::atomic<size_t> writeIndex{0};
    std::atomic<size_t> readIndex{0};
};
