// MG-976/977 (Round 7 HD): planted run folders for the fixture-fed entry tests (the MG-975 kit,
// tests/r6/r7/planted-fixture-kit.json, in C++). A converted entry test builds, at test time, the run folder the entry's
// step list would record for one planted case: recorded/call-NNNN.json holding the studio stdout bytes, one
// recorded/index.jsonl line per call in the runner's MG-909 form (run_id, call, seq, path, sha256, program, config, argv,
// exit), the run files a studio call wrote and steps.json. It then runs `mg_evidence entry analyze|step|describe` as a
// subprocess (T4) and reads the JSON with the HA test-only reader. Expected values stay hand-written in the test (T1).
// Product-free: standard library and tests/harness headers only.
#pragma once

#include "files.h"
#include "json_canon.h"
#include "report.h"
#include "subprocess.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace mgh::entry {

namespace fs = std::filesystem;

// ---- JSON text builders (the test writes steps.json and envelopes as JSON text) ---------------------------------
inline std::string q(const std::string& s) {
    std::string o = "\"";
    for (const unsigned char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if (c < 0x20) {
                char b[8];
                std::snprintf(b, sizeof b, "\\u%04x", c);
                o += b;
            } else {
                o += static_cast<char>(c);
            }
        }
    }
    return o + "\"";
}
// A number as JSON text: integers without a fraction, others with enough digits to round-trip.
inline std::string num(double v) {
    if (std::isfinite(v) && v == std::floor(v) && std::fabs(v) < 1e15) {
        std::ostringstream s;
        s << static_cast<long long>(v);
        return s.str();
    }
    char b[40];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}
inline std::string list(const std::vector<std::string>& jsonItems) {
    std::string o = "[";
    for (std::size_t i = 0; i < jsonItems.size(); ++i) o += (i ? "," : "") + jsonItems[i];
    return o + "]";
}
inline std::string strs(const std::vector<std::string>& items) {
    std::vector<std::string> j;
    for (const auto& s : items) j.push_back(q(s));
    return list(j);
}
// {"k": <json>, ...} in the given order.
inline std::string obj(const std::vector<std::pair<std::string, std::string>>& members) {
    std::string o = "{";
    for (std::size_t i = 0; i < members.size(); ++i) o += (i ? "," : "") + q(members[i].first) + ":" + members[i].second;
    return o + "}";
}
inline std::string envOk(const std::string& resultJson) { return "{\"ok\":true,\"result\":" + resultJson + "}"; }
inline std::string envErr(const std::string& code) { return "{\"ok\":false,\"error\":{\"code\":" + q(code) + ",\"message\":\"planted\"}}"; }

// ---- planted run folder ----------------------------------------------------------------------------------------
struct CallSpec {
    std::vector<std::string> argv;  // studio arguments (after `studio`)
    std::string exit = "0";         // JSON literal: an integer or "\"timeout\""
    std::string stdoutBytes;        // the envelope bytes ("" for a crash or timeout)
    std::string program = "midigenesis_ws";
    std::string config = "release";
};

class RunFolder {
public:
    RunFolder(const fs::path& work, const std::string& name, std::string runId = "r1")
        : folder_(work, name), runId_(std::move(runId)) {}
    const fs::path& dir() const { return folder_.path(); }
    const std::string& runId() const { return runId_; }
    int calls() const { return static_cast<int>(lines_.size()); }

    // One recorded studio call; returns its call number (1-based).
    int call(const CallSpec& c) {
        const int n = calls() + 1;
        char rel[32];
        std::snprintf(rel, sizeof rel, "recorded/call-%04d.json", n);
        folder_.add(rel, c.stdoutBytes);
        std::vector<std::string> argv = {c.program, "studio"};
        argv.insert(argv.end(), c.argv.begin(), c.argv.end());
        lines_.push_back(obj({{"argv", strs(argv)}, {"call", std::to_string(n)}, {"config", q(c.config)},
                              {"exit", c.exit}, {"path", q(rel)}, {"program", q(c.program)},
                              {"run_id", q(runId_)}, {"seq", std::to_string(n)}, {"sha256", q(sha256Hex(c.stdoutBytes))}}));
        return n;
    }
    int ok(const std::vector<std::string>& argv, const std::string& resultJson) {
        return call({argv, "0", envOk(resultJson)});
    }
    int raw(const std::vector<std::string>& argv, const std::string& exitJson, const std::string& bytes) {
        return call({argv, exitJson, bytes});
    }
    void file(const std::string& rel, const std::string& bytes) { folder_.add(rel, bytes); }
    void steps(const std::string& json) { folder_.add("steps.json", json); }
    // Writes recorded/index.jsonl (call after the last call()).
    void finish() {
        std::string t;
        for (const auto& l : lines_) t += l + "\n";
        folder_.add("recorded/index.jsonl", t);
    }
    // MG-975 mutations (after finish()).
    void dropLine(int callNo) {
        std::string t;
        for (std::size_t i = 0; i < lines_.size(); ++i)
            if (static_cast<int>(i) + 1 != callNo) t += lines_[i] + "\n";
        folder_.add("recorded/index.jsonl", t);
    }
    void changeAfterListing(int callNo, const std::string& bytes) { folder_.add(callPath(callNo), bytes); }
    void removeCall(int callNo) { fs::remove(dir() / callPath(callNo)); }
    void removeListing() { fs::remove(dir() / "recorded" / "index.jsonl"); }
    void removeSteps() { fs::remove(dir() / "steps.json"); }
    static std::string callPath(int n) {
        char rel[32];
        std::snprintf(rel, sizeof rel, "recorded/call-%04d.json", n);
        return rel;
    }

private:
    PlantedFolder folder_;
    std::string runId_;
    std::vector<std::string> lines_;
};

