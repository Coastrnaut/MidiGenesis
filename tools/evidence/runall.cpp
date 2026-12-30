// `mg_evidence run-all` (MG-950): scripts/experiments/evidence.py's run-all (plan, run_all, run_entry,
// summarize_status and the CLI rules of main) in C++, over the MG-908 registry and selfcheck libraries, the MG-910
// bundle writer and the journal (journal.cpp). Each entry runs through `mg_evidence run --entry Exx` (MG-951) instead of
// `python -I run_experiment.py`. The entry child starts through `mg_evidence_poll exec` with evidence.py's 7200 s
// timeout. Declared differences (equivalence.md): a runner that cannot start is status failed `runner start failed: <detail>` (Python raised); a result.json
// without `outcome` or a manifest.json without `songs` is status failed `missing_key: <k> in E-NN/<file>` and exit 5
// after the summary (condition 10; Python defaulted to null). Portable standard C++; no Qt, no network.
#include "bundle.h"
#include "canonjson.h"
#include "cli.h"
#include "coverage.h"
#include "experiments.h"
#include "journal.h"
#include "proc.h"
#include "registry.h"
#include "run.h"
#include "run_preflight.h"
#include "midigenesis/core/platform.h"
#include "runner_checks.h"
#include "selfcheck.h"
#include "spend_stream.h"
#include "status_guard.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <ctime>
#include <fstream>
#include <functional>
#include <future>
#include <set>

namespace mgevidence::runall {

namespace {

constexpr const char* kPlanSchema = "midigenesis.r6.evidence_plan.v1";
constexpr const char* kSummarySchema = "midigenesis.r6.evidence_summary.v1";
constexpr const char* kPipelineOut = "out/r6-pipeline";
constexpr int kMaxJobs = 4;
const std::set<std::string> kDone = {"support", "null", "contrary", "not_estimable"};

const mg::Json* member(const mg::Json& o, const std::string& k) {
    if (!o.isObject()) return nullptr;
    const auto& m = o.asObject();
    const auto it = m.find(k);
    return it == m.end() ? nullptr : &it->second;
}
mg::Json get(const mg::Json& o, const std::string& k) {
    const auto* m = member(o, k);
    return m ? *m : mg::Json();
}
std::string pyStr(const mg::Json& v) {  // str() of a JSON value as Python prints it
    if (v.isString()) return v.asString();
    if (v.isNull()) return "None";
    if (v.isBool()) return v.asBool() ? "True" : "False";
    if (v.isInt()) return std::to_string(v.asInt());
    return pyRepr(v);
}
bool truthy(const mg::Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isInt()) return v.asInt() != 0;
    if (v.isString()) return !v.asString().empty();
    if (v.isArray()) return !v.asArray().empty();
    if (v.isObject()) return !v.asObject().empty();
    return v.asDouble() != 0.0;
}
std::string folderName(const std::string& id) {
    std::string n = id.substr(1);
    if (n.size() < 2) n.insert(0, 2 - n.size(), '0');
    return "E-" + n;
}
std::vector<std::string> depsOf(const mg::Json& e) {
    std::vector<std::string> d;
    if (const auto* v = member(e, "depends_on"); v && v->isArray())
        for (const auto& x : v->asArray()) d.push_back(x.asString());
    return d;
}
mg::Json strArray(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}
std::string joinS(const std::vector<std::string>& v, const char* sep) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}
std::string utcNow() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

}  // namespace

// MG-3811: the entries a run of the full set leaves out, from the sealed/paid guard (empty with --only)
using Skips = std::map<std::string, guard::Skip>;

// evidence.py plan(); an entry in `skips` is decided first, so it is never looked up for reuse
mg::Json plan(const fs::path& root, const mg::Json& reg, const std::optional<std::string>& only, bool rerunAll,
              const Skips& skips = {}) {
    const auto idx = experimentsIndex(root);
    std::map<std::string, mg::Json> byId;
    for (const auto& e : reg["entries"].asArray()) byId[e["id"].asString()] = e;
    std::vector<std::string> ids = registryOrder(reg);
    if (only) {
        std::set<std::string> keep;
        std::vector<std::string> todo = {*only};
        while (!todo.empty()) {
            const std::string e = todo.back();
            todo.pop_back();
            if (keep.insert(e).second)
                for (const auto& d : depsOf(byId[e])) todo.push_back(d);
        }
        std::vector<std::string> kept;
        for (const auto& e : ids)
            if (keep.count(e)) kept.push_back(e);
        ids = kept;
    }
    mg::Json rows = mg::Json::array();
    std::map<std::string, std::string> decided;
    for (const auto& eid : ids) {
        const mg::Json& e = byId[eid];
        mg::Json row = mg::Json::object();
        row["id"] = mg::Json(eid);
        row["depends_on"] = member(e, "depends_on") ? e["depends_on"] : mg::Json::array();
        row["cost"] = get(e, "cost");
        mg::Json computed;
        if (const auto it = idx.find(eid); it != idx.end() && it->second.text && !it->second.text->empty())
            computed = mg::Json(sha256(*it->second.text));
        std::vector<std::string> blockers;
        for (const auto& d : depsOf(e))
            if (decided[d] != "run" && decided[d] != "reuse") blockers.push_back(d);
        const mg::Json reg256 = get(e, "entry_sha256");
        const bool same = (reg256.isNull() && computed.isNull()) ||
                          (reg256.isString() && computed.isString() && reg256.asString() == computed.asString());
        const mg::Json cost = get(e, "cost");
        if (const auto skip = skips.find(eid); skip != skips.end()) {
            row["decision"] = mg::Json("not_run");
            row["reason"] = mg::Json(skip->second.reason);
        } else if (!same) {
            row["decision"] = mg::Json("entry_hash_mismatch");
            row["reason"] = mg::Json("registry " + pyStr(reg256) + " != entry " + pyStr(computed));
        } else if (!(cost.isString() && cost.asString() == "offline")) {
            row["decision"] = mg::Json("not_run");
            row["reason"] = mg::Json("cost_class_" + pyStr(cost) + ": needs a new owner cap or LM Studio");
        } else if (!blockers.empty()) {
            row["decision"] = mg::Json("blocked");
            row["reason"] = mg::Json("depends on " + joinS(blockers, ", "));
            row["blocked_by"] = strArray(blockers);
        } else {
            const auto [keyNow, why] = currentKey(root, computed.asString());
            bool ok = false;
            mg::Json detail = mg::Json::object();
            if (rerunAll) {
                detail["reason"] = mg::Json("--rerun-all");
            } else {
                auto r = reuseCheck(root, eid, keyNow);
                ok = r.first;
                detail = r.second;
                if (!ok && !keyNow) detail["reason"] = mg::Json(detail["reason"].asString() + "; " + why);
            }
            row["decision"] = mg::Json(ok ? "reuse" : "run");
            row["reason"] = ok ? mg::Json("reuse key matches") : detail["reason"];
            row["reuse"] = detail;
        }
        decided[eid] = row["decision"].asString();
        rows.push(std::move(row));
    }
    mg::Json p = mg::Json::object();
    p["schema"] = mg::Json(kPlanSchema);
    p["registry_entries"] = mg::Json(static_cast<std::int64_t>(reg["entries"].asArray().size()));
    p["order"] = strArray(ids);
    p["only"] = only ? mg::Json(*only) : mg::Json();
    p["rerun_all"] = mg::Json(rerunAll);
    p["entries"] = rows;
    return p;
}

