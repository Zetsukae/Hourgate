#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Fast::Renderer {

// Programs a pass can do without for a moment. Compiling them inside the frame
// froze the picture for up to two seconds when a place first showed many alpha
// tested shadow casters; here they compile on a few threads and the pass draws
// each one as soon as it is ready.
class BackgroundShaderPrograms {
  public:
    using Job = std::function<std::vector<uint32_t>()>;

    explicit BackgroundShaderPrograms(size_t threads = 3U) : mThreads(threads == 0U ? 1U : threads) {}
    BackgroundShaderPrograms(const BackgroundShaderPrograms&) = delete;
    BackgroundShaderPrograms& operator=(const BackgroundShaderPrograms&) = delete;

    ~BackgroundShaderPrograms() {
        {
            std::lock_guard lock(mMutex);
            mStopping = true;
            mQueue.clear();
        }
        mWake.notify_all();
        for (auto& worker : mWorkers) worker.join();
    }

    // The program of a key: empty while it is being prepared, rethrows the
    // failure of its job. `prepare` makes the job and runs once per key, on
    // the calling thread. Called from the owner's thread only.
    std::optional<std::vector<uint32_t>> Find(uint64_t key, const std::function<Job()>& prepare) {
        auto found = mPrograms.find(key);
        if (found == mPrograms.end()) {
            std::packaged_task<std::vector<uint32_t>()> task(prepare());
            found = mPrograms.emplace(key, task.get_future().share()).first;
            {
                std::lock_guard lock(mMutex);
                mQueue.push_back(std::move(task));
            }
            if (mWorkers.size() < mThreads) mWorkers.emplace_back([this] { Work(); });
            mWake.notify_one();
        }
        if (found->second.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return std::nullopt;
        return found->second.get();
    }

  private:
    void Work() {
        for (;;) {
            std::packaged_task<std::vector<uint32_t>()> task;
            {
                std::unique_lock lock(mMutex);
                mWake.wait(lock, [this] { return mStopping || !mQueue.empty(); });
                if (mStopping) return;
                task = std::move(mQueue.front());
                mQueue.pop_front();
            }
            task();
        }
    }

    size_t mThreads;
    std::unordered_map<uint64_t, std::shared_future<std::vector<uint32_t>>> mPrograms;
    std::mutex mMutex;
    std::condition_variable mWake;
    std::deque<std::packaged_task<std::vector<uint32_t>()>> mQueue;
    bool mStopping = false;
    std::vector<std::thread> mWorkers;
};

} // namespace Fast::Renderer
