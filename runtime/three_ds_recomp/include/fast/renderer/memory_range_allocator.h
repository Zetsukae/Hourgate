#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>

namespace Fast::Renderer {

// Byte ranges handed out of one fixed-size block of device memory. A driver
// takes about a third of a millisecond for every allocation of its own, and a
// new scene needs hundreds of buffers in its first frame.
class MemoryRangeAllocator final {
  public:
    explicit MemoryRangeAllocator(uint64_t size) : mSize(size) {
        if (size != 0U) mFree.emplace(0U, size);
    }

    // First fit; alignment is a power of two. The offset is the range's key.
    [[nodiscard]] std::optional<uint64_t> Allocate(uint64_t bytes, uint64_t alignment) {
        if (bytes == 0U) return std::nullopt;
        alignment = std::max<uint64_t>(alignment, 1U);
        for (auto range = mFree.begin(); range != mFree.end(); ++range) {
            const auto [start, length] = *range;
            const uint64_t offset = (start + alignment - 1U) & ~(alignment - 1U);
            const uint64_t skipped = offset - start;
            if (skipped > length || bytes > length - skipped) continue;
            mFree.erase(range);
            if (skipped != 0U) mFree.emplace(start, skipped);
            if (const uint64_t rest = length - skipped - bytes; rest != 0U) mFree.emplace(offset + bytes, rest);
            mUsed.emplace(offset, bytes);
            return offset;
        }
        return std::nullopt;
    }

    // Returns a range and joins it with its free neighbours.
    bool Release(uint64_t offset) {
        const auto used = mUsed.find(offset);
        if (used == mUsed.end()) return false;
        auto range = mFree.emplace(offset, used->second).first;
        mUsed.erase(used);
        if (const auto next = std::next(range); next != mFree.end() && range->first + range->second == next->first) {
            range->second += next->second;
            mFree.erase(next);
        }
        if (range != mFree.begin()) {
            const auto previous = std::prev(range);
            if (previous->first + previous->second == range->first) {
                previous->second += range->second;
                mFree.erase(range);
            }
        }
        return true;
    }

    [[nodiscard]] bool Empty() const noexcept { return mUsed.empty(); }
    [[nodiscard]] uint64_t Size() const noexcept { return mSize; }
    [[nodiscard]] size_t FreeRanges() const noexcept { return mFree.size(); }

  private:
    uint64_t mSize = 0;
    std::map<uint64_t, uint64_t> mFree;
    std::map<uint64_t, uint64_t> mUsed;
};

} // namespace Fast::Renderer
