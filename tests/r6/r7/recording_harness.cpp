// MG-1083c4 (Round 8, family D): research.r7_recording_step (MG-909, equivalence-checklist row O10) converted from
// tests/r6/r7/test_recording_step.py to a C++ program (same name, label, timeout, environment and pass line).
//
// (a) A planted root (the shared port of tests/r6/runner/plant.py, tests/harness/plant_root.h) whose E93 analysis is
//     tests/r6/r7/planted_e93.py, dry run through the repository's run_experiment.py with the dev binaries, seed 7 and a
//     fixed clock: recorded files = studio calls = listing lines, each file hashes to its attempt line's envelope_sha256,
//     the manifest's recorded block matches, and the analysis read every recorded file back (RS-001..RS-018).
// (b)+(c) The five recorded-input refusals and the two call-log cases call run_experiment.py functions in-process, so
//     they stay Python: the residual tests/r6/r7/test_recording_step.py --run <run folder> on the same planted run
//     (RS-019 here, RR-nnn there; census pending MG-1084, retired with run_experiment.py).
// (d) The E35 development dry run, this commit against the pinned baseline runner (before MG-909) through
//     `mg_evidence equiv run`: verdict identical (or the one chore C37 addition, result.json secondary.cells, with every
//     other field identical) and equal `call` lines in both attempt logs (RS-020..RS-024).
// Expected values are hand-written here or are the run's own files. Dev, synthetic and planted inputs only; never
// --bin-root, never registered mode, never the sealed evaluation folder. Assertion map:
// specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/test_recording_step.assertion-map.md
//
//   mg_core_tests r7_recording_harness --midigenesis EXE --studio-core EXE --evidence EXE --python EXE --git EXE
//       --repo DIR
#include "files.h"
#include "json_canon.h"
#include "plant_root.h"
#include "subprocess.h"

#include "mg_test_main.h"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;
using Kind = mgh::JsonValue::Kind;

namespace {

const char* const kBaseline = "3b357b5b33b52809d97ad59ada783eecf16258c0";  // main merged last before the MG-909 runner edit
const char* const kClock = "2000-01-01T00:00:00+00:00";
const char* const kIndex = "recorded/index.jsonl";  // run_experiment.RECORDED_INDEX (hand-written)

struct Args {
    std::string midigenesis, studio, evidence;
    fs::path python, git, repo;
};
Args A;

int gCount = 0;
int gFailed = 0;

bool expect(bool cond, const char* id, const std::string& what) {
    ++gCount;
    if (!cond) {
        ++gFailed;
        std::cout << "FAIL " << id << ": " << what << std::endl;
    }
    return cond;
}

const JsonValue* member(const JsonValue* v, const std::string& k) { return v ? v->find(k) : nullptr; }
std::string canon(const JsonValue* v) { return v ? mgh::canonical(*v) : std::string("<absent>"); }
bool same(const JsonValue* a, const JsonValue* b) { return a && b && mgh::canonical(*a) == mgh::canonical(*b); }
bool isStr(const JsonValue* v, const std::string& s) { return v && v->kind == Kind::String && v->text == s; }
double num(const JsonValue* v) { return v && v->kind == Kind::Number ? std::stod(v->text) : std::nan(""); }
bool numIs(const JsonValue* v, double d) { return v && v->kind == Kind::Number && std::stod(v->text) == d; }
std::string str(const JsonValue* v) { return v && v->kind == Kind::String ? v->text : canon(v); }

JsonValue readJson(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return JsonValue{};
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return JsonValue{};
    }
}

