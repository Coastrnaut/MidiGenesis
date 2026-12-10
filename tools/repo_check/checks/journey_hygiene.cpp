// journey-record-hygiene (MG-866, port of the former tests/r6/hardening/check_journey_record_hygiene.py; MG-658 R6-251)
// governance.round5_journey_record_hygiene: direct test of MG-641 FR-006 ("Records MUST be deterministic: fixed seeds,
// fixed clocks, no time stamps, random identifiers or absolute paths in the record") and SC-005 ("Regenerating all
// oracles takes one command and reproduces byte-identical files on a second run").
//
//   mg_repo_check journey-record-hygiene --core-tests MG_CORE_TESTS [--ws MIDIGENESIS_WS] [--python EXE] [--qt-bin DIR]
//
// Steps:
//   1. self-test: each of the three patterns (ISO-8601 date-time, absolute path, UUID-shaped id) and a byte mismatch
//      between two regenerations are detected on synthetic records;
//   2. scan every committed oracle under tests/fixtures/round5_journeys/oracles;
//   3. regenerate the oracles twice into empty scratch folders (the five in-process journeys through
//      `mg_core_tests round5_journeys_check`; the process journey through the MG-869c harness
//      program `mg_core_tests round5_cli_journey` (converted from the Python harness by MG-968), when --ws is given;
//      --python is still accepted and ignored);
//   4. every file of run 1 is byte-identical to the same file of run 2 and to the committed oracle (the committed file
//      is compared with line endings normalised to LF, because a Windows checkout may convert them);
//   5. scan the regenerated files as in step 2.
// mg_repo_check starts no process: the regenerations run through the job driver of batch R6-277
// (tests/repo_check/drivers/r6-277-jobs.cmake); the Qt bin folder reaches the process journey through the PATH
// prepend of its CTest registration (--qt-bin is accepted for the same command line). Offline: labelled scripted mock
// providers only.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "checks/doc_jobs.h"
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;
using Files = std::map<string, string>;  // file name -> bytes (sorted like Python's sorted())

constexpr const char* kProcessOracle = "cli_album_process.json";

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isHex(char c) { return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

// \d{4}-\d{2}-\d{2}[T ]\d{2}:\d{2} (leftmost match; ASCII digits)
std::optional<string> matchIso(const string& t) {
    static const string shape = "dddd-dd-ddXdd:dd";
    for (std::size_t i = 0; i + shape.size() <= t.size(); ++i) {
        bool ok = true;
        for (std::size_t k = 0; ok && k < shape.size(); ++k) {
            const char c = t[i + k];
            ok = shape[k] == 'd' ? isDigit(c) : shape[k] == 'X' ? (c == 'T' || c == ' ') : c == shape[k];
        }
        if (ok) return t.substr(i, shape.size());
    }
    return std::nullopt;
}

// One letter of (?i:users): Python's IGNORECASE on str also folds U+017F (long s, UTF-8 C5 BF) to 's'.
std::size_t foldLetter(const string& t, std::size_t i, char lower) {
    if (i >= t.size()) return 0;
    const char c = t[i];
    if (c == lower || c == static_cast<char>(lower - 'a' + 'A')) return 1;
    if (lower == 's' && i + 1 < t.size() && static_cast<unsigned char>(c) == 0xC5 && static_cast<unsigned char>(t[i + 1]) == 0xBF)
        return 2;
    return 0;
}

// (?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?i:users)[\\/]|/home/ (leftmost match, alternatives in order at each position)
std::optional<string> matchAbsPath(const string& t) {
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (i + 2 < t.size() && isAlpha(t[i]) && t[i + 1] == ':' && (t[i + 2] == '\\' || t[i + 2] == '/') &&
            (i == 0 || !(isAlpha(t[i - 1]) || isDigit(t[i - 1]))))
            return t.substr(i, 3);
        std::size_t j = i;
        bool ok = true;
        for (char l : string("users")) {
            const std::size_t n = foldLetter(t, j, l);
            if (!n) {
                ok = false;
                break;
            }
            j += n;
        }
        if (ok && j < t.size() && (t[j] == '\\' || t[j] == '/')) return t.substr(i, j + 1 - i);
        if (t.compare(i, 6, "/home/") == 0) return string("/home/");
    }
    return std::nullopt;
}

// [0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12} (leftmost match)
std::optional<string> matchUuid(const string& t) {
    static const vector<std::size_t> groups = {8, 4, 4, 4, 12};
    for (std::size_t i = 0; i + 36 <= t.size(); ++i) {
        std::size_t p = i;
        bool ok = true;
        for (std::size_t g = 0; ok && g < groups.size(); ++g) {
            if (g) ok = t[p++] == '-';
            for (std::size_t k = 0; ok && k < groups[g]; ++k) ok = isHex(t[p++]);
        }
        if (ok) return t.substr(i, 36);
    }
    return std::nullopt;
}