struct RunAllOptions {
    fs::path root, registryPath;
    std::optional<fs::path> out, resume, binRoot, devBin;
    std::optional<fs::path> cleanroomRecord;  // E26 arm B (MG-769 amendment 001 ruling (b)), passed to every entry run
    // owner decision 97: the registered-run preflight's intended revision, profile and spend journal (run_preflight.h),
    // checked here before anything is written and passed to every entry run
    std::optional<std::string> revision;
    std::optional<fs::path> profile, spendJournal;
    std::optional<std::string> only, clock, probeCmd, python, runner;
    double entryTimeout = 7200;  // evidence.py run_entry's subprocess timeout; --test-entry-timeout (test only)
    std::vector<std::string> testRunner;  // test only: a JSON list started instead of mg_evidence (condition 10 case)
    Skips skips;  // MG-3811
    int jobs = 1;
    bool rerunAll = false, noVerify = false;
};

namespace {

struct EntryRun {
    std::optional<int> code;  // nullopt: the runner could not start
    std::string startError;
    bool timedOut = false;
    std::optional<mg::Json> res, man;
    fs::path folder;
};

// evidence.py run_entry, with `mg_evidence run --entry` as the runner.
EntryRun runEntry(const RunAllOptions& a, const std::string& eid, const fs::path& out,
                  const std::vector<std::string>& bins) {
    EntryRun r;
    r.folder = out / folderName(eid);
    std::vector<std::string> args = {"run", "--entry", eid, "--root", pathToUtf8(a.root), "--out", pathToUtf8(r.folder)};
    args.insert(args.end(), bins.begin(), bins.end());
    if (a.clock) args.insert(args.end(), {"--clock", *a.clock});
    if (a.python) args.insert(args.end(), {"--python", *a.python});
    if (a.runner) args.insert(args.end(), {"--runner", *a.runner});
    fs::path tool = exePath(programDir(), "mg_evidence");
    if (!a.testRunner.empty()) {
        tool = pathFromUtf8(a.testRunner.front());
        args.insert(args.begin(), a.testRunner.begin() + 1, a.testRunner.end());
    }
    // the child starts through mg_evidence_poll exec, which gives it evidence.py's 7200 s timeout (FR-004); the launch
    // spec and the two output files live in a temporary folder outside the run folder (never bundle content)
    std::error_code ec;
    static std::atomic<unsigned> serial{0};
    const fs::path tmp = fs::temp_directory_path(ec) /
                         ("mg-run-all-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                          "-" + std::to_string(serial++) + "-" + eid);
    fs::create_directories(tmp, ec);
    mg::Json argv = mg::Json::array();
    argv.push(mg::Json(pathToUtf8(tool)));
    for (const auto& x : args) argv.push(mg::Json(x));
    mg::Json spec = mg::Json::object();
    spec["argv"] = argv;
    spec["cwd"] = mg::Json(pathToUtf8(a.root));
    spec["stdout"] = mg::Json(pathToUtf8(tmp / "stdout.bin"));
    spec["stderr"] = mg::Json(pathToUtf8(tmp / "stderr.bin"));
    spec["timeout"] = mg::Json(a.entryTimeout);
    const fs::path poller = exePath(programDir(), "mg_evidence_poll");
    const bool specOk = writeBytes(tmp / "launch.json", dumps(spec, Form::Pretty));
    const ProcResult p = specOk ? runProgram(pathToUtf8(poller), {"exec", "--spec", pathToUtf8(tmp / "launch.json")}, a.root)
                                : ProcResult{};
    const auto report = specOk && p.rc == 0 ? parseJson(p.out) : std::nullopt;
    if (!specOk || p.rc != 0 || !report || !report->isObject()) {
        r.startError = pathToUtf8(tool.filename()) + " could not be started" +
                       (specOk && p.rc != -1 ? " (mg_evidence_poll exit " + std::to_string(p.rc) + ")" : "");
    } else if ((*report)["exit_code"].isNumber()) {
        r.code = static_cast<int>((*report)["exit_code"].asInt());
        fs::create_directories(r.folder, ec);
        writeBytes(r.folder / "runner.log", readBytes(tmp / "stdout.bin").value_or("") + "\n--- stderr ---\n" +
                                                readBytes(tmp / "stderr.bin").value_or(""));
    } else {
        r.timedOut = true;  // evidence.py: TimeoutExpired, code None, no runner.log
    }
    fs::remove_all(tmp, ec);
    r.res = readJson(r.folder / "result.json");
    r.man = readJson(r.folder / "manifest.json");
    return r;
}

// evidence.py summarize_status plus the condition 10 census (missing required keys).
mg::Json summarizeStatus(const std::string& id, const EntryRun& r, std::vector<std::string>& missing) {
    mg::Json s = mg::Json::object();
    s["id"] = mg::Json(id);
    s["runner_exit"] = r.code ? mg::Json(static_cast<std::int64_t>(*r.code)) : mg::Json();
    const mg::Json res = r.res && r.res->isObject() ? *r.res : mg::Json::object();
    s["result_outcome"] = get(res, "outcome");
    s["reason"] = get(res, "reason");
    const mg::Json oc = s["result_outcome"];
    s["status"] = mg::Json((r.code && *r.code == 0 && oc.isString() && kDone.count(oc.asString())) ? "ran" : "failed");
    std::optional<std::string> keyMiss;
    if (r.res && r.res->isObject() && !member(*r.res, "outcome")) keyMiss = "outcome in " + folderName(id) + "/result.json";
    else if (r.man && r.man->isObject() && !member(*r.man, "songs")) keyMiss = "songs in " + folderName(id) + "/manifest.json";
    if (!r.code && !r.startError.empty()) {
        s["status"] = mg::Json("failed");
        s["reason"] = mg::Json("runner start failed: " + r.startError);
    } else if (keyMiss) {
        s["status"] = mg::Json("failed");
        s["reason"] = mg::Json("missing_key: " + *keyMiss);
        missing.push_back(*keyMiss);
    } else if (s["status"].asString() == "failed" && !truthy(s["reason"])) {
        s["reason"] = mg::Json(r.code ? "runner exit " + std::to_string(*r.code) : std::string("runner timeout"));
    }
    s["manifest_sha256"] = fileSha256(r.folder / "manifest.json") ? mg::Json(*fileSha256(r.folder / "manifest.json"))
                                                                  : mg::Json();
    s["folder"] = mg::Json(pathToUtf8(r.folder.filename()));
    s["songs"] = r.man && r.man->isObject() ? get(*r.man, "songs") : mg::Json();
    return s;
}

}  // namespace

// MG-4536: the full-rerun choice of the run being resumed, read from its plan.json; refused (exit 7) when plan.json is
// missing, not a JSON object, or holds a `rerun_all` that is not true or false. A plan.json without the field was
// written before the field existed: false.
namespace {
bool resumedRerunAll(const fs::path& runDir) {
    std::error_code ec;
    const fs::path f = runDir / "plan.json";
    const auto doc = fs::is_regular_file(f, ec) ? readJson(f) : std::nullopt;
    if (!doc || !doc->isObject())
        throw EvidenceError(kExitRefused, "evidence.refused.plan_unreadable",
                            "refused: the run folder's plan.json is missing or cannot be read, so the resume cannot know "
                            "whether the run was a full rerun; nothing was removed");
    const auto& m = doc->asObject();
    const auto it = m.find("rerun_all");
    if (it == m.end()) return false;
    if (!it->second.isBool())
        throw EvidenceError(kExitRefused, "evidence.refused.plan_unreadable",
                            "refused: rerun_all in the run folder's plan.json is neither true nor false; nothing was removed");
    return it->second.asBool();
}

// Which kind of run wrote a run folder (MG-5366, MG-5367): the first file that says registered, the first that says
// development, and the first part that says neither ("" = none). The marks and their order are in
// specs/5366-mg-5366-resume-keeps-run-folders/data-model.md and specs/5367-mg-5367-bin-root-resume-dev/data-model.md.
struct FolderKind {
    std::string registered, development, unknown;
    bool journalSaysDev = false;  // for the whole folder, whatever its parts say
};

// Reads only.
FolderKind folderKind(const fs::path& runDir, const std::string& journal) {
    FolderKind k;
    const auto first = [](std::string& slot, const std::string& file) {
        if (slot.empty()) slot = file;
    };
    const auto text = [](const std::optional<mg::Json>& doc, const char* name) {
        const auto* m = doc ? member(*doc, name) : nullptr;
        return m && m->isString() ? m->asString() : std::string();
    };
    std::size_t start = 0;
    while (start < journal.size()) {
        const auto end = std::min(journal.find('\n', start), journal.size());
        const auto rec = parseJson(std::string_view(journal).substr(start, end - start));
        start = end + 1;
        const std::string sum = text(rec, "checksum");
        if (sum.empty() || sum != checksumOf(*rec)) continue;  // a damaged record says nothing
        const std::string mode = text(rec, "mode");
        if (mode == "registered") first(k.registered, "journal.jsonl");
        if (mode == "dev") first(k.development, "journal.jsonl");
        k.journalSaysDev = k.journalSaysDev || mode == "dev";
    }
    std::error_code ec;
    const std::string summaryMode = text(readJson(runDir / "summary.json"), "mode");
    if (summaryMode == "registered") first(k.registered, "summary.json");
    else if (summaryMode == "dev") first(k.development, "summary.json");
    else if (fs::exists(runDir / "summary.json", ec)) first(k.unknown, "summary.json");
    // a self-check can be run later with development programs, so its "dev" says nothing about the run
    if (text(readJson(runDir / "selfcheck.json"), "mode") == "registered") first(k.registered, "selfcheck.json");
    std::vector<fs::path> folders;
    fs::directory_iterator it(runDir, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
        if (std::error_code dirError; it->is_directory(dirError) && pathToUtf8(it->path().filename()).starts_with("E-"))
            folders.push_back(it->path());
    if (ec) first(k.unknown, pathToUtf8(runDir.filename()));  // a folder that can't be listed isn't shown to be empty
    std::sort(folders.begin(), folders.end());
    for (const auto& folder : folders) {
        bool says = false;
        for (const fs::path& f : {folder / "result.json", folder / "manifest.json", run::stateFile(folder)}) {
            const std::string mode = text(readJson(f), "mode");
            if (mode == "registered") first(k.registered, relativeUtf8(f, runDir));
            if (mode == "dry") first(k.development, relativeUtf8(f, runDir));
            // each of the three that is there must say it (MG-5356): one that can't be read may be a registered run's
            else if (mode != "registered" && fs::exists(f, ec)) first(k.unknown, relativeUtf8(f, runDir));
            says = says || mode == "registered" || mode == "dry";
        }
        if (!says && k.unknown.empty() && !filesUnder(folder).empty()) k.unknown = pathToUtf8(folder.filename());
    }
    return k;
}

// A resume of `runDir` with the other kind of programs than its own is refused (exit 7), and so is one of a folder with
// results of both kinds. A --dev-bin resume is refused too when the kind can't be told and an entry's files or a summary could
// be lost. A folder without a journal keeps the answer of the checks after it.
void refuseOtherKind(const fs::path& runDir, bool withBinRoot) {
    const auto journal = readBytes(runDir / "journal.jsonl");
    if (!journal) return;
    const FolderKind k = folderKind(runDir, *journal);
    const auto refuse = [](const std::string& why) {
        throw EvidenceError(kExitRefused, "evidence.refused.resume_mode", "refused: " + why);
    };
    // Owner wording (MG-5366 and MG-5367, draft).
    if (!k.registered.empty() && !k.development.empty())
        refuse("this run folder holds results of a registered run (" + k.registered + ") and of a development run (" + k.development +
               "), so it can't be resumed. Nothing was changed. Start a new run folder.");
    if (withBinRoot && !k.development.empty())
        refuse("this run folder belongs to a development run (" + k.development + "). Resuming it with --bin-root would count its "
               "results as registered ones. Nothing was changed. Resume it with --dev-bin, or start a new run folder.");
    if (!withBinRoot && !k.registered.empty())
        refuse("this run folder belongs to a registered run (" + k.registered + "). Resuming it with --dev-bin would remove its records. "
               "Nothing was changed. Resume it with --bin-root, or start a new run folder.");
    if (!withBinRoot && !k.journalSaysDev && !k.unknown.empty())
        refuse(k.unknown + " doesn't say whether this run was a registered one, so resuming it with --dev-bin could remove its records. "
                         "Nothing was changed. Start a new run folder.");
}
}  // namespace

// evidence.py run_all(); `missing` collects the condition 10 keys (exit 5 after the summary).
mg::Json runAll(const RunAllOptions& a, const mg::Json& reg, std::vector<std::string>& missing) {
    std::error_code ec;
    // MG-1334: a profile that names a spend stream holds that stream's run lock for the whole run-all, taken before the
    // preflight and before anything is written; its entries run with --stream-held yes (they never take it themselves)
    const auto streamLock = takeStreamLock(a.profile, false);
    if (a.binRoot) {
        // owner decision 97: a registered start or resume passes the shared preflight before anything is written
        RunPreflightOptions o;
        o.base.binRoot = fs::absolute(*a.binRoot).lexically_normal();
        if (a.cleanroomRecord) o.base.cleanroomRecord = fs::absolute(*a.cleanroomRecord).lexically_normal();
        o.phase = a.resume ? "resume" : "start";
        if (a.resume) o.runDir = fs::absolute(*a.resume).lexically_normal();
        o.revision = a.revision;
        o.profile = a.profile;
        o.spendJournal = a.spendJournal;
        o.legacy = !a.revision && !a.profile;
        std::vector<std::string> notes;
        const auto r = sharedRunChecks(a.root, o, &notes);
        for (const auto& n : notes) std::fprintf(stderr, "mg_evidence run-all: note: %s\n", n.c_str());
        std::fflush(stderr);
        if (r) throw EvidenceError(kExitRefused, "evidence.refused." + r->code, "refused: " + r->reason);
    }
    // MG-5366, MG-5367: before anything in the run folder changes
    if (a.resume) refuseOtherKind(fs::absolute(*a.resume).lexically_normal(), a.binRoot.has_value());
    // MG-4536: a resume plans with the stopped run's own full-rerun choice (plan.json `rerun_all`, absent = false), so a
    // stopped --rerun-all run keeps its plan and its finished entries; a choice that cannot be read is refused here,
    // before the journal is opened and before anything in the run folder is removed or written.
    bool rerunAll = a.rerunAll;
    if (a.resume) rerunAll = resumedRerunAll(fs::absolute(*a.resume).lexically_normal());
    const mg::Json p = plan(a.root, reg, a.only, rerunAll, a.skips);
    fs::path out;
    if (a.resume) {
        out = fs::absolute(*a.resume).lexically_normal();
        if (!fs::is_regular_file(out / "journal.jsonl", ec))
            throw EvidenceError(kExitIo, "evidence.io.journal", pathToUtf8(out.filename()) + " has no journal.jsonl");
        // MG-3811: the folder would carry an older record of an entry this run leaves out into the bundle
        for (const auto& [id, skip] : a.skips)
            if (fs::exists(out / folderName(id), ec))
                throw EvidenceError(kExitRefused, "evidence.refused.skipped_record",
                                    "refused: the run folder holds a record of " + id + ", which a full run skips now (" +
                                        skip.reason + "); start a new run folder");
    } else {
        // MG-769 amendment 001: HEAD read only from the root's own repository ("nogit" otherwise)
        const ProcResult h = notOwnGitTree(a.root) ? ProcResult{} : runGit(a.root, {"rev-parse", "--short=10", "HEAD"});
        std::string head = h.rc == 0 ? h.out : std::string();
        while (!head.empty() && (head.back() == '\n' || head.back() == '\r' || head.back() == ' ')) head.pop_back();
        if (head.empty()) head = "nogit";
        if (a.out) {
            out = fs::absolute(*a.out).lexically_normal();
        } else {
            const fs::path base = a.root / pathFromUtf8(kPipelineOut);
            int n = 1;
            while (fs::exists(base / (head + "-" + std::to_string(n)), ec)) ++n;
            out = base / (head + "-" + std::to_string(n));
        }
        if (fs::exists(out, ec) && !fs::is_empty(out, ec))
            throw EvidenceError(kExitIo, "evidence.io.out", "output folder " + pathToUtf8(out.filename()) + " exists and is not empty");
        fs::create_directories(out, ec);
        if (!writeBytes(out / "journal.jsonl", ""))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot create journal.jsonl");
    }
    Journal journal(out, a.resume.has_value(), !a.noVerify);
    journal.mode = a.binRoot ? "registered" : "dev";
    if (journal.stale) {
        mg::Json s = mg::Json::object();
        s["schema"] = mg::Json(kSummarySchema);
        s["run_id"] = mg::Json(pathToUtf8(out.filename()));
        s["outcome"] = mg::Json("stale_journal");
        s["reason"] = mg::Json(*journal.stale);
        return s;
    }
    std::ofstream log(out / "run.log", std::ios::binary | std::ios::app);
    auto note = [&](const std::string& msg) {
        log << utcNow() << ' ' << msg << '\n';
        log.flush();
    };
    if (a.resume) {
        std::vector<fs::path> tmps;
        for (const auto& f : filesUnder(out))
            if (pathToUtf8(f.filename()).size() >= 4 && pathToUtf8(f).ends_with(".tmp")) tmps.push_back(f);
        std::sort(tmps.begin(), tmps.end());
        for (const auto& t : tmps) {
            fs::remove(t, ec);
            journal.rec["removed"].push(mg::Json(relativeUtf8(t, out)));
        }
        std::string msg = "resume: " + std::to_string(journal.rec["records"].asInt()) + " journal records";
        for (const auto& d : journal.rec["deviations"].asArray()) msg += "; " + d.asString();
        note(msg);
    }
    const std::string registrySha = fileSha256Lf(a.registryPath).value_or("");
    const std::string planBytes = dumps(p, Form::Pretty);
    const fs::path fm = a.root / pathFromUtf8(kFixtureManifestFile);
    mg::Json base = mg::Json::object();
    base["registry_sha256"] = mg::Json(registrySha);
    const auto expSha = fileSha256Lf(a.root / pathFromUtf8(kExperimentsFile));
    base["experiments_sha256"] = expSha ? mg::Json(*expSha) : mg::Json();
    const auto fmSha = fs::is_regular_file(fm, ec) ? fileSha256Lf(fm) : std::nullopt;
    base["fixture_manifest_sha256"] = fmSha ? mg::Json(*fmSha) : mg::Json();
    if (!a.skips.empty()) {  // MG-3811: a resumed run plans again when the skipped entries changed
        mg::Json skipped = mg::Json::object();
        for (const auto& [id, skip] : a.skips) skipped[id] = mg::Json(skip.reason);
        base["skipped"] = skipped;
    }
    std::string inp = stageInputs("plan", base, mg::Json::array());
    mg::Json planOut = mg::Json::object();
    planOut["plan.json"] = mg::Json(sha256(planBytes));
    if (!journal.reuse("plan", inp)) {
        journal.rerun("plan");
        journal.append("start", "plan", inp);
        if (!atomicWrite(out / "plan.json", planBytes)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write plan.json");
        journal.append("done", "plan", inp, &planOut);
    }
    base = mg::Json::object();
    base["registry_sha256"] = mg::Json(registrySha);
    base["plan_sha256"] = mg::Json(sha256(planBytes));
    std::map<std::string, mg::Json> produced;
    produced["plan"] = planOut;
    std::vector<std::string> bins;
    if (a.binRoot) {
        bins = {"--bin-root", pathToUtf8(fs::absolute(*a.binRoot).lexically_normal())};
        if (a.cleanroomRecord)
            bins.insert(bins.end(), {"--cleanroom-record", pathToUtf8(fs::absolute(*a.cleanroomRecord).lexically_normal())});
        if (a.revision) bins.insert(bins.end(), {"--revision", *a.revision});
        if (a.profile) bins.insert(bins.end(), {"--profile", pathToUtf8(fs::absolute(*a.profile).lexically_normal())});
        if (streamLock) bins.insert(bins.end(), {"--stream-held", "yes"});  // MG-1334
        if (a.spendJournal)
            bins.insert(bins.end(), {"--spend-journal", pathToUtf8(fs::absolute(*a.spendJournal).lexically_normal())});
    } else {
        bins = {"--dev-bin", pathToUtf8(fs::absolute(*a.devBin).lexically_normal())};
    }
    SelfcheckOptions so;
    so.devBin = a.devBin;
    so.binRoot = a.binRoot;
    so.cleanroomRecord = a.cleanroomRecord;
    so.probeCmd = a.probeCmd;
    const std::vector<mg::Json> pre = selfcheckPreflight(a.root, reg, so, out);
    std::vector<mg::Json> blocking;
    std::vector<std::string> failedNames;
    for (const auto& c : pre) {
        if (c["status"].asString() != "fail") continue;
        failedNames.push_back(c["check"].asString());
        const bool hashesOnly = c["check"].asString() == "entry_hashes" && get(c["observed"], "problems").asInt(-1) == 0;
        if (!hashesOnly) blocking.push_back(c);
    }
    const bool preOk = blocking.empty();
    note(preOk ? std::string("preflight pass") : "preflight failed: " + joinS(failedNames, ", "));
    std::map<std::string, mg::Json> status, rows;
    std::vector<std::string> order, pending;
    for (const auto& r : p["entries"].asArray()) {
        rows[r["id"].asString()] = r;
        pending.push_back(r["id"].asString());
    }
    for (const auto& o : p["order"].asArray()) order.push_back(o.asString());
    while (!pending.empty()) {
        std::vector<std::string> wave;
        for (const auto& e : pending) {
            bool ready = true;
            for (const auto& d : depsOf(rows[e])) ready = ready && status.count(d);
            if (ready && static_cast<int>(wave.size()) < a.jobs) wave.push_back(e);
        }
        if (wave.empty()) break;
        for (const auto& e : wave) pending.erase(std::find(pending.begin(), pending.end(), e));
        std::vector<std::string> todo;
        for (const auto& eid : wave) {
            const mg::Json& r = rows[eid];
            std::vector<std::string> failedDeps;
            for (const auto& d : depsOf(r)) {
                const std::string st = status[d]["status"].asString();
                if (st != "ran" && st != "reused") failedDeps.push_back(d);
            }
            const std::string dec = r["decision"].asString();
            mg::Json s = mg::Json::object();
            s["id"] = mg::Json(eid);
            if (const auto skip = a.skips.find(eid); skip != a.skips.end()) {
                s["status"] = mg::Json("not_run");
                s["reason"] = mg::Json(skip->second.reason);
                s["skipped"] = mg::Json(true);
                if (!skip->second.dependencies.empty()) s["skipped_dependencies"] = strArray(skip->second.dependencies);
            } else if (!preOk) {
                s["status"] = mg::Json("not_run");
                s["reason"] = mg::Json("preflight failed (selfcheck.json)");
            } else if (dec == "entry_hash_mismatch" || dec == "not_run") {
                s["status"] = mg::Json(dec);
                s["reason"] = r["reason"];
            } else if (!failedDeps.empty()) {
                s["status"] = mg::Json("blocked_by");
                s["blocked_by"] = strArray(failedDeps);
                s["reason"] = mg::Json("depends on " + joinS(failedDeps, ", "));
            } else if (dec == "reuse") {
                s["status"] = mg::Json("reused");
                s["reason"] = r["reason"];
                s["reuse"] = r["reuse"];
            } else {
                todo.push_back(eid);
                continue;
            }
            status[eid] = s;
        }
        std::vector<std::pair<std::string, std::string>> launch;
        for (const auto& eid : todo) {
            const fs::path folder = out / folderName(eid);
            mg::Json up = mg::Json::array();
            up.push(produced["plan"]);
            for (const auto& d : depsOf(rows[eid])) up.push(produced.count(d) ? produced[d] : mg::Json::object());
            const std::string in = stageInputs(eid, base, up);
            if (auto rec = journal.reuse(eid, in, &folder)) {
                status[eid] = (*rec)["status"];
                produced[eid] = (*rec)["outputs"];
                note(eid + " reused from the journal");
                continue;
            }
            journal.rerun(eid);
            if (fs::exists(folder, ec)) {
                fs::remove_all(folder, ec);
                journal.rec["removed"].push(mg::Json(pathToUtf8(folder.filename()) + "/"));
            }
            journal.append("start", eid, in);
            note("start " + eid);
            launch.emplace_back(eid, in);
        }
        std::vector<std::future<EntryRun>> futs;
        for (const auto& [eid, in] : launch)
            futs.push_back(std::async(std::launch::async, [&a, eid = eid, &out, &bins] { return runEntry(a, eid, out, bins); }));
        for (std::size_t i = 0; i < launch.size(); ++i) {
            const auto& [eid, in] = launch[i];
            const EntryRun r = futs[i].get();
            mg::Json s = summarizeStatus(eid, r, missing);
            const mg::Json reuse = get(rows[eid], "reuse");
            if (truthy(get(reuse, "field"))) s["rerun_because"] = get(reuse, "reason");
            status[eid] = s;
            produced[eid] = outputsOf(out, filesUnder(r.folder));
            journal.append("done", eid, in, &produced[eid], &status[eid]);
            note("end " + eid + " exit " + (r.code ? std::to_string(*r.code) : std::string("None")) + " status " +
                 s["status"].asString());
        }
        for (const auto& eid : wave)
            if (std::find(todo.begin(), todo.end(), eid) == todo.end()) note(eid + " " + status[eid]["status"].asString());
    }
    mg::Json entries = mg::Json::array();
    for (const auto& e : order) entries.push(status[e]);
    std::function<bool(const std::string&)> failure = [&](const std::string& eid) {
        const mg::Json& s = status[eid];
        if (s["status"].asString() == "failed") return true;
        if (s["status"].asString() != "blocked_by") return false;
        for (const auto& d : s["blocked_by"].asArray())
            if (failure(d.asString())) return true;
        return false;
    };
    // MG-3811: every row left out on purpose: skipped, not run for its cost class, or blocked only by such rows
    std::set<std::string> leftOut;
    for (const auto& eid : order) {  // dependencies come first
        const mg::Json& s = status[eid];
        const std::string st = s["status"].asString();
        bool on = a.skips.count(eid) > 0 || (preOk && st == "not_run");
        if (st == "blocked_by") {
            on = true;
            for (const auto& d : s["blocked_by"].asArray()) on = on && leftOut.count(d.asString()) > 0;
        }
        if (on) leftOut.insert(eid);
    }
    mg::Json upstream = mg::Json::array();
    upstream.push(produced["plan"]);
    for (const auto& k : order)
        if (produced.count(k)) upstream.push(produced[k]);
    inp = stageInputs("summary", base, upstream);
    mg::Json summary;
    const std::vector<fs::path> sumFiles = {out / "summary.json", out / "selfcheck.json"};
    if (journal.reuse("summary", inp)) {
        summary = readJson(out / "summary.json").value_or(mg::Json());
    } else {
        journal.rerun("summary");
        journal.append("start", "summary", inp);
        const std::vector<mg::Json> post = selfcheckPostflight(a.root, out, entries);
        mg::Json checks = mg::Json::array();
        bool anyFail = !blocking.empty();
        for (const auto& c : pre) checks.push(c);
        for (const auto& c : post) {
            checks.push(c);
            anyFail = anyFail || c["status"].asString() == "fail";
        }
        bool checksFail = false;
        for (const auto& c : checks.asArray()) checksFail = checksFail || c["status"].asString() == "fail";
        mg::Json doc = mg::Json::object();
        doc["schema"] = mg::Json(kSelfcheckSchema);
        doc["phase"] = mg::Json("all");
        doc["mode"] = mg::Json(a.binRoot ? "registered" : "dev");
        doc["checks"] = checks;
        doc["outcome"] = mg::Json(checksFail ? "selfcheck_failed" : "pass");
        bool mismatch = false, failedAny = false;
        for (const auto& s : entries.asArray()) {
            mismatch = mismatch || s["status"].asString() == "entry_hash_mismatch";
            failedAny = failedAny || failure(s["id"].asString());
        }
        const std::string outcome = anyFail ? "selfcheck_failed" : mismatch ? "entry_hash_mismatch"
                                                                 : failedAny ? "run_failed" : "complete";
        const fs::path rootN = fs::absolute(a.root).lexically_normal();
        const std::string relOut = relativeUtf8(out, rootN);
        const bool inside = relOut != pathToUtf8(out) && relOut.rfind("..", 0) != 0;
        summary = mg::Json::object();
        summary["schema"] = mg::Json(kSummarySchema);
        summary["run_id"] = mg::Json(pathToUtf8(out.filename()));
        summary["out"] = mg::Json(inside ? relOut : pathToUtf8(out.filename()));
        summary["outcome"] = mg::Json(outcome);
        summary["mode"] = mg::Json(a.binRoot ? "registered" : "dev");
        summary["only"] = a.only ? mg::Json(*a.only) : mg::Json();
        summary["rerun_all"] = mg::Json(rerunAll);  // MG-4536: the value the plan used
        summary["registry_sha256"] = mg::Json(registrySha);
        summary["plan_sha256"] = mg::Json(sha256(planBytes));
        summary["selfcheck"] = doc["outcome"];
        mg::Json counts = mg::Json::object();
        for (const char* k : {"ran", "reused", "not_run", "failed", "blocked_by", "entry_hash_mismatch"}) {
            std::int64_t n = 0;
            for (const auto& s : entries.asArray()) n += s["status"].asString() == k;
            counts[k] = mg::Json(n);
        }
        summary["counts"] = counts;
        if (!a.skips.empty()) summary["coverage"] = coverage::of(entries, leftOut);  // MG-3811
        summary["entries"] = entries;
        if (!atomicWrite(out / "selfcheck.json", dumps(doc, Form::Pretty)) ||
            !atomicWrite(out / "summary.json", dumps(summary, Form::Pretty)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write summary.json");
        const mg::Json outs = outputsOf(out, sumFiles);
        journal.append("done", "summary", inp, &outs);
    }
    produced["summary"] = outputsOf(out, sumFiles);
    note("outcome " + pyStr(get(summary, "outcome")));
    log.close();
    if (a.resume && !atomicWrite(out / "resume.json", dumps(journal.rec, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write resume.json");
    upstream.push(produced["summary"]);
    inp = stageInputs("bundle", base, upstream);
    if (!journal.reuse("bundle", inp)) {
        journal.rerun("bundle");
        journal.append("start", "bundle", inp);
        bundleWrite(out, out / "bundle.zip");
        const mg::Json outs = outputsOf(out, {out / "bundle.zip", out / "bundle-manifest.json"});
        journal.append("done", "bundle", inp, &outs);
    }
    if (a.resume && !atomicWrite(out / "resume.json", dumps(journal.rec, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write resume.json");
    return summary;
}

namespace {

std::string upperId(std::string s) {  // a.only.upper().replace("E-", "E")
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s.compare(i, 2, "E-") == 0) {
            out += 'E';
            ++i;
        } else {
            out += s[i];
        }
    }
    return out;
}

}  // namespace

Command runAllCommand() {
    Command c;
    c.name = "run-all";
    c.summary = "run every registered entry in dependency order with the journal (evidence.py run-all)";
    c.schema = kSummarySchema;
    c.usage = "[--root DIR] [--registry FILE] [--out DIR | --resume DIR] [--only Exx] [--bin-root DIR [--cleanroom-record FILE] | --dev-bin DIR] "
              "[--clock T] [--jobs N] [--dry-run] [--rerun-all] [--python EXE] [--runner FILE] [--revision REV] [--profile FILE] "
              "[--spend-journal FILE] [--status-records FILE] [--sealed-list FILE]";
    c.valueOptions = {"root", "registry", "out", "only", "bin-root", "dev-bin", "clock", "resume", "jobs", "python",
                      "runner", "test-pause-file", "test-pause-at", "test-probe-cmd", "test-runner",
                      "test-entry-timeout", "cleanroom-record", "revision", "profile", "spend-journal",
                      "status-records", "sealed-list"};
    c.flagOptions = {"dry-run", "rerun-all", "test-no-verify"};
    c.run = [](const Args& args) {
        RunAllOptions a;
        a.root = fs::absolute(pathFromUtf8(args.value("root").value_or("."))).lexically_normal();
        a.registryPath = args.value("registry") ? fs::absolute(pathFromUtf8(*args.value("registry"))).lexically_normal()
                                                : a.root / pathFromUtf8(kRegistryFile);
        if (auto v = args.value("out")) a.out = pathFromUtf8(*v);
        if (auto v = args.value("resume")) a.resume = pathFromUtf8(*v);
        if (auto v = args.value("bin-root")) a.binRoot = pathFromUtf8(*v);
        if (auto v = args.value("dev-bin")) a.devBin = pathFromUtf8(*v);
        if (auto v = args.value("cleanroom-record")) a.cleanroomRecord = pathFromUtf8(*v);
        a.revision = args.value("revision");
        if (auto v = args.value("profile")) a.profile = pathFromUtf8(*v);
        if (auto v = args.value("spend-journal")) a.spendJournal = pathFromUtf8(*v);
        a.clock = args.value("clock");
        a.probeCmd = args.value("test-probe-cmd");
        a.python = args.value("python");
        if (!a.python)
            if (auto env = mg::platform::getEnv("MG_EVIDENCE_PYTHON"); env && !env->empty()) a.python = *env;
        a.runner = args.value("runner");
        if (auto t = args.value("test-entry-timeout")) {
            try {
                a.entryTimeout = std::stod(*t);
            } catch (const std::exception&) {
                throw EvidenceError(kExitUsage, "evidence.usage.argument", "--test-entry-timeout: not a number");
            }
        }
        if (auto t = args.value("test-runner")) {
            const auto doc = parseJson(*t);
            if (!doc || !doc->isArray() || doc->asArray().empty())
                throw EvidenceError(kExitUsage, "evidence.usage.argument", "--test-runner must be a JSON list");
            for (const auto& x : doc->asArray()) a.testRunner.push_back(x.asString());
        }
        a.rerunAll = args.flag("rerun-all");
        a.noVerify = args.flag("test-no-verify");
        auto intOf = [](const std::string& s, const char* what) {
            try {
                std::size_t pos = 0;
                const long long v = std::stoll(s, &pos);
                if (pos != s.size()) throw std::invalid_argument(what);
                return v;
            } catch (const std::exception&) {
                throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("--") + what + ": not an integer");
            }
        };
        if (auto v = args.value("jobs")) a.jobs = static_cast<int>(intOf(*v, "jobs"));
        const long long pauseAt = args.value("test-pause-at") ? intOf(*args.value("test-pause-at"), "test-pause-at") : 0;
        if (auto f = args.value("test-pause-file")) installPauseHook(pathFromUtf8(*f), pauseAt);
        if (a.jobs < 1 || a.jobs > kMaxJobs)
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--jobs must be 1.." + std::to_string(kMaxJobs));
        if (a.binRoot && a.devBin)
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--bin-root and --dev-bin exclude each other");
        if (a.resume && (a.out || args.flag("dry-run") || a.rerunAll))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--resume excludes --out, --dry-run and --rerun-all");
        const mg::Json reg = loadRegistry(a.registryPath);
        std::set<std::string> ids;
        for (const auto& e : reg["entries"].asArray()) ids.insert(e["id"].asString());
        if (auto o = args.value("only")) {
            if (!ids.count(upperId(*o)))
                throw EvidenceError(kExitUsage, "evidence.usage.argument", "--only " + *o + ": not a registered entry");
            a.only = upperId(*o);
        }
        if (!args.flag("dry-run") && (a.binRoot || a.devBin)) {
            // MG-2084: refuse the closure of a named entry that holds a sealed or paid one before anything is written or
            // started (new runs and --resume alike), reading only the status records; no option overrides it. MG-3811:
            // a run of the full set leaves such entries and what depends on them out and says so. Without --dev-bin or
            // --bin-root nothing can start, so the usage error below (exit 2) comes first, as before the guard.
            std::optional<fs::path> named;
            if (auto v = args.value("status-records")) named = fs::absolute(pathFromUtf8(*v)).lexically_normal();
            std::optional<fs::path> sealedList;
            if (auto v = args.value("sealed-list")) sealedList = fs::absolute(pathFromUtf8(*v)).lexically_normal();
            const guard::StatusRecords records = guard::loadGuardInputs(a.root, named, sealedList);
            std::map<std::string, mg::Json> byId;
            for (const auto& e : reg["entries"].asArray()) byId[e["id"].asString()] = e;
            if (a.only) {
                std::set<std::string> keep;
                std::vector<std::string> todo = {*a.only};
                while (!todo.empty()) {
                    const std::string e = todo.back();
                    todo.pop_back();
                    if (keep.insert(e).second)
                        for (const auto& d : depsOf(byId[e])) todo.push_back(d);
                }
                std::vector<std::string> closure;
                for (const auto& e : registryOrder(reg))
                    if (keep.count(e)) closure.push_back(e);
                guard::refuseSealedOrPaid(records, closure, "the run-all closure");
            } else {
                std::vector<std::pair<std::string, std::vector<std::string>>> order;
                for (const auto& e : registryOrder(reg)) order.emplace_back(e, depsOf(byId[e]));
                a.skips = guard::skipsOfFullSet(records, order);
            }
        }
        const mg::Json result = checkRegistry(a.root, reg);
        Outcome out;
        if (result["outcome"].isString() && result["outcome"].asString() == "selfcheck_failed") {
            mg::Json d = result;
            d["schema"] = mg::Json(kSummarySchema);
            d["entries_run"] = mg::Json(std::int64_t{0});
            out = Outcome::ok(d);
        } else if (args.flag("dry-run")) {
            out = Outcome::ok(plan(a.root, reg, a.only, a.rerunAll));
        } else {
            if (!a.binRoot && !a.devBin)
                throw EvidenceError(kExitUsage, "evidence.usage.argument",
                                    "run-all needs --dev-bin (development runs) or --bin-root (evidence build)");
            std::vector<std::string> missing;
            out = Outcome::ok(runAll(a, reg, missing));
            if (!missing.empty()) {
                out.exit = kExitValidation;
                std::fprintf(stderr, "error: technical_failure: missing_key %s\n", missing.front().c_str());
            }
        }
        out.text = dumps(out.result, Form::Pretty);
        return out;
    };
    return c;
}

}  // namespace mgevidence::runall
