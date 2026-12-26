#include "fast/renderer/spirv_cache.h"
#include "fast/renderer/cache_file.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <span>
#include <sstream>
#include <stdexcept>

namespace Fast::Renderer {
namespace {
constexpr uint32_t kMagic = 0x32565053, kVersion = 2, kSpirvMagic = 0x07230203;
constexpr size_t kHeaderBytes = 40;
using Clock = std::chrono::steady_clock;
uint64_t Elapsed(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
}
uint64_t Hash(std::span<const uint8_t> bytes, uint64_t seed = 14695981039346656037ULL) {
    for (auto byte : bytes) seed = (seed ^ byte) * 1099511628211ULL;
    return seed;
}
std::span<const uint8_t> Bytes(std::string_view value) {
    return {reinterpret_cast<const uint8_t*>(value.data()), value.size()};
}
void Append(std::vector<uint8_t>& bytes, uint64_t value, size_t count) {
    for (size_t i = 0; i < count; ++i) bytes.push_back(static_cast<uint8_t>(value >> (8 * i)));
}
uint64_t Read(std::span<const uint8_t> bytes, size_t offset, size_t count) {
    uint64_t result = 0;
    for (size_t i = 0; i < count; ++i) result |= uint64_t{bytes[offset + i]} << (8 * i);
    return result;
}
bool ValidWords(std::span<const uint32_t> words) {
    if (words.size() < 5 || words[0] != kSpirvMagic || words[3] == 0 || words[4] != 0) return false;
    for (size_t offset = 5; offset < words.size();) {
        const size_t count = words[offset] >> 16;
        if (count == 0 || count > words.size() - offset) return false;
        offset += count;
    }
    return true;
}
}

void SpirvCache::Configure(std::filesystem::path directory, std::string compilerContract) {
    mDirectory = SpirvCacheDirectory(directory);
    mCompilerContract = std::move(compilerContract);
    std::lock_guard lock(mStatsMutex);
    mLastWriteError.clear();
    mStats = {};
}

std::filesystem::path SpirvCache::EntryPath(std::string_view source, SpirvStage stage) const {
    auto contract = mCompilerContract + "/" + std::to_string(static_cast<uint32_t>(stage));
    const auto first = Hash(Bytes(source), Hash(Bytes(contract)));
    const auto second = Hash(Bytes(contract), Hash(Bytes(source), 1099511628211ULL));
    std::ostringstream name;
    name << std::hex << first << '_' << second << ".spvc";
    return mDirectory / name.str();
}

std::optional<SpirvCacheEntry> ReadSpirvCacheEntry(const std::filesystem::path& path) {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error || size < kHeaderBytes || size > SpirvCache::MaximumEntryBytes) return std::nullopt;
    std::ifstream input(path, std::ios::binary);
    std::array<uint8_t, kHeaderBytes> header{};
    if (!input.read(reinterpret_cast<char*>(header.data()), header.size())) return std::nullopt;
    const auto stage = Read(header, 8, 4), contract = Read(header, 12, 4), source = Read(header, 16, 4),
               count = Read(header, 20, 4);
    if (Read(header, 0, 4) != kMagic || Read(header, 4, 4) != kVersion || stage < 1 || stage > 3 || count < 5 ||
        Read(header, 24, 8) != size - kHeaderBytes || contract + source + count * 4 != size - kHeaderBytes)
        return std::nullopt;
    std::vector<uint8_t> data(static_cast<size_t>(size - kHeaderBytes));
    if (!input.read(reinterpret_cast<char*>(data.data()), data.size()) ||
        input.peek() != std::char_traits<char>::eof() || Hash(data) != Read(header, 32, 8)) return std::nullopt;
    SpirvCacheEntry entry;
    entry.Stage = static_cast<SpirvStage>(stage);
    const auto contractEnd = data.begin() + static_cast<std::ptrdiff_t>(contract);
    const auto sourceEnd = contractEnd + static_cast<std::ptrdiff_t>(source);
    entry.CompilerContract.assign(data.begin(), contractEnd);
    entry.Source.assign(contractEnd, sourceEnd);
    entry.Words.reserve(static_cast<size_t>(count));
    for (size_t offset = static_cast<size_t>(contract + source); offset < data.size(); offset += 4)
        entry.Words.push_back(static_cast<uint32_t>(Read(data, offset, 4)));
    if (!ValidWords(entry.Words)) return std::nullopt;
    return entry;
}