// Hygiene findings of one record: 'HYGIENE <name>: <pattern> <match>'.
vector<string> scan(const string& name, const string& text) {
    vector<string> out;
    const std::pair<const char*, std::optional<string>> hits[] = {
        {"iso8601 time stamp", matchIso(text)}, {"absolute path", matchAbsPath(text)}, {"uuid-shaped id", matchUuid(text)}};
    for (const auto& [label, m] : hits)
        if (m) out.push_back("HYGIENE " + name + ": " + label + " " + py::reprString(*m));
    return out;
}

vector<string> names(const Files& f) {
    vector<string> out;
    for (const auto& [k, v] : f) out.push_back(k);
    return out;
}

// Regeneration findings: files of run a and run b must be byte-identical and equal the committed oracles.
vector<string> compareRuns(const Files& a, const Files& b, const Files& committed) {
    vector<string> out;
    if (names(a) != names(b)) out.push_back("REGEN file sets differ: " + py::reprList(names(a)) + " vs " + py::reprList(names(b)));
    for (const auto& [name, bytes] : a) {
        const auto ib = b.find(name);
        if (ib == b.end()) continue;
        const auto ic = committed.find(name);
        if (bytes != ib->second) out.push_back("REGEN " + name + ": run 1 and run 2 differ");
        else if (ic != committed.end() && docjobs::replaceAll(ic->second, "\r\n", "\n") != bytes)
            out.push_back("REGEN " + name + ": regenerated file differs from the committed oracle");
        else if (ic == committed.end()) out.push_back("REGEN " + name + ": no committed oracle");
    }
    return out;
}

const string kClean =
    R"({"journey":"x","mock":true,"steps":[{"obs":{"sha256":"65813a07839804b1ba5266c973e25a5941e27ad57a8b1ecff82df65ee2c5a1af"}}]})";

struct SelfTestResult {
    int detected = 0;  // -1: a clean record or a CRLF-only difference was flagged
    vector<string> lines;
};

SelfTestResult selfTestClasses() {
    SelfTestResult r;
    const std::pair<string, string> planted[] = {
        {"iso8601 time stamp", docjobs::replaceAll(kClean, R"("x")", R"("x","at":"2026-12-04T14:00:00Z")")},
        {"absolute path", docjobs::replaceAll(kClean, R"("x")", R"("C:\\Users\\someone\\song.mgl")")},
        {"uuid-shaped id", docjobs::replaceAll(kClean, R"("x")", R"("123e4567-e89b-12d3-a456-426614174000")")},
    };
    const auto clean = scan("clean", kClean);
    if (!clean.empty()) {
        r.lines.push_back("SELFTEST clean record flagged: " + py::reprList(clean));
        r.detected = -1;
        return r;
    }
    for (const auto& [label, text] : planted) {
        bool hit = false;
        for (const auto& f : scan("planted", text)) hit = hit || f.find(label) != string::npos;
        if (hit) ++r.detected;
        else r.lines.push_back("SELFTEST " + label + " not detected");
    }
    if (!compareRuns({{"a.json", "1"}}, {{"a.json", "2"}}, {{"a.json", "1"}}).empty()) ++r.detected;
    else r.lines.push_back("SELFTEST byte mismatch between runs not detected");
    if (!compareRuns({{"a.json", "1\n"}}, {{"a.json", "1\n"}}, {{"a.json", "1\r\n"}}).empty()) {
        r.lines.push_back("SELFTEST CRLF-only difference with the committed oracle flagged");
        r.detected = -1;
    }
    return r;
}

Files readJsonFiles(const fs::path& dir) {
    Files out;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file(ec)) continue;
        const string name = utf8(e.path().filename());
        if (pySuffix(name) != ".json") continue;
        out[name] = docjobs::readBytes(e.path());
    }
    return out;
}

void usage() {
    std::cout << "usage: mg_repo_check journey-record-hygiene --core-tests MG_CORE_TESTS [--ws MIDIGENESIS_WS] "
                 "[--python EXE] [--qt-bin DIR]\n";
}

string tail(const string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }

