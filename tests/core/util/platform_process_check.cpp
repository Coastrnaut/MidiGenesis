// MG-1151: the own-PID seam of mg::platform (processStartTime, stopRecordedProcess, BoundedOptions::onStarted), on the
// MG-1027 test child (mg_test_bounded_child). Cases:
//   start_time   a running child has a start time; a finished child's PID has none; onStarted is called once with
//                the PID and start time before the child's output is collected, and before the child runs any of its
//                own code (T023: a child that creates a file at once has not created it while the callback waits)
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

// The start gate: `beat` creates its file as its first step, so the file is absent while the callback holds the child and
// present once the callback has returned. The other options work the same way with a callback set.
void caseGate(const std::string& child, const fs::path& work) {
    const long long whole = sizeof(int);
    check(gatedStartResult(0, 0) == 0, "no start record: started");
    check(gatedStartResult(whole, 2) == 2, "a whole start record: failed with its error number");
    check(gatedStartResult(-1, 0) == kStartUnknown, "a read error is a failed start");
    check(gatedStartResult(whole - 1, 2) == kStartUnknown, "a short start record is a failed start");
    check(gatedStartResult(whole, 0) == kStartUnknown, "a whole record without an error number is a failed start");

    const fs::path file = work / "gate.beat";
    std::atomic<bool> early{false};
    std::atomic<long long> pid{0};
    std::string start;
    BoundedResult beat;
    std::thread t([&] {
        BoundedOptions opt;
        opt.timeoutSeconds = 60;
        opt.onStarted = [&](long long p, const std::string& s) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            early = fs::exists(file);
            start = s;
            pid = p;
        };
        beat = runBounded(child, {"beat", file.string()}, opt);
    });
    for (int i = 0; i < 5000 && (pid == 0 || !fs::exists(file)); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    check(pid > 0 && !early, "the child runs none of its own code before onStarted returns");
    check(fs::exists(file), "the child runs after onStarted has returned");
    if (pid > 0) check(stopRecordedProcess(pid, start) == StopOutcome::stopped, "the start time of the callback still identifies the child");
    t.join();

    BoundedOptions opt;
    opt.timeoutSeconds = 60;
    int calls = 0;
    opt.onStarted = [&calls](long long, const std::string&) { ++calls; };
    opt.stdinText = "in";
    check(runBounded(child, {"cat_stdin"}, opt).out == "in", "standard input with onStarted");
    opt.stdinText.reset();
    opt.cwd = work;
    const BoundedResult pwd = runBounded(child, {"pwd"}, opt);
    std::error_code ec;
    check(fs::equivalent(fs::path(std::u8string(pwd.out.begin(), pwd.out.end())), work, ec), "working folder with onStarted");
    check(calls == 2, "onStarted once per run");
    const BoundedResult missing = runBounded((work / "no-such-program").string(), {}, opt);
    check(missing.kind == RunKind::StartFailed && !missing.exitCode && !missing.message.empty(),
          "a program that does not exist is a failed start with onStarted too");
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
    caseGate(child, work);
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
