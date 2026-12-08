// MG-966 (Round 7 HA) core.r7_harness_helpers: self-test of the product-free helpers in tests/harness/ (US4).
// Usage: mg_core_tests r7_harness_selftest <path of mg_core_tests>
// The stand-in child is r7_harness_child on the same runner. Expected values are hand-written constants (NIST sha256
// vectors, literal JSON texts and child outputs). Ends with `r7_harness_helpers: OK checks=<n>` only on a full pass.
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "report.h"
#include "subprocess.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>

namespace {

namespace fs = std::filesystem;

// The child writes text-mode stdout on Windows (CRLF); content checks compare LF text.
std::string lf(std::string s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') {
            continue;
        }
        out.push_back(s[i]);
    }
    return out;
}

mgh::RunSpec child(const std::string& runner, std::initializer_list<std::string> args) {
    mgh::RunSpec spec;
    spec.program = runner;
    spec.args.push_back("r7_harness_child");
    spec.args.insert(spec.args.end(), args.begin(), args.end());
    spec.timeoutSeconds = 60;
    return spec;
}

bool throwsInvalid(const fs::path& work, const std::string& rel) {
    try {
        mgh::PlantedFolder f(work, "refuse");
        f.add(rel, "x");
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_harness_selftest, int argc, char** argv) {
    mgh::Report r("r7_harness_helpers");
    if (argc < 2) {
        std::printf("FAIL usage: r7_harness_selftest <path of mg_core_tests>\n");
        return 2;
    }
    const std::string runner = argv[1];
    const fs::path work = fs::temp_directory_path() / ("mg_r7_harness_selftest_" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));

    // ---- subprocess: exact capture, arguments with spaces and quotes, exit code, stderr.
    {
        auto res = mgh::run(child(runner, {"args", "plain", "with space", "quote\"inside", "trail\\", ""}));
        r.equal(res.exitCode, 0, "SUB-001");
        r.equal(lf(res.out), std::string("plain\nwith space\nquote\"inside\ntrail\\\n\n"), "SUB-002");
        r.check(!res.timedOut && !res.startFailed && res.starts == 1, "SUB-003", "clean single start");
    }
    {
        auto res = mgh::run(child(runner, {"streams", "7"}));
        r.equal(res.exitCode, 7, "SUB-004");
        r.equal(lf(res.out), std::string("out-line\n"), "SUB-005");
        r.equal(lf(res.err), std::string("err-line\n"), "SUB-006");
    }
    {
        auto spec = child(runner, {"env", "MG_R7_HARNESS_PROBE"});
        spec.env.push_back({"MG_R7_HARNESS_PROBE", "value 42"});
        auto res = mgh::run(spec);
        r.equal(lf(res.out), std::string("env=value 42\n"), "SUB-007");
    }
    {
        auto spec = child(runner, {"cat"});
        spec.stdinText = "line one\nline two\n";
        auto res = mgh::run(spec);
        r.equal(lf(res.out), std::string("line one\nline two\n"), "SUB-008");
    }
    {
        auto spec = child(runner, {"sleep", "30"});
        spec.timeoutSeconds = 1.5;
        const auto t0 = std::chrono::steady_clock::now();
        auto res = mgh::run(spec);
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        r.check(res.timedOut, "SUB-009", "sleeping child reported as timed out");
        r.check(lf(res.out).find("woke") == std::string::npos, "SUB-010", "timed-out child stopped before it woke");
        r.check(secs < 20.0, "SUB-011", "timeout stops the child promptly");
    }
    {
        mgh::RunSpec spec;
        spec.program = (work / "no_such_program_r7.exe").string();
        auto res = mgh::run(spec);
        r.check(res.startFailed, "SUB-012", "missing program reported as start failure");
        r.check(!res.timedOut, "SUB-013", "start failure is not a timeout");
    }

    // ---- interactive session: two round trips with stdin open, closeStdin, exit 0; readLine timeout; destructor.
    {
        mgh::Session s(child(runner, {"echo-lines"}));
        r.check(s.started(), "SES-001", "session started");
        r.check(s.writeLine("alpha"), "SES-002", "first write");
        r.equal(s.readLine(30).value_or("(none)"), std::string("echo:alpha"), "SES-003");
        r.check(s.writeLine("beta"), "SES-004", "second write");
        r.equal(s.readLine(30).value_or("(none)"), std::string("echo:beta"), "SES-005");
        const auto t0 = std::chrono::steady_clock::now();
        r.check(!s.readLine(0.5).has_value(), "SES-006", "readLine times out while the child waits for input");
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        r.check(secs >= 0.4, "SES-007", "readLine waited for its timeout");
        s.closeStdin();
        r.equal(s.wait(30), 0, "SES-008");
        r.check(!s.timedOut(), "SES-009", "clean exit");
        r.equal(lf(s.stdoutRest()), std::string("bye\n"), "SES-010");
    }
    {
        const auto t0 = std::chrono::steady_clock::now();
        {
            mgh::Session s(child(runner, {"sleep", "60"}));
            r.check(s.started(), "SES-011", "long child started");
        }
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        r.check(secs < 20.0, "SES-012", "destructor stops a child left running");
    }
    {
        mgh::Session s(child(runner, {"sleep", "60"}));
        r.equal(s.wait(1.0), -1, "SES-013");
        r.check(s.timedOut(), "SES-014", "wait timeout reported");
    }

    // ---- sha256 (NIST FIPS 180-4 examples) and files.
    r.equal(mgh::sha256Hex(""), std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"),
            "SHA-001");
    r.equal(mgh::sha256Hex("abc"), std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"),
            "SHA-002");
    r.equal(mgh::sha256Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
            std::string("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"), "SHA-003");
    {
        mgh::PlantedFolder f(work, "planted");
        const auto p = f.add("sub/dir/file.txt", "abc");
        r.equal(mgh::sha256File(p), std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"),
                "FIL-001");
        const auto c = f.copy("copy.txt", p);
        r.equal(mgh::readBytes(c), std::string("abc"), "FIL-002");
        r.check(throwsInvalid(work, "../escape.txt"), "FIL-003", "'..' refused");
        r.check(throwsInvalid(work, (work / "abs.txt").string()), "FIL-004", "absolute name refused");
    }

    // ---- canonical JSON.
    {
        const auto a = mgh::parseJson("{\"b\": [1, 2.50, {\"y\": null, \"x\": true}], \"a\": \"s\\u00e9\\n\"}");
        const auto b = mgh::parseJson("{\"a\":\"s\xc3\xa9\\n\",\"b\":[1,2.50,{\"x\":true,\"y\":null}]}");
        r.check(!mgh::firstDifference(a, b).has_value(), "JSN-001", "key order and whitespace ignored");
        r.equal(mgh::canonical(a), std::string("{\"a\":\"s\xc3\xa9\\n\",\"b\":[1,2.50,{\"x\":true,\"y\":null}]}"),
                "JSN-002");
        const auto changed = mgh::parseJson("{\"a\":\"s\xc3\xa9\\n\",\"b\":[1,2.50,{\"x\":false,\"y\":null}]}");
        r.equal(mgh::firstDifference(a, changed).value_or("(equal)"), std::string("/b/2/x: true != false"), "JSN-003");
        const auto spelling = mgh::parseJson("{\"a\":\"s\xc3\xa9\\n\",\"b\":[1,2.5,{\"x\":true,\"y\":null}]}");
        r.equal(mgh::firstDifference(a, spelling).value_or("(equal)"), std::string("/b/1: 2.50 != 2.5"), "JSN-004");
        const auto missing = mgh::parseJson("{\"b\":[1,2.50,{\"x\":true,\"y\":null}]}");
        r.equal(mgh::firstDifference(a, missing).value_or("(equal)"), std::string("/a: \"s\xc3\xa9\\n\" != (missing)"),
                "JSN-005");
        bool threw = false;
        try {
            mgh::parseJson("{\"a\":1,\"a\":2}");
        } catch (const mgh::JsonError&) {
            threw = true;
        }
        r.check(threw, "JSN-006", "duplicate key refused");
        threw = false;
        try {
            mgh::parseJson("[1,]");
        } catch (const mgh::JsonError& e) {
            threw = e.offset() == 3;
        }
        r.check(threw, "JSN-007", "syntax error reported with its offset");
    }

    // ---- OK-line rule: the planted failing report prints its FAIL line, no OK line, and exits non-zero.
    {
        auto res = mgh::run(child(runner, {"planted-fail"}));
        r.check(res.exitCode != 0, "OKL-001", "planted failure exits non-zero");
        r.check(res.out.find(": OK") == std::string::npos, "OKL-002", "planted failure prints no OK line");
        r.check(res.out.find("FAIL PLANT-002: the planted failing check") != std::string::npos, "OKL-003",
                "planted failure names its check");
    }

    std::error_code ec;
    fs::remove_all(work, ec);
    return r.finish();
}
