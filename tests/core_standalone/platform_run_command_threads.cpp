// MG-1200 (FR-018) core.platform_run_command_threads: mg::platform::runCommand is safe to call from several threads.
// Four threads start a child at the same moment, each with its own working directory and its own value of
// MG_RC_THREAD_VALUE; each child prints the directory it runs in and the value it sees. The test fails unless every
// child saw its own pair and this process's current directory and environment are unchanged afterwards. Rounds: 5.
// Usage: platform_run_command_threads            (the test)
//        platform_run_command_threads --child    (child mode: prints `cwd=<dir>` and `value=<MG_RC_THREAD_VALUE>`)
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "mg_temp_dir.h"

namespace {

namespace fs = std::filesystem;
namespace platform = mg::platform;

std::string utf8(const fs::path& p) {
    const std::u8string s = p.generic_u8string();
    return std::string(s.begin(), s.end());
}

// The canonical form of a directory, for comparing what the child printed with what it was given.
std::string canon(const std::string& p) {
    std::error_code ec;
    const fs::path c = fs::weakly_canonical(mg::pathFromUtf8(p), ec);
    return ec ? p : utf8(c);
}

std::string lineValue(const std::string& out, const std::string& key) {
    const auto at = out.find(key + "=");
    if (at == std::string::npos) return "(missing)";
    auto end = out.find_first_of("\r\n", at);
    return out.substr(at + key.size() + 1, end == std::string::npos ? std::string::npos : end - at - key.size() - 1);
}

}  // namespace

MG_TEST_MAIN_ARGS(platform_run_command_threads, int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--child") {
        std::error_code ec;
        const auto v = platform::getEnv("MG_RC_THREAD_VALUE");
        std::printf("cwd=%s\nvalue=%s\n", utf8(fs::current_path(ec)).c_str(), v ? v->c_str() : "(unset)");
        return 0;
    }
    const std::string self = argv[0];
    mgtest::ScopedTempDir tmp("mg1200-rc-");
    if (!tmp.ok()) {
        std::printf("FAIL no temporary folder\n");
        return 1;
    }
    std::error_code ec;
    const fs::path parentCwd = fs::current_path(ec);
    platform::unsetEnv("MG_RC_THREAD_VALUE");
    int failures = 0;
    for (int round = 0; round < 5; ++round) {
        constexpr int kThreads = 4;
        std::vector<fs::path> dirs;
        for (int t = 0; t < kThreads; ++t) {
            dirs.push_back(tmp.path() / ("r" + std::to_string(round) + "-dir " + std::to_string(t)));
            fs::create_directories(dirs.back(), ec);
        }
        std::vector<platform::CommandResult> results(kThreads);
        std::atomic<int> ready{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([&, t] {
                platform::CommandOptions o;
                o.workingDirectory = dirs[t];
                o.environment = {{"MG_RC_THREAD_VALUE", "thread-" + std::to_string(t) + " & <x>"}};
                ++ready;
                while (ready.load() < kThreads) std::this_thread::yield();  // start all four at once
                results[t] = platform::runCommand(self, {"platform_run_command_threads", "--child"}, o);
            });
        for (auto& th : threads) th.join();
        for (int t = 0; t < kThreads; ++t) {
            const auto& r = results[t];
            const std::string wantValue = "thread-" + std::to_string(t) + " & <x>";
            const std::string gotCwd = lineValue(r.out, "cwd"), gotValue = lineValue(r.out, "value");
            if (r.exitCode != 0 || canon(gotCwd) != canon(utf8(dirs[t])) || gotValue != wantValue) {
                ++failures;
                std::printf("FAIL round %d thread %d: exit %d, cwd %s (want %s), value %s (want %s)\n", round, t,
                            r.exitCode, gotCwd.c_str(), utf8(dirs[t]).c_str(), gotValue.c_str(), wantValue.c_str());
            }
        }
        if (fs::current_path(ec) != parentCwd) {
            ++failures;
            std::printf("FAIL round %d: this process's current directory changed to %s\n", round,
                        utf8(fs::current_path(ec)).c_str());
        }
        if (platform::getEnv("MG_RC_THREAD_VALUE")) {
            ++failures;
            std::printf("FAIL round %d: MG_RC_THREAD_VALUE leaked into this process\n", round);
        }
    }
    // A missing working directory starts nothing (-1), as before.
    platform::CommandOptions bad;
    bad.workingDirectory = tmp.path() / "no-such-directory";
    if (platform::runCommand(self, {"platform_run_command_threads", "--child"}, bad).exitCode != -1) {
        ++failures;
        std::printf("FAIL a missing working directory did not return -1\n");
    }
    if (failures == 0) std::printf("platform_run_command_threads: OK (5 rounds x 4 threads)\n");
    return failures == 0 ? 0 : 1;
}
