#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace grand {

template <typename T, size_t Capacity>
class SpscRingBuffer {
public:
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");

    bool push(const T& item) {
        const size_t head = mHead.load(std::memory_order_relaxed);
        const size_t next = (head + 1) & (Capacity - 1);
        if (next == mTail.load(std::memory_order_acquire)) {
            return false; // Full
        }
        mBuffer[head] = item;
        mHead.store(next, std::memory_order_release);
        return true;
    }

    size_t pushBulk(const T* data, size_t count) {
        size_t pushed = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!push(data[i])) break;
            ++pushed;
        }
        return pushed;
    }

    bool pop(T& item) {
        const size_t tail = mTail.load(std::memory_order_relaxed);
        if (tail == mHead.load(std::memory_order_acquire)) {
            return false; // Empty
        }
        item = mBuffer[tail];
        mTail.store((tail + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }

    void clear() {
        mTail.store(mHead.load(std::memory_order_acquire), std::memory_order_release);
    }

private:
    std::array<T, Capacity> mBuffer{};
    std::atomic<size_t> mHead{0};
    std::atomic<size_t> mTail{0};
};

} // namespace grand
