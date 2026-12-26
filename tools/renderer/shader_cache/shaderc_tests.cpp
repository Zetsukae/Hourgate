#include "fast/renderer/background_shader_programs.h"
#include "fast/renderer/shaderc_compiler.h"
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace Fast::Renderer;
int main() {
    const auto directory = std::filesystem::temp_directory_path() /
        ("triaevum-shaderc-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!std::filesystem::create_directory(directory)) return 1;
    int result = 0;
    try {
        const auto& contract = ShadercCompilerContract();
        if (contract.empty()) throw std::runtime_error("compiler identity unavailable");
        SpirvCache cache;
        cache.Configure(directory, contract);
        const std::string source = "#version 450\nlayout(location=0) out vec4 color; void main(){color=vec4(0.5);}";
        const auto compile = [&] { return CompileShadercSpirv(source, SpirvStage::Fragment, "cache-test.frag"); };
        const auto expected = compile();
        if (cache.Resolve(source, SpirvStage::Fragment, compile) != expected)
            throw std::runtime_error("cold compiler output changed");
        cache.Configure(directory, contract);
        const auto actual = cache.Resolve(source, SpirvStage::Fragment, []() -> std::vector<uint32_t> {
            throw std::runtime_error("warm cache unexpectedly compiled");
        });
        if (actual != expected || cache.Stats().Hits != 1 || cache.Stats().Compilations != 0)
            throw std::runtime_error("warm compiler output changed");
        // A pass that can wait for its program gets the same words from a
        // background job, made once, even when the compiler object is gone.
        BackgroundShaderPrograms background(2);
        int prepared = 0;
        const auto await = [&](uint64_t key, const std::function<BackgroundShaderPrograms::Job()>& prepare) {
            for (;;) {
                if (auto words = background.Find(key, prepare)) return *words;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        };
        const auto deferred = [&]() -> BackgroundShaderPrograms::Job {
            ++prepared;
            CachedPassShaderCompiler passes;
            passes.Configure(directory);
            return passes.Defer(source, SpirvStage::Fragment, "background-test.frag");
        };
        CachedPassShaderCompiler direct;
        direct.Configure(directory);
        const auto words = direct.Resolve(source, SpirvStage::Fragment, "background-test.frag");
        if (await(1, deferred) != words || await(1, deferred) != words || prepared != 1)
            throw std::runtime_error("background program differs from the direct one");
        for (int attempt = 0; attempt < 2; ++attempt) {
            bool failed = false;
            try {
                await(2, [] { return []() -> std::vector<uint32_t> { throw std::runtime_error("expected"); }; });
            } catch (const std::runtime_error&) { failed = true; }
            if (!failed) throw std::runtime_error("background failure was swallowed");
        }
        std::cout << "Real shaderc cold/warm parity: " << expected.size() << " words; " << contract << '\n';
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; result = 1; }
    std::filesystem::remove_all(directory);
    return result;
}