// A program in a build folder with the platform suffix (".exe" on Windows).
inline fs::path exe(const fs::path& dir, const std::string& base) {
#ifdef _WIN32
    return dir / (base + ".exe");
#else
    return dir / base;
#endif
}

// ---- mg_evidence runs --------------------------------------------------------------------------------------------
struct Evidence {
    RunResult r;
    bool parsed = false;
    JsonValue doc;
    int code() const { return r.exitCode; }
    // doc.result (the analyze record) and doc.result.result (the entry result)
    const JsonValue* record() const { return parsed ? doc.find("result") : nullptr; }
    const JsonValue* result() const {
        const JsonValue* rec = record();
        return rec ? rec->find("result") : nullptr;
    }
    std::string errorCode() const {
        const JsonValue* e = parsed ? doc.find("error") : nullptr;
        const JsonValue* c = e ? e->find("code") : nullptr;
        return c ? c->text : std::string();
    }
    std::string errorMessage() const {
        const JsonValue* e = parsed ? doc.find("error") : nullptr;
        const JsonValue* c = e ? e->find("message") : nullptr;
        return c ? c->text : std::string();
    }
    std::string brief() const {
        std::string o = "exit " + std::to_string(r.exitCode) + " out[" + r.out.substr(0, 1500) + "]";
        if (!r.err.empty()) o += " err[" + r.err.substr(0, 600) + "]";
        return o;
    }
};

inline Evidence runEvidence(const fs::path& exe, const std::vector<std::string>& args, double timeout = 600.0) {
    RunSpec s;
    s.program = exe.string();
    s.args = args;
    s.args.push_back("--json");
    s.timeoutSeconds = timeout;
    Evidence e;
    e.r = run(s);
    try {
        if (e.r.out.find_first_not_of(" \t\r\n") != std::string::npos) {
            e.doc = parseJson(e.r.out);
            e.parsed = true;
        }
    } catch (const JsonError&) {
        e.parsed = false;
    }
    return e;
}

// Writes the overrides file (JSON text) beside the run folders and returns its path ("" for none).
inline std::string overridesFile(const fs::path& work, const std::string& name, const std::string& json) {
    if (json.empty()) return std::string();
    const fs::path p = work / (name + ".overrides.json");
    writeBytes(p, json);
    return p.string();
}

inline Evidence analyze(const fs::path& exe, const std::string& entry, const fs::path& run, const std::string& overrides = "",
                        const std::vector<std::string>& extra = {}) {
    std::vector<std::string> a = {"entry", "analyze", "--entry", entry, "--run", run.string(), "--mode", "dry"};
    if (!overrides.empty()) {
        a.push_back("--test-overrides");
        a.push_back(overrides);
    }
    a.insert(a.end(), extra.begin(), extra.end());
    return runEvidence(exe, a);
}

inline Evidence step(const fs::path& exe, const std::string& entry, const std::string& name, const fs::path& run,
                     const std::string& overrides = "", const std::vector<std::string>& extra = {}) {
    std::vector<std::string> a = {"entry", "step", "--entry", entry, "--step", name, "--run", run.string(), "--mode", "dry"};
    if (!overrides.empty()) {
        a.push_back("--test-overrides");
        a.push_back(overrides);
    }
    a.insert(a.end(), extra.begin(), extra.end());
    return runEvidence(exe, a);
}

inline Evidence describe(const fs::path& exe, const std::string& entry) {
    return runEvidence(exe, {"entry", "describe", "--entry", entry});
}

