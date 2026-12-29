#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace Fast::Extension {

// Below this many items a grass placement step runs on the calling thread.
inline constexpr uint64_t kGrassParallelWorkItems = 65536U;

[[nodiscard]] inline size_t GrassParallelWorkerCount(uint64_t items) {
    if (items < kGrassParallelWorkItems) return 1U;
    const unsigned hardware = std::thread::hardware_concurrency();
    return std::clamp<size_t>(hardware == 0U ? 1U : hardware, 1U, 16U);
}

// Runs function(worker) for every worker in [0, count): the calling thread is
// worker 0. A worker that cannot get a thread runs on the calling thread. The
// first exception is rethrown after every worker has finished.
template <typename Function>
void RunGrassParallelWork(size_t count, Function&& function) {
    if (count <= 1U) {
        if (count == 1U) function(size_t{0});
        return;
    }
    std::exception_ptr failure;
    std::mutex failureMutex;
    const auto run = [&](size_t worker) {
        try {
            function(worker);
        } catch (...) {
            std::scoped_lock lock(failureMutex);
            if (!failure) failure = std::current_exception();
        }
    };
    std::vector<std::thread> threads;
    threads.reserve(count - 1U);
    for (size_t worker = 1U; worker < count; ++worker) {
        try {
            threads.emplace_back(run, worker);
        } catch (...) {
            run(worker);
        }
    }
    run(0U);
    for (auto& thread : threads) thread.join();
    if (failure) std::rethrow_exception(failure);
}

// Runs function(task) for every task in [0, tasks) on up to `workers` threads,
// each taking the next task when it finishes one.
template <typename Function>
void RunGrassParallelTasks(size_t workers, size_t tasks, Function&& function) {
    std::atomic<size_t> next{0U};
    RunGrassParallelWork(std::min(workers, tasks), [&](size_t) {
        for (size_t task = next.fetch_add(1U); task < tasks; task = next.fetch_add(1U)) function(task);
    });
}

// A placement holds millions of plain records. resize() leaves new ones
// unwritten, so the thread that fills a record is the first to touch it; the
// caller writes every element it added.
template <typename Value> struct GrassBulkAllocator {
    static_assert(std::is_trivially_copyable_v<Value> && std::is_trivially_destructible_v<Value>);
    using value_type = Value;
    GrassBulkAllocator() = default;
    template <typename Other> GrassBulkAllocator(const GrassBulkAllocator<Other>&) noexcept {}
    [[nodiscard]] Value* allocate(size_t count) { return std::allocator<Value>{}.allocate(count); }
    void deallocate(Value* values, size_t count) noexcept { std::allocator<Value>{}.deallocate(values, count); }
    template <typename Element> void construct(Element*) noexcept {}
    template <typename Element, typename First, typename... Rest>
    void construct(Element* element, First&& first, Rest&&... rest) {
        std::construct_at(element, std::forward<First>(first), std::forward<Rest>(rest)...);
    }
    template <typename Other> bool operator==(const GrassBulkAllocator<Other>&) const noexcept { return true; }
};
template <typename Value> using GrassBulkVector = std::vector<Value, GrassBulkAllocator<Value>>;

} // namespace Fast::Extension