std::filesystem::path SpirvCacheDirectory(const std::filesystem::path& cacheDirectory) {
    return cacheDirectory.empty() ? cacheDirectory : cacheDirectory / "spirv-v2";
}

bool SpirvCache::Load(const std::filesystem::path& path, std::string_view source,
                      SpirvStage stage, std::vector<uint32_t>& words) {
    words.clear();
    std::error_code error;
    if (!std::filesystem::exists(path, error) || error) return false;
    auto entry = ReadSpirvCacheEntry(path);
    if (!entry || entry->Stage != stage || entry->CompilerContract != mCompilerContract || entry->Source != source) {
        std::lock_guard lock(mStatsMutex);
        ++mStats.Rejected;
        return false;
    }
    words = std::move(entry->Words);
    return true;
}

bool SpirvCache::Store(const std::filesystem::path& path, std::string_view source,
                       SpirvStage stage, const std::vector<uint32_t>& words) {
    const uint64_t size = mCompilerContract.size() + source.size() + uint64_t{words.size()} * 4;
    if (size > MaximumEntryBytes - kHeaderBytes) {
        std::lock_guard lock(mStatsMutex);
        mLastWriteError = "shader cache entry exceeds storage limit";
        return false;
    }
    std::vector<uint8_t> payload;
    payload.reserve(static_cast<size_t>(size));
    const auto contract = Bytes(mCompilerContract);
    payload.insert(payload.end(), contract.begin(), contract.end());
    const auto text = Bytes(source);
    payload.insert(payload.end(), text.begin(), text.end());
    for (auto word : words) Append(payload, word, 4);
    std::vector<uint8_t> header;
    Append(header, kMagic, 4); Append(header, kVersion, 4);
    Append(header, static_cast<uint32_t>(stage), 4);
    Append(header, mCompilerContract.size(), 4); Append(header, source.size(), 4);
    Append(header, words.size(), 4); Append(header, size, 8); Append(header, Hash(payload), 8);
    std::string error;
    const bool written = WriteCacheFileAtomically(path, header, payload, &error);
    std::lock_guard lock(mStatsMutex);
    mLastWriteError = std::move(error);
    return written;
}

std::vector<uint32_t> SpirvCache::Resolve(std::string_view source, SpirvStage stage, const Compile& compile) {
    const auto count = [this](uint64_t SpirvCacheStats::*field, uint64_t value = 1) {
        std::lock_guard lock(mStatsMutex);
        mStats.*field += value;
    };
    count(&SpirvCacheStats::Requests);
    const auto path = Enabled() ? EntryPath(source, stage) : std::filesystem::path{};
    std::vector<uint32_t> words;
    const auto readStart = Clock::now();
    const bool found = !path.empty() && Load(path, source, stage, words);
    count(&SpirvCacheStats::ReadNanoseconds, Elapsed(readStart));
    if (found) {
        count(&SpirvCacheStats::Hits);
        return words;
    }
    count(&SpirvCacheStats::Misses);
    count(&SpirvCacheStats::Compilations);
    const auto compileStart = Clock::now();
    try {
        words = compile();
        if (!ValidWords(words)) throw std::runtime_error("compiler returned malformed SPIR-V");
    } catch (...) {
        count(&SpirvCacheStats::CompileNanoseconds, Elapsed(compileStart));
        count(&SpirvCacheStats::CompilationFailures);
        throw;
    }
    count(&SpirvCacheStats::CompileNanoseconds, Elapsed(compileStart));
    if (!path.empty()) {
        const auto writeStart = Clock::now();
        count(Store(path, source, stage, words) ? &SpirvCacheStats::Writes : &SpirvCacheStats::WriteFailures);
        count(&SpirvCacheStats::WriteNanoseconds, Elapsed(writeStart));
    }
    return words;
}
}