// The runner's call-log comparison (row O10: run_experiment.call_log_difference, migrated as `mg_evidence run step
// call-log`) of a run folder's listing against expected calls ({program, config, argv} JSON objects). A minimal run
// state (.mg-run/state.json) naming the folder and its run id is planted so the step can read the listing. Returns
// the Evidence of the step; its `result.difference` is null when the calls match.
inline Evidence callLog(const fs::path& exe, const RunFolder& run, const std::vector<std::string>& expectedJson) {
    const std::string dir = run.dir().generic_string();
    writeBytes(run.dir() / ".mg-run" / "state.json",
               obj({{"root", q(dir)}, {"out", q(dir)}, {"songs_dir", q(dir)}, {"entry", q("E00")}, {"number", q("00")},
                    {"mode", q("dry")}, {"run_id", q(run.runId())}, {"mock", "false"}, {"seeds", "[]"}, {"bin_dirs", "[]"},
                    {"fixture_manifest", "null"}, {"fallback_active", "false"}, {"methods_refused", "[]"},
                    {"tool", q("")}, {"poller", q("")}, {"seq", "0"}, {"calls", "0"}, {"exclusions", "0"},
                    {"song_count", "0"}}));
    const fs::path call = run.dir().parent_path() / (run.dir().filename().string() + ".call-log.json");
    writeBytes(call, obj({{"expected", list(expectedJson)}}));
    return runEvidence(exe, {"run", "step", "call-log", "--run", run.dir().string(), "--call", call.string()});
}
inline std::string expectedCall(const std::vector<std::string>& studioArgv, const std::string& program = "midigenesis_ws") {
    std::vector<std::string> argv = {program, "studio"};
    argv.insert(argv.end(), studioArgv.begin(), studioArgv.end());
    return obj({{"program", q(program)}, {"config", q("release")}, {"argv", strs(argv)}});
}

// ---- JSON access -------------------------------------------------------------------------------------------------
// Path "a.b[2].c" (members by name, items by index); nullptr when any part is absent.
inline const JsonValue* at(const JsonValue* v, const std::string& path) {
    std::size_t i = 0;
    while (v && i < path.size()) {
        if (path[i] == '.') {
            ++i;
            continue;
        }
        if (path[i] == '[') {
            const std::size_t e = path.find(']', i);
            if (e == std::string::npos) return nullptr;
            const std::size_t k = static_cast<std::size_t>(std::stoul(path.substr(i + 1, e - i - 1)));
            if (v->kind != JsonValue::Kind::Array || k >= v->items.size()) return nullptr;
            v = &v->items[k];
            i = e + 1;
            continue;
        }
        std::size_t e = path.find_first_of(".[", i);
        if (e == std::string::npos) e = path.size();
        v = v->kind == JsonValue::Kind::Object ? v->find(path.substr(i, e - i)) : nullptr;
        i = e;
    }
    return v;
}
inline const JsonValue* at(const JsonValue& v, const std::string& path) { return at(&v, path); }
// One member by its literal name (names with dots, such as metric ids).
inline const JsonValue* member(const JsonValue* v, const std::string& name) {
    return v && v->kind == JsonValue::Kind::Object ? v->find(name) : nullptr;
}
inline bool isNull(const JsonValue* v) { return v && v->kind == JsonValue::Kind::Null; }
inline std::string str(const JsonValue* v) {
    if (!v) return "(absent)";
    if (v->kind == JsonValue::Kind::String || v->kind == JsonValue::Kind::Number) return v->text;
    if (v->kind == JsonValue::Kind::Bool) return v->boolean ? "true" : "false";
    if (v->kind == JsonValue::Kind::Null) return "null";
    return canonical(*v);
}
inline double number(const JsonValue* v) {
    if (!v || v->kind != JsonValue::Kind::Number) return std::nan("");
    return std::stod(v->text);
}
inline bool truthy(const JsonValue* v) {
    if (!v) return false;
    switch (v->kind) {
    case JsonValue::Kind::Null: return false;
    case JsonValue::Kind::Bool: return v->boolean;
    case JsonValue::Kind::Number: return std::stod(v->text) != 0.0;
    case JsonValue::Kind::String: return !v->text.empty();
    case JsonValue::Kind::Array: return !v->items.empty();
    case JsonValue::Kind::Object: return !v->members.empty();
    }
    return false;
}
inline std::size_t size(const JsonValue* v) {
    if (!v) return 0;
    return v->kind == JsonValue::Kind::Array ? v->items.size() : v->members.size();
}
// The parsed JSON literal equals v (canonical comparison; numbers by spelling).
inline bool same(const JsonValue* v, const std::string& json) {
    return v && canonical(*v) == canonical(parseJson(json));
}
inline bool near(const JsonValue* v, double expected, double tol = 1e-9) {
    const double x = number(v);
    return !std::isnan(x) && std::fabs(x - expected) <= tol;
}
inline bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

