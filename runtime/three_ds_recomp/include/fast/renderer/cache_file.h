#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <ostream>
#include <span>
#include <string>
#include <thread>

namespace Fast::Renderer {
// Writes hundreds of megabytes beside a running game: at full speed they hold a
// disk for seconds, and whatever the game reads next waits behind them. `Hurry`
// (the owner is closing) ends the pauses.
struct CacheWritePace {
    uint64_t BytesPerSecond = 32ULL << 20U;
    const std::atomic<bool>* Hurry = nullptr;

    [[nodiscard]] bool Hurried() const noexcept { return Hurry != nullptr && Hurry->load(); }
    void Write(std::ostream& output, const void* data, uint64_t size) const {
        constexpr uint64_t kPortion = 2ULL << 20U;
        const auto* bytes = static_cast<const char*>(data);
        for (uint64_t offset = 0; offset < size && output; offset += kPortion) {
            const uint64_t count = std::min(kPortion, size - offset);
            output.write(bytes + offset, static_cast<std::streamsize>(count));
            if (count == kPortion && BytesPerSecond != 0U && !Hurried())
                std::this_thread::sleep_for(std::chrono::microseconds(count * 1000000U / BytesPerSecond));
        }
    }
};
// Publish only a closed, complete file. Readers see either the old or new entry.
// This protects process interruptions, not power-loss durability of the filesystem.
bool WriteCacheFileAtomically(const std::filesystem::path& path,
                              std::span<const uint8_t> header,
                              std::span<const uint8_t> payload,
                              std::string* error = nullptr);
// The same at a pace. Hurried means given up here: nothing is published.
bool WriteCacheFileAtomically(const std::filesystem::path& path,
                              std::span<const uint8_t> header,
                              std::span<const uint8_t> payload,
                              std::string* error, const CacheWritePace* pace);
}
