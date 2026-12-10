// MG-1092 US6 (R8F40-PROC): stopping a child that started a grandchild leaves no grandchild (a named process lock the
// grandchild held becomes free), and the product command runner leaves no temporary files behind. Only processes this
// test started are stopped, through the test harness's own child handle (job object / process group).
#include <algorithm>
#include <chrono>
#include <functional>
#include <thread>

#include "midigenesis/core/platform.h"
#include "rel_support.h"
#include "subprocess.h"

namespace mgrel {
namespace {
namespace pf = mg::platform;

std::string selfLauncher(char** argv) {
    std::error_code ec;
    return mg::pathToUtf8(fs::absolute(fs::path(argv[0]), ec));
}

bool waitFor(const std::function<bool()>& cond, double seconds) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (std::chrono::steady_clock::now() < until) {
        if (cond()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return cond();
}
}  // namespace

// spawn_tree <lock name> <dir>: starts the grandchild and waits for it (it never ends by itself).
int spawnTree(int argc, char** argv) {
    if (argc < 4) return 2;
    writeFile(mg::pathFromUtf8(argv[3]) / "child_started", "1");
    const auto r = pf::runCommand(selfLauncher(argv), {"reliability_check", "hold_lock", argv[2], argv[3]});
    return r.exitCode == 0 ? 0 : 6;
}

// hold_lock <lock name> <dir>: takes the named lock, reports it and sleeps (300 s at most).
int holdLock(int argc, char** argv) {
    if (argc < 4) return 2;
    pf::NamedProcessLock lock(argv[2]);
    if (!lock.acquire(false)) return 5;
    writeFile(mg::pathFromUtf8(argv[3]) / "grandchild_locked", "1");
    std::this_thread::sleep_for(std::chrono::seconds(300));
    return 0;
}

void processTree(const std::string& launcher) {
    const fs::path dir = workRoot("process_tree");
    const std::string name = "mg-r8-rel-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007);
    note("lock_name", name);
    {
        pf::NamedProcessLock probe(name);
        if (!probe.acquire(false)) {
            skip("a named process lock cannot be created on this platform/session");
            return;
        }
    }
    double freedAfterMs = -1;
    {
        mgh::RunSpec spec;
        spec.program = launcher;
        spec.args = {"reliability_check", "spawn_tree", name, mg::pathToUtf8(dir)};
        spec.timeoutSeconds = 400.0;
        mgh::Session child(spec);
        expect(child.started(), "child started");
        expect(waitFor([&] { return fs::exists(dir / "grandchild_locked"); }, 60.0), "grandchild took the lock within 60 s");
        {
            pf::NamedProcessLock busy(name);
            expect(!busy.acquire(false), "the lock is held while the grandchild runs");
        }
        (void)child.wait(0.1);  // timeout: the harness stops the child and everything it started
        expect(child.timedOut(), "child stopped on the timeout");
        const auto t0 = std::chrono::steady_clock::now();
        pf::NamedProcessLock after(name);
        const bool freed = waitFor([&] { return after.acquire(false); }, 10.0);
        freedAfterMs = msSince(t0);
        expect(freed, "the grandchild is gone: its lock is free within 10 s of the kill");
    }
    count("lock_freed_after_ms", static_cast<long long>(freedAfterMs));
    std::error_code ec;
    fs::remove(fs::temp_directory_path(ec) / ("midigenesis-" + name + ".lock"), ec);  // POSIX lock file (no data)
    cleanupOnSuccess(dir);
}

void processTemp(const std::string& launcher) {
    std::error_code ec;
    const fs::path temp = fs::temp_directory_path(ec);
    const auto before = listing(temp);
    const int codes[] = {0, 1, 7};
    int nonZero = 0;
    for (int i = 0; i < 20; ++i) {
        pf::CommandOptions o;
        o.stdinText = "input line " + std::to_string(i) + "\n";
        o.captureStderr = false;
        const int code = codes[i % 3];
        const auto r = pf::runCommand(launcher, {"reliability_check", "exit_with", std::to_string(code)}, o);
        expect(r.exitCode == code, "run " + std::to_string(i) + ": exit code " + std::to_string(code) + " (got " + std::to_string(r.exitCode) + ")");
        if (r.exitCode != 0) ++nonZero;
    }
    const auto after = listing(temp);
    count("runs", 20);
    count("non_zero_exits", nonZero);
    count("temp_entries_before", static_cast<long long>(before.size()));
    count("temp_entries_after", static_cast<long long>(after.size()));
    expect(before == after, "the command runner left no temporary files");
    if (before != after)
        for (const auto& n : after)
            if (std::find(before.begin(), before.end(), n) == before.end()) std::cerr << "left: " << n << "\n";
}

}  // namespace mgrel