// The record of one technical failure: reason of the first technical_failures entry of the analyze record.
inline std::string firstTechnicalReason(const Evidence& e) {
    return str(at(e.record(), "technical_failures[0].reason"));
}

// The arguments after the program name: `--name VALUE`.
inline std::string option(int argc, char** argv, const std::string& name) {
    for (int i = 1; i + 1 < argc; ++i)
        if (name == argv[i]) return argv[i + 1];
    return std::string();
}

// ---- per-check mutation (MG-982 T036, lead decision 2026-12-08) --------------------------------------------------
// `--mutate <check id>[,<id>...]` (mutation run only, never in CTest) inverts the verdict of the named checks, so the
// mutation run can show each converted assertion is live (old: the planted literal changed in a copy of the old test;
// new: --mutate <id>; both must fail). With no ids set (every CTest run) check() is exactly Report::check. Ids that
// name no check change nothing; group names such as `e35_<group>-inv-<n>` stay the programs' own hooks.
inline std::set<std::string>& mutatedChecks() {
    static std::set<std::string> ids;
    return ids;
}
inline void setMutate(const std::string& csv) {
    std::size_t s = 0;
    while (s < csv.size()) {
        const std::size_t e = csv.find(',', s);
        const std::string id = csv.substr(s, e == std::string::npos ? std::string::npos : e - s);
        if (!id.empty()) mutatedChecks().insert(id);
        s = e == std::string::npos ? csv.size() : e + 1;
    }
}
inline bool check(Report& c, bool cond, const std::string& id, const std::string& message = std::string()) {
    if (mutatedChecks().count(id) == 0) return c.check(cond, id, message);
    return c.check(!cond, id, message + " (mutated: --mutate " + id + ")");
}

// ---- blocks shared by the converted entry tests (MG-976..982 sweep) -----------------------------------------------
// `build(name)` returns a freshly built, valid run folder (steps.json run_id "r1", listing written). Block 4 (row O10):
// a changed, removed or unlisted recorded call `callNo` is refused (a technical failure naming the recorded.* reason,
// or exit 7 with that reason in the error code), no listing and another run id refuse the analysis (exit 7), and the
// planted extra and reordered calls give their call-log difference. Block 6 (condition 5): the planted raise.
// Block 7: the step list imports no network or process module. Block 8: the registration freeze check.
inline bool refusedAs(const Evidence& e, const std::string& reason) {
    if (e.code() == 7) return contains(e.errorCode(), reason);
    if (e.code() != 0) return false;
    if (const JsonValue* tf = at(e.record(), "technical_failures"))
        for (const auto& x : tf->items)
            if (contains(str(x.find("reason")), reason)) return true;
    if (const JsonValue* ex = at(e.record(), "exclusions"))
        for (const auto& x : ex->items)
            if (contains(str(x.find("reason")), reason)) return true;
    return contains(e.r.out, reason);
}