// One JSON document per non-blank line (test_recording_step.lines).
std::vector<JsonValue> lines(const fs::path& p) {
    std::vector<JsonValue> out;
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return out;
    std::istringstream in(mgh::readBytes(p));
    std::string line;
    while (std::getline(in, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        out.push_back(mgh::parseJson(line));
    }
    return out;
}

std::vector<JsonValue> kind(const std::vector<JsonValue>& rows, const std::string& k) {
    std::vector<JsonValue> out;
    for (const auto& r : rows)
        if (isStr(r.find("kind"), k)) out.push_back(r);
    return out;
}

std::string tail(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }

void copyTree(const fs::path& from, const fs::path& to) {
    fs::create_directories(to);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
}

// (a) the planted dry run; returns the kept run folder (empty when the run did not complete).
fs::path plantedRun(const fs::path& tmp) {
    mgh::plant::Env env;
    env.repo = A.repo;
    env.python = A.python;
    env.git = A.git;
    env.midigenesis = A.midigenesis;
    env.studio = A.studio;
    mgh::plant::PlantOpts o;
    o.bins = true;
    mgh::plant::Planted pl(env, o);
    fs::copy_file(A.repo / "tests/r6/r7/planted_e93.py", pl.root / "scripts/experiments/e93/analysis.py",
                  fs::copy_options::overwrite_existing);
    const auto fz = pl.python({(A.repo / "scripts/experiments/freeze.py").string(), "--write", "--root", pl.root.string()});
    expect(fz.exitCode == 0, "RS-001", "planted re-freeze: " + fz.out + fz.err);
    const fs::path out = tmp / "planted";
    const auto r = pl.run({"E93", "--dry-run", "--dev-bin", fs::path(A.studio).parent_path().string(), "--seeds", "7",
                           "--clock", kClock, "--out", out.string()});
    expect(r.exitCode == 0, "RS-002",
           "planted dry run exit " + std::to_string(r.exitCode) + ": " + tail(r.out, 300) + " " + tail(r.err, 600));
    const fs::path keep = tmp / "planted-run";
    std::error_code ec;
    if (fs::is_directory(out, ec)) copyTree(out, keep);
    return keep;
}

bool absoluteArg(const std::string& a) {
    const std::string mid = a.size() > 1 ? a.substr(1, 2) : std::string();
    return mid.find(':') != std::string::npos || (!a.empty() && a[0] == '/');
}

void checkPlanted(const fs::path& run) {
    const JsonValue man = readJson(run / "manifest.json");
    const JsonValue res = readJson(run / "result.json");
    const auto attempts = lines(run / "attempts.jsonl");
    const auto calls = kind(attempts, "call");
    const auto listing = lines(run / kIndex);
    std::vector<std::string> files;
    std::error_code ec;
    if (fs::is_directory(run / "recorded", ec))
        for (const auto& e : fs::directory_iterator(run / "recorded")) {
            const std::string n = e.path().filename().string();
            if (n.rfind("call-", 0) == 0 && e.path().extension() == ".json") files.push_back(n);
        }
    const JsonValue* sc = man.find("studio_calls");
    const double n = static_cast<double>(listing.size());
    expect(numIs(sc, static_cast<double>(calls.size())) && num(sc) == n && n == static_cast<double>(files.size()) && n >= 4,
           "RS-003", "calls " + std::to_string(calls.size()) + ", studio_calls " + canon(sc) + ", listing " +
                         std::to_string(listing.size()) + ", files " + std::to_string(files.size()));
    const JsonValue* blockp = man.find("recorded_inputs");
    const JsonValue block = blockp && blockp->kind == Kind::Object ? *blockp : JsonValue{Kind::Object};
    expect(numIs(block.find("count"), n) && isStr(block.find("index"), kIndex), "RS-004",
           "manifest recorded block " + mgh::canonical(block));
    std::string indexBytes;
    if (fs::is_regular_file(run / kIndex, ec)) indexBytes = mgh::readBytes(run / kIndex);
    expect(isStr(block.find("index_sha256"), mgh::sha256Hex(indexBytes)), "RS-005", "manifest index_sha256");
    bool extra = man.find("recorded_sha256") != nullptr;
    for (const auto& [k, v] : block.members) {
        (void)v;
        if (k != "index_sha256" && k.size() >= 7 && k.compare(k.size() - 7, 7, "_sha256") == 0) extra = true;
    }
    expect(!extra, "RS-006", "no new top-level _sha256 identity field");
    for (std::size_t i = 0; i < calls.size() && i < listing.size(); ++i) {
        const JsonValue& call = calls[i];
        const JsonValue& line = listing[i];
        const std::string c = std::to_string(i + 1);
        char want[32];
        std::snprintf(want, sizeof want, "recorded/call-%04zu.json", i + 1);
        const std::string path = str(line.find("path"));
        std::string data;
        if (fs::is_regular_file(run / path, ec)) data = mgh::readBytes(run / path);
        expect(path == want && numIs(line.find("call"), static_cast<double>(i + 1)), "RS-007", "call " + c + ": path " + path);
        expect(same(line.find("seq"), call.find("seq")), "RS-008",
               "call " + c + ": seq " + canon(line.find("seq")) + " attempt " + canon(call.find("seq")));
        expect(same(line.find("run_id"), block.find("run_id")), "RS-009", "call " + c + ": run id");
        expect(isStr(line.find("sha256"), mgh::sha256Hex(data)), "RS-010", "call " + c + ": listing sha256");
        const JsonValue* env = call.find("envelope_sha256");
        expect(data.empty() ? (env && env->kind == Kind::Null) : same(env, line.find("sha256")), "RS-011",
               "call " + c + ": attempt envelope_sha256");
        JsonValue argv{Kind::Array};
        if (const JsonValue* p = call.find("program")) argv.items.push_back(*p);
        argv.items.push_back(mgh::plant::jstr("studio"));
        if (const JsonValue* as = call.find("args"); as && as->kind == Kind::Array)
            for (const auto& x : as->items) argv.items.push_back(x);
        expect(same(line.find("argv"), &argv) && same(line.find("exit"), call.find("exit")), "RS-012",
               "call " + c + ": argv/exit " + canon(line.find("argv")) + " " + canon(line.find("exit")));
        bool abs = false;
        if (const JsonValue* la = line.find("argv"); la && la->kind == Kind::Array)
            for (const auto& x : la->items)
                if (x.kind == Kind::String && absoluteArg(x.text)) abs = true;
        expect(!abs, "RS-013", "call " + c + ": absolute path in argv");
        if (!data.empty()) {
            bool parses = true;
            try {
                (void)mgh::parseJson(data);
            } catch (const std::exception&) {
                parses = false;
            }
            expect(parses, "RS-014", "call " + c + ": the recorded file is not a JSON envelope");
        }
    }
    // hand-written: planted_e93.py calls info, info, stats paired, stats proportion
    const std::vector<std::vector<std::string>> order = {{"info", "--input"}, {"info", "--input"}, {"stats", "paired"},
                                                         {"stats", "proportion"}};
    std::vector<std::vector<std::string>> got;
    for (const auto& call : calls) {
        std::vector<std::string> head;
        if (const JsonValue* as = call.find("args"); as && as->kind == Kind::Array)
            for (std::size_t k = 0; k < as->items.size() && k < 2; ++k) head.push_back(as->items[k].text);
        got.push_back(head);
    }
    std::string gotText;
    for (const auto& g : got) gotText += "[" + (g.empty() ? "" : g[0]) + (g.size() > 1 ? " " + g[1] : "") + "]";
    expect(got == order, "RS-015", "call order " + gotText);
    const JsonValue* secs = res.find("secondaries");
    const JsonValue sec = secs && secs->kind == Kind::Array && !secs->items.empty() ? secs->items[0] : JsonValue{Kind::Object};
    expect(isStr(res.find("outcome"), "support") && numIs(sec.find("read_back"), n) && numIs(sec.find("listed"), n),
           "RS-016", "planted analysis read back " + mgh::canonical(sec) + " outcome " + canon(res.find("outcome")));
    expect(kind(attempts, "technical_failure").empty(), "RS-017", "a technical failure in the clean run");
    int stats = 0;
    if (fs::is_directory(run / "stats-inputs", ec))
        for (const auto& e : fs::directory_iterator(run / "stats-inputs"))
            if (e.path().extension() == ".json") ++stats;
    expect(stats == 2, "RS-018", "two statistics input files");
}

// (b)+(c): the residual in-process part on the same run folder; returns {refusals, call-log cases} from its OK line.
std::pair<int, int> residual(const fs::path& run) {
    const auto r = mgh::plant::runProc(A.python.string(),
                                       {"-I", (A.repo / "tests/r6/r7/test_recording_step.py").string(), "--run", run.string()},
                                       run.parent_path(), {}, 900.0);
    std::smatch m;
    static const std::regex ok(R"(recording_residual: OK \((\d+) refusals, (\d+) call-log cases\))");
    const bool found = std::regex_search(r.out, m, ok);
    std::istringstream in(r.out);
    std::string line;
    while (std::getline(in, line))
        if (line.rfind("FAIL ", 0) == 0) std::cout << line << std::endl;
    expect(r.exitCode == 0 && found, "RS-019",
           "residual (refusals, call log) exit " + std::to_string(r.exitCode) + ": " + tail(r.out, 600) + tail(r.err, 600));
    return found ? std::make_pair(std::stoi(m[1].str()), std::stoi(m[2].str())) : std::make_pair(0, 0);
}

// True when the one differing field is result.json $.secondary.cells, absent on the old side (chore C37: E35 gives
// every (tool, path) cell its fuzzed count; the existing fields stay byte-identical).
bool c37AdditionOnly(const JsonValue& cmp) {
    std::vector<const JsonValue*> diff;
    if (const JsonValue* fs_ = cmp.find("files"); fs_ && fs_->kind == Kind::Array)
        for (const auto& f : fs_->items)
            if (!isStr(f.find("verdict"), "identical")) diff.push_back(&f);
    const JsonValue* first = diff.size() == 1 ? member(diff[0], "first_difference") : nullptr;
    const JsonValue* counts = cmp.find("counts");
    return numIs(member(counts, "different"), 1) && numIs(member(counts, "not_reproduced"), 0) &&
           isStr(member(first, "file"), "result.json") && isStr(member(first, "path"), "$.secondary.cells") &&
           isStr(member(first, "cause"), "missing") && isStr(member(first, "old"), "<absent>");
}

std::string callsWithoutSeq(const std::vector<JsonValue>& rows) {
    std::string out;
    for (auto c : kind(rows, "call")) {
        c.members.erase("seq");
        out += mgh::canonical(c) + "\n";
    }
    return out;
}

// (d): E35 dev dry run, this commit against the baseline runner.
std::string checkBaseline(const fs::path& tmp) {
    const fs::path work = tmp / "equiv";
    const auto r = mgh::plant::runProc(
        A.evidence, {"equiv", "run", "--entry", "E35", "--old-rev", kBaseline, "--inputs", "dev", "--bin",
                     fs::path(A.studio).parent_path().string(), "--seeds", "7", "--python", A.python.string(), "--root",
                     A.repo.string(), "--out", work.string(), "--json"},
        tmp, {}, 1500.0);
    expect(r.exitCode == 0, "RS-020",
           "equiv run exit " + std::to_string(r.exitCode) + ": " + tail(r.out, 400) + " " + tail(r.err, 400));
    const JsonValue cmp = readJson(work / "comparison.json");
    std::string verdict = cmp.kind == Kind::Object ? str(cmp.find("verdict")) : std::string();
    if (verdict == "different" && c37AdditionOnly(cmp))
        verdict = "identical apart from the chore C37 secondary.cells addition";
    expect(verdict.rfind("identical", 0) == 0, "RS-021", "baseline equivalence verdict " + (verdict.empty() ? "None" : verdict));
    const fs::path oldA = work / "old" / "run" / "attempts.jsonl";
    const fs::path newA = work / "new" / "run" / "attempts.jsonl";
    std::error_code ec;
    if (expect(fs::is_regular_file(oldA, ec) && fs::is_regular_file(newA, ec), "RS-024", "equiv run left no run folders")) {
        // MG-949: E35 is a step list; its `entry describe` and `entry analyze` rows (kind "analysis") shift the attempt
        // numbers, so the studio call lines are compared without `seq` (program, argv, exit, envelope hash).
        const auto o = lines(oldA), nw = lines(newA);
        const std::size_t nCalls = kind(nw, "call").size();
        expect(callsWithoutSeq(o) == callsWithoutSeq(nw) && nCalls >= 1, "RS-022",
               "call lines differ: old " + std::to_string(kind(o, "call").size()) + " new " + std::to_string(nCalls));
        const fs::path idx = work / "new" / "run" / kIndex;
        expect(fs::is_regular_file(idx, ec) && lines(idx).size() == nCalls, "RS-023", "new side recorded every call");
    }
    return verdict.empty() ? "None" : verdict;
}

std::string option(int argc, char** argv, const std::string& name) {
    for (int i = 0; i + 1 < argc; ++i)
        if (argv[i] == name) return argv[i + 1];
    return std::string();
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_recording_harness, int argc, char** argv) {
    A.midigenesis = option(argc, argv, "--midigenesis");
    A.studio = option(argc, argv, "--studio-core");
    A.evidence = option(argc, argv, "--evidence");
    A.python = option(argc, argv, "--python");
    A.git = option(argc, argv, "--git");
    A.repo = option(argc, argv, "--repo");
    if (A.midigenesis.empty() || A.studio.empty() || A.evidence.empty() || A.python.empty() || A.git.empty() ||
        A.repo.empty()) {
        std::cout << "r7_recording_harness: --midigenesis, --studio-core, --evidence, --python, --git and --repo are required"
                  << std::endl;
        return 2;
    }
    const fs::path tmp = mgh::plant::freshTemp("mg909-record-");
    std::string verdict = "None";
    std::pair<int, int> counts{0, 0};
    try {
        const int before = gFailed;
        const fs::path run = plantedRun(tmp);
        if (gFailed == before) {
            checkPlanted(run);
            counts = residual(run);
        }
        verdict = checkBaseline(tmp);
    } catch (const std::exception& e) {
        expect(false, "RS-000", std::string("harness error: ") + e.what());
    }
    mgh::plant::removeTree(tmp);
    if (gFailed) {
        std::cout << "r7_recording_step: FAILED (" << gFailed << " of " << gCount << " checks)" << std::endl;
        return 1;
    }
    std::cout << "r7_recording_step: OK (" << counts.first << " refusals, " << counts.second << " call-log cases, baseline "
              << std::string(kBaseline).substr(0, 9) << " " << verdict << ")" << std::endl;
    return 0;
}