int run(const Context& ctx) {
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    string coreTests, ws, python, qtBin;
    for (std::size_t i = 0; i < args.size();) {
        if (i + 1 < args.size() && (args[i] == "--core-tests" || args[i] == "--ws" || args[i] == "--python" || args[i] == "--qt-bin")) {
            (args[i] == "--core-tests" ? coreTests : args[i] == "--ws" ? ws : args[i] == "--python" ? python : qtBin) = args[i + 1];
            i += 2;
        } else {
            usage();
            return kExitError;
        }
    }
    if (coreTests.empty()) {
        usage();
        return kExitError;
    }
    (void)python;  // accepted for old command lines; the process journey no longer needs Python (MG-968)
    const bool process = !ws.empty();
    const auto st = selfTestClasses();
    if (st.detected != 4) {
        if (jobs.pending()) return jobs.flush();
        for (const auto& l : st.lines) std::cout << l << "\n";
        std::cout << "round5 journey record hygiene: FAIL self-test detected " << std::max(st.detected, 0) << " of 4 defect classes\n";
        return kExitDefects;
    }
    if (!jobs.enabled()) {
        std::cout << "journey-record-hygiene: program runs need the CMake driver (--work)\n";
        return kExitError;
    }
    const fs::path fixtures = ctx.root / "tests" / "fixtures" / "round5_journeys";
    const Files committed = readJsonFiles(fixtures / "oracles");
    vector<string> findings;
    for (const auto& [name, data] : committed) {
        const auto f = scan("oracles/" + name, data);
        findings.insert(findings.end(), f.begin(), f.end());
    }
    // Queue both regenerations (in-process, then process journey, per run) in one round.
    struct Step {
        string id;
        string what;
    };
    vector<std::pair<fs::path, vector<Step>>> runs;
    for (const char* runName : {"run1", "run2"}) {
        const fs::path out = jobs.scratch(runName);
        const fs::path work = jobs.work() / "scratch" / (string(runName) + "-work");
        vector<Step> steps;
        const string coreId = string(runName) + "-in-process";
        jobs.get(coreId, jobs.work(), {coreTests, "round5_journeys_check", utf8(fixtures), "--write-oracles", utf8(out)}, 300);
        steps.push_back({coreId, "in-process journeys"});
        if (process) {
            const string procId = string(runName) + "-process";
            jobs.get(procId, jobs.work(),
                     {coreTests, "round5_cli_journey", ws, utf8(fixtures), utf8(work), "--write-oracles", utf8(out)}, 300);
            steps.push_back({procId, "process journey"});
        }
        runs.emplace_back(out, steps);
    }
    if (jobs.pending()) return jobs.flush();
    vector<Files> regenerated;
    for (const auto& [out, steps] : runs) {
        for (const auto& s : steps) {
            const auto r = jobs.get(s.id, jobs.work(), {});
            if (r && r->exit == 0) continue;
            if (r) std::cout << tail(r->out, 2000) << " " << tail(r->err, 2000) << "\n";
            std::cout << "REGEN " << s.what << " failed (exit " << (r && r->exit >= 0 ? std::to_string(r->exit) : r ? r->rcText : string("?"))
                      << ")\n";
            return kExitDefects;
        }
        regenerated.push_back(readJsonFiles(out));
    }
    const Files& run1 = regenerated[0];
    const Files& run2 = regenerated[1];
    Files expected = committed;
    if (!process) expected.erase(kProcessOracle);
    if (names(run1) != names(expected))
        findings.push_back("REGEN regenerated " + py::reprList(names(run1)) + ", expected " + py::reprList(names(expected)));
    const auto cmp = compareRuns(run1, run2, committed);
    findings.insert(findings.end(), cmp.begin(), cmp.end());
    for (const auto& [name, data] : run1) {
        const auto f = scan("regenerated/" + name, data);
        findings.insert(findings.end(), f.begin(), f.end());
    }
    for (const auto& f : findings) std::cout << f << "\n";
    if (!findings.empty()) {
        std::cout << "round5 journey record hygiene: FAIL findings=" << findings.size() << "\n";
        return kExitDefects;
    }
    std::cout << "round5 journey record hygiene: OK oracles=" << committed.size() << " regenerated=" << run1.size()
              << " runs=2 selftest=4 ("
              << (process ? "process journey regenerated" : "process journey skipped (no midigenesis_ws)")
              << "; MG-641 FR-006, SC-005)\n";
    return kExitOk;
}

// Self-test: the four defect classes of the former script's self-test, the clean record and the CRLF-only difference.
void selfTest(Cases& c, const Context&) {
    const auto st = selfTestClasses();
    for (const auto& l : st.lines) std::cout << l << "\n";
    c.expect("four defect classes", st.detected == 4, "the self-test detected " + std::to_string(st.detected) + " of 4");
    c.expect("clean record", scan("clean", kClean).empty(), "the clean record was flagged");
    c.expect("lookbehind", !matchAbsPath("abC:/x") && matchAbsPath("(C:/x)") == std::optional<string>("C:/"),
             "drive letter lookbehind");
    c.expect("users folder", matchAbsPath("x/USERS\\y") == std::optional<string>("USERS\\") && !matchAbsPath("users-x"),
             "users folder pattern");
    c.expect("crlf", compareRuns({{"a.json", "1\n"}}, {{"a.json", "1\n"}}, {{"a.json", "1\r\n"}}).empty(),
             "a CRLF-only difference was flagged");
}

}  // namespace

MG_REPO_CHECK(journey_record_hygiene, "journey-record-hygiene",
              "MG-658: Round 5 journey records hold no time stamp, absolute path or UUID; two regenerations are identical",
              run, selfTest);

}  // namespace mg::repo_check