template <class Build>
void o10Block(Report& c, const fs::path& exe, const std::string& entry, Build build, const std::string& ov,
              const std::string& id, int callNo = 1, const std::vector<std::string>& extra = {}) {
    for (int what = 0; what < 3; ++what) {
        static const char* const kReason[] = {"recorded.hash_mismatch", "recorded.missing", "recorded.unlisted"};
        const fs::path d = build(std::string("o10-") + kReason[what]);
        const fs::path call = d / RunFolder::callPath(callNo);
        if (what == 0) writeBytes(call, "{\"ok\":true,\"result\":{\"planted\":\"changed after listing\"}}");
        else if (what == 1) fs::remove(call);
        else {
            const std::string idx = readBytes(d / "recorded/index.jsonl");
            std::string kept;
            std::size_t s = 0;
            while (s < idx.size()) {
                const std::size_t nl = idx.find('\n', s);
                const std::string line = idx.substr(s, nl == std::string::npos ? std::string::npos : nl - s + 1);
                if (!contains(line, "\"call\":" + std::to_string(callNo) + ",")) kept += line;
                s = nl == std::string::npos ? idx.size() : nl + 1;
            }
            writeBytes(d / "recorded/index.jsonl", kept);
        }
        const Evidence e = analyze(exe, entry, d, ov, extra);
        check(c, refusedAs(e, kReason[what]), id + "-O10-" + kReason[what], std::string(kReason[what]) + " refused: " + e.brief());
    }
    {
        const fs::path d = build("o10-no_manifest");
        fs::remove(d / "recorded/index.jsonl");
        const Evidence e = analyze(exe, entry, d, ov, extra);
        check(c, refusedAs(e, "recorded.no_manifest"), id + "-O10-no_manifest",
                "no listing refuses the analysis or every recorded read: " + e.brief());
    }
    {
        const fs::path d = build("o10-other_run");
        std::string st = readBytes(d / "steps.json");
        const std::size_t p = st.find("\"run_id\":\"r1\"");
        if (p != std::string::npos) st.replace(p, 13, "\"run_id\":\"r2\"");
        writeBytes(d / "steps.json", st);
        const Evidence e = analyze(exe, entry, d, ov, extra);
        check(c, p != std::string::npos && e.code() == 7 && e.errorCode() == "entry.refused.recorded.other_run",
                id + "-O10-other_run", "another run id refused: " + e.brief());
    }
    RunFolder rf(build("o10-calllog-base").parent_path(), "o10-extra");
    rf.ok({"a"}, "{}");
    rf.ok({"b"}, "{}");
    rf.ok({"c"}, "{}");
    rf.ok({"a"}, "{}");
    rf.finish();
    const Evidence ex = callLog(exe, rf, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
    RunFolder ro(rf.dir().parent_path(), "o10-reordered");
    ro.ok({"b"}, "{}");
    ro.ok({"a"}, "{}");
    ro.ok({"c"}, "{}");
    ro.finish();
    const Evidence re = callLog(exe, ro, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
    check(c, str(at(ex.doc, "result.difference.kind")) == "extra" && str(at(re.doc, "result.difference.kind")) == "reordered",
            id + "-O10-calls", "planted extra and reordered calls give their record: " + ex.brief() + " | " + re.brief());
}

// Block 6 (condition 5): the reserved test override `__raise` ends the analysis as a raising statistic does.
inline void raiseBlock(Report& c, const fs::path& exe, const std::string& entry, const fs::path& run, const fs::path& work,
                       const std::string& id, const std::string& type = "ZeroDivisionError",
                       const std::vector<std::string>& extra = {}) {
    const std::string ov = overridesFile(work, id + "-raise", "{\"__raise\":" + q(type) + "}");
    const Evidence e = analyze(exe, entry, run, ov, extra);
    check(c, e.code() == 1 && e.errorCode() == "entry.analysis_error" && contains(e.errorMessage(), type), id + "-C5",
            "planted raise -> exit 1 entry.analysis_error " + type + " (runner: not_run analysis_error): " + e.brief());
}

// Block 7: the retained step list imports no network or process module (the import lines read as text).
inline void offlineBlock(Report& c, const fs::path& repo, const std::string& stepList, const std::string& checkId,
                         bool mutate = false) {
    const std::string py = readBytes(repo / stepList);
    std::string banned;
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", mutate ? "json" : "ssl"})
        if (contains(py, std::string("\nimport ") + m) || contains(py, std::string("\nfrom ") + m + " ") ||
            contains(py, std::string("\nfrom ") + m + "."))
            banned += std::string(" ") + m;
    check(c, !py.empty() && banned.empty(), checkId, "no network or process module imported:" + banned);
}

// Block 8: the experiment registration is unchanged (`mg_evidence freeze check` on the repository).
inline void freezeBlock(Report& c, const fs::path& exe, const fs::path& repo, const std::string& id) {
    const Evidence fz = runEvidence(exe, {"freeze", "check", "--root", repo.string()});
    check(c, fz.code() == 0, id + "-FRZ", "freeze check: " + fz.brief());
}

// A JSON file the analysis wrote in the run folder (an empty object value when absent or unreadable).
inline JsonValue runFile(const fs::path& run, const std::string& rel) {
    try {
        return parseJson(readBytes(run / rel));
    } catch (const std::exception&) {
        return JsonValue();
    }
}

// The registered result-time p rules (freeze.result_p_problems as `mg_evidence freeze result-p`): no problems.
inline bool pRulesPass(const fs::path& exe, const fs::path& repo, const fs::path& work, const std::string& entry,
                       const JsonValue* result, std::string& why) {
    if (!result) {
        why = "no result";
        return false;
    }
    const fs::path f = work / (entry + "-result-p.json");
    writeBytes(f, canonical(*result));
    const Evidence e = runEvidence(exe, {"freeze", "result-p", f.string(), "--entry", entry, "--root", repo.string()});
    why = e.brief();
    const JsonValue* problems = at(e.doc, "result.problems");
    return e.code() == 0 && (!problems || size(problems) == 0);
}

}  // namespace mgh::entry
