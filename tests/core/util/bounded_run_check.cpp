// MG-1027 core.util_run_bounded_* (Qt-free, every preset): the bounded child run of the platform seam
// (mg::platform::runBounded) and its JSON form (mg::runBoundedJson), against the test child mg_test_bounded_child.
// Usage: util_bounded_run_check <case> <child program> <work folder>; cases exit, timeout, json, cap, start_failed,
// args. Prints "bounded_run_check: OK" when every check of the case holds.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/run_json.h"

namespace fs = std::filesystem;
namespace pl = mg::platform;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

std::string kindOf(const pl::BoundedResult& r) { return pl::runKindName(r.kind); }

std::uintmax_t sizeOr0(const fs::path& p) {
    std::error_code ec;
    const auto n = fs::file_size(p, ec);
    return ec ? 0 : n;
}

std::string u8(const fs::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

void caseExit(const std::string& child) {
    pl::BoundedOptions o;
    o.timeoutSeconds = 30;
    const auto r = pl::runBounded(child, {"exit3"}, o);
    check(r.kind == pl::RunKind::Exited, "exit: kind " + kindOf(r) + " (" + r.message + ")");
    check(r.exitCode && *r.exitCode == 3, "exit: code 3");
    check(r.out == "x", "exit: out \"x\", got \"" + r.out + "\"");
    check(!r.truncated, "exit: not truncated");
}

void caseTimeout(const std::string& child, const fs::path& work) {
    const fs::path beat = work / "beat";
    pl::BoundedOptions o;
    o.timeoutSeconds = 5;  // generous against a 120 s child; the grandchild has started well before
    const auto r = pl::runBounded(child, {"tree_sleep", u8(beat)}, o);
    check(r.kind == pl::RunKind::Timeout, "timeout: kind " + kindOf(r) + " (" + r.message + ")");
    check(!r.exitCode.has_value(), "timeout: no exit code");
    // Both beat files grew while the tree ran; neither grows after the run returned (the whole tree was stopped).
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    const fs::path childBeat = work / "beat.child", grandBeat = work / "beat.grand";
    const auto c1 = sizeOr0(childBeat), g1 = sizeOr0(grandBeat);
    check(c1 > 0, "timeout: the child ran (beat.child written)");
    check(g1 > 0, "timeout: the grandchild ran (beat.grand written)");
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    check(sizeOr0(childBeat) == c1, "timeout: the child is gone (beat.child stopped growing)");
    check(sizeOr0(grandBeat) == g1, "timeout: the grandchild is gone (beat.grand stopped growing)");
}

void caseJson(const std::string& child, const fs::path& work) {
    pl::BoundedOptions o;
    o.timeoutSeconds = 30;
    const auto j = mg::runBoundedJson(child, {"badjson"}, o);
    check(j.run.kind == pl::RunKind::Exited, "json: run kind " + kindOf(j.run));
    check(j.run.exitCode && *j.run.exitCode == 0, "json: code 0");
    check(!j.json.ok(), "json: parse fails");
    if (!j.json.ok()) check(j.json.error().code == "json.truncated", "json: code json.truncated, got " + j.json.error().code);
    // A run that did not exit is not parsed: its JSON part carries the run's registry code.
    const auto missing = mg::runBoundedJson(child + "-missing", {}, o);
    check(!missing.json.ok() && missing.json.error().code == "proc.start", "json: start failure gives proc.start");
    pl::BoundedOptions shortRun;
    shortRun.timeoutSeconds = 1;
    const auto slow = mg::runBoundedJson(child, {"beat", u8(work / "slow-beat")}, shortRun);
    check(!slow.json.ok() && slow.json.error().code == "proc.timeout", "json: timeout gives proc.timeout");
    pl::BoundedOptions capped;
    capped.timeoutSeconds = 30;
    capped.maxOut = 2;
    const auto cap = mg::runBoundedJson(child, {"badjson"}, capped);
    check(!cap.json.ok() && cap.json.error().code == "proc.output_cap", "json: output cap gives proc.output_cap");
}

void caseCap(const std::string& child) {
    pl::BoundedOptions o;
    o.timeoutSeconds = 120;
    o.maxErr = std::size_t{1} << 20;
    const auto r = pl::runBounded(child, {"flood_err", "64"}, o);
    check(r.kind == pl::RunKind::OutputCap, "cap: kind " + kindOf(r) + " (" + r.message + ")");
    check(r.err.size() == 1048576, "cap: kept error text is exactly 1 MiB, got " + std::to_string(r.err.size()));
    check(r.err.find_first_not_of('e') == std::string::npos, "cap: kept bytes are the child's");
    check(r.truncated, "cap: truncated");
    check(r.exitCode && *r.exitCode == 0, "cap: exit code reported");
    // A zero limit keeps nothing and reports output_cap only because the child wrote something.
    pl::BoundedOptions zero;
    zero.timeoutSeconds = 30;
    zero.maxOut = 0;
    const auto z = pl::runBounded(child, {"exit3"}, zero);
    check(z.kind == pl::RunKind::OutputCap && z.out.empty() && z.exitCode && *z.exitCode == 3, "cap: zero limit");
    const auto quiet = pl::runBounded(child, {"badjson"}, zero);  // stdout only; stderr empty within its limit
    check(quiet.kind == pl::RunKind::OutputCap, "cap: stdout limit alone gives output_cap");
}

void caseStartFailed(const std::string& child, const fs::path& work) {
    const std::string missing = u8(work / "no-such-program");
    pl::BoundedResult r;
    bool threw = false;
    try {
        r = pl::runBounded(missing, {"a"});
    } catch (...) {
        threw = true;
    }
    check(!threw, "start_failed: no exception");
    check(r.kind == pl::RunKind::StartFailed, "start_failed: kind " + kindOf(r));
    check(r.message.find(missing) != std::string::npos, "start_failed: message names the program: " + r.message);
    check(!r.exitCode.has_value(), "start_failed: no exit code");
    pl::BoundedOptions both;
    both.stdinText = "x";
    both.stdinFile = work / "in.txt";
    const auto b = pl::runBounded(child, {"cat_stdin"}, both);
    check(b.kind == pl::RunKind::StartFailed, "start_failed: both stdin forms refused");
    pl::BoundedOptions noFile;
    noFile.stdinFile = work / "missing-input.txt";
    const auto nf = pl::runBounded(child, {"cat_stdin"}, noFile);
    check(nf.kind == pl::RunKind::StartFailed && nf.message == "cannot open the stdin file",
          "start_failed: missing stdin file: " + nf.message);
}

void caseArgs(const std::string& child, const fs::path& work) {
    pl::BoundedOptions o;
    o.timeoutSeconds = 30;
    const std::vector<std::string> args = {"echo_args", "plain", "with space", "quote\"inside", "back\\slash\\",
                                           "trail\\\\\"q", "", "caf\xC3\xA9 \xE2\x99\xAB", "a&b|c<d>e^f"};
    const auto r = pl::runBounded(child, args, o);
    std::string want;
    for (std::size_t i = 1; i < args.size(); ++i) want += args[i] + "\n";
    check(r.kind == pl::RunKind::Exited && r.out == want, "args: round trip, got \"" + r.out + "\"");

    pl::BoundedOptions text = o;
    text.stdinText = std::string("line one\nline two\n") + std::string(200000, 'z');
    const auto t = pl::runBounded(child, {"cat_stdin"}, text);
    check(t.kind == pl::RunKind::Exited && t.out == *text.stdinText, "args: stdin text");

    const fs::path in = work / "stdin.bin";
    {
        std::ofstream f(in, std::ios::binary);
        f << "from a file\n";
    }
    pl::BoundedOptions file = o;
    file.stdinFile = in;
    const auto f = pl::runBounded(child, {"cat_stdin"}, file);
    check(f.kind == pl::RunKind::Exited && f.out == "from a file\n", "args: stdin file");

    const auto none = pl::runBounded(child, {"cat_stdin"}, o);
    check(none.kind == pl::RunKind::Exited && none.out.empty(), "args: no stdin is empty and closed");

    pl::BoundedOptions env = o;
    env.env = {{"MG_BOUNDED_CHILD_VALUE", "v=1 \xC3\xA9"}};
    const auto e = pl::runBounded(child, {"print_env", "MG_BOUNDED_CHILD_VALUE"}, env);
    check(e.kind == pl::RunKind::Exited && e.out == "v=1 \xC3\xA9", "args: environment addition, got \"" + e.out + "\"");

    pl::BoundedOptions cwd = o;
    cwd.cwd = work;
    const auto c = pl::runBounded(child, {"pwd"}, cwd);
    std::error_code ec;
    const fs::path got(std::u8string(reinterpret_cast<const char8_t*>(c.out.data()), c.out.size()));
    check(c.kind == pl::RunKind::Exited && fs::equivalent(got, work, ec), "args: working folder, got \"" + c.out + "\"");
}

}  // namespace

MG_TEST_MAIN_ARGS(util_bounded_run_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: util_bounded_run_check <case> <child> <work folder>\n");
        return 2;
    }
    const std::string which = argv[1], child = argv[2];
    const std::string workText = argv[3];
    const fs::path work(std::u8string(workText.begin(), workText.end()));
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (which == "exit") caseExit(child);
    else if (which == "timeout") caseTimeout(child, work);
    else if (which == "json") caseJson(child, work);
    else if (which == "cap") caseCap(child);
    else if (which == "start_failed") caseStartFailed(child, work);
    else if (which == "args") caseArgs(child, work);
    else {
        std::fprintf(stderr, "unknown case %s\n", which.c_str());
        return 2;
    }
    if (failures) return 1;
    std::printf("bounded_run_check: OK (%s)\n", which.c_str());
    return 0;
}
