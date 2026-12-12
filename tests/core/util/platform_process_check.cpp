// MG-1151: the own-PID seam of mg::platform (processStartTime, stopRecordedProcess, BoundedOptions::onStarted), on the
// MG-1027 test child (mg_test_bounded_child). Cases:
//   start_time   a running child has a start time; a finished child's PID has none; onStarted is called once with
//                the PID and start time before the child's output is collected
//   stop         a wrong start time gives pid_reused and leaves the process alive; the matching one stops it and
//                leaves a second child of the same program (the decoy) alive; a stopped PID gives not_alive
#include "mg_test_main.h"

#include "midigenesis/core/platform.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

namespace fs = std::filesystem;
using namespace mg::platform;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", what);
    }
}

struct Started {
    std::atomic<long long> pid{0};
    std::string start;
    std::atomic<int> calls{0};
};

// Runs `beat <file>` (about 120 s unless stopped) in a thread and waits until onStarted has fired.
std::thread startBeat(const std::string& child, const fs::path& file, Started& s, BoundedResult& result) {
    std::thread t([&child, file, &s, &result] {
        BoundedOptions opt;
        opt.timeoutSeconds = 60;
        opt.onStarted = [&s](long long pid, const std::string& start) {
            s.start = start;
            ++s.calls;
            s.pid = pid;
        };
        result = runBounded(child, {"beat", file.string()}, opt);
    });
    for (int i = 0; i < 500 && s.pid == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return t;
}

void caseStartTime(const std::string& child, const fs::path& work) {
    Started s;
    BoundedResult result;
    std::thread t = startBeat(child, work / "a.beat", s, result);
    check(s.pid > 0 && !s.start.empty() && s.calls == 1, "onStarted called once with a PID and a start time");
    const auto live = processStartTime(s.pid);
    check(live && *live == s.start, "a running child's start time equals the one given to onStarted");
    check(stopRecordedProcess(s.pid, s.start) == StopOutcome::stopped, "stop the running child");
    t.join();
    check(!processStartTime(s.pid), "a finished child's PID has no start time");

    // onStarted fires before the output is collected and is not called when the option is empty.
    int calls = 0;
    BoundedOptions opt;
    opt.onStarted = [&calls](long long, const std::string&) { ++calls; };
    const BoundedResult r = runBounded(child, {"echo_args", "x"}, opt);
    check(calls == 1 && r.out == "x\n", "onStarted once for a short child, output unchanged");
    const BoundedResult plain = runBounded(child, {"echo_args", "x"});
    check(plain.out == r.out && plain.exitCode == r.exitCode, "an empty onStarted leaves runBounded unchanged");
}

void caseStop(const std::string& child, const fs::path& work) {
    Started a, decoy;
    BoundedResult ra, rd;
    std::thread ta = startBeat(child, work / "a.beat", a, ra);
    std::thread td = startBeat(child, work / "decoy.beat", decoy, rd);
    check(a.pid > 0 && decoy.pid > 0 && a.pid != decoy.pid, "two children started");
    check(stopRecordedProcess(a.pid, a.start + "1") == StopOutcome::pid_reused, "wrong start time gives pid_reused");
    check(processStartTime(a.pid).has_value(), "pid_reused leaves the process alive");
    check(stopRecordedProcess(a.pid, a.start) == StopOutcome::stopped, "matching start time stops the child");
    ta.join();
    check(processStartTime(decoy.pid).has_value(), "the decoy of the same program is still alive");
    check(stopRecordedProcess(a.pid, a.start) == StopOutcome::not_alive, "a stopped PID gives not_alive");
    check(std::string(stopOutcomeName(StopOutcome::pid_reused)) == "pid_reused", "outcome names");
    check(stopRecordedProcess(decoy.pid, decoy.start) == StopOutcome::stopped, "stop the decoy at the end");
    td.join();
}

}  // namespace

MG_TEST_MAIN_ARGS(util_platform_process_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: util_platform_process_check <case> <child> <work folder>\n");
        return 2;
    }
    const std::string which = argv[1], child = argv[2];
    const fs::path work(argv[3]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (which == "start_time") caseStartTime(child, work);
    else if (which == "stop") caseStop(child, work);
    else {
        std::fprintf(stderr, "unknown case %s\n", which.c_str());
        return 2;
    }
    if (failures) return 1;
    std::printf("platform_process_check: OK\n");
    return 0;
}
