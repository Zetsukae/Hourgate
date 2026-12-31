#include "fast/renderer3ds/pica_preparation_queue.h"

#include <future>
#include <iostream>
#include <string>

// What a character needs goes before the scenery that already waits.
int main() {
    using namespace Fast::Renderer3ds;
    PicaPreparationQueue queue(1U);
    std::promise<void> started, release;
    std::string order;
    const auto first = queue.Submit([&] { started.set_value(); release.get_future().wait(); });
    started.get_future().wait();
    const auto add = [&](char name, bool urgent) { return queue.Submit([&order, name] { order += name; }, urgent); };
    const auto a = add('a', false);
    const auto b = add('b', false);
    const auto c = add('c', true);
    queue.Promote(*b);
    queue.Promote(*c); // already urgent: keeps its place
    const auto soon = [] { return std::chrono::steady_clock::now() + std::chrono::milliseconds(20); };
    if (queue.CompleteBefore(*c, soon())) {
        std::cerr << "a wait behind a busy worker did not end\n";
        release.set_value();
        return 1;
    }
    release.set_value();
    if (!queue.CompleteBefore(*b, std::chrono::steady_clock::now() + std::chrono::seconds(10))) {
        std::cerr << "a finished task was not seen\n";
        return 1;
    }
    for (const auto& task : {a, b, c}) while (!task->Done()) std::this_thread::yield();
    if (order != "bca") {
        std::cerr << "wrong order: " << order << '\n';
        return 1;
    }
    return 0;
}
