// `mg_evidence cleanroom` (MG-953): scripts/experiments/evidence.py cleanroom, cleanroom_presets,
// cleanroom_build, checkout_state, step and cleanroom_main in C++. Compare mode is MG-910's compare report; commit mode
// checks the commit out into a fresh detached worktree under out/cleanroom, builds it (registered mode) or takes
// --dev-bin, runs `mg_evidence run-all` there, bundles, compares with the reference and removes the worktree, unless a
// song would be lost with it (MG-4730: `worktree_kept` says why; the outcome of the comparison stays).
// Children start through mg_evidence_poll exec with evidence.py's timeouts (600 s for the worktree steps, 7200 s
// otherwise). Declared differences (equivalence.md): the pipeline driver is mg_evidence run-all (the clean room's own
// built mg_evidence in registered mode, copied to <run>/driver; the calling one in development mode) and mg_evidence is
// added to the build targets; the root defaults to the current directory. Portable standard C++; no Qt, no network.
#include "bundle.h"
#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "files.h"
#include "midigenesis/core/platform.h"
#include "proc.h"
#include "refusals.h"
#include "status_guard.h"
#include "worktree_check.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <map>
#include <set>
#include <chrono>
#include <ctime>
#include <sstream>

namespace mgevidence {

namespace {

constexpr const char* kEvidenceBuild = "docs/lab/engineering/rounds/round6/evidence-build.json";
constexpr const char* kCleanroomDir = "out/cleanroom";
constexpr const char* kUsage =
    "cleanroom needs --reference and exactly one of --candidate and --commit (--dev-bin only with --commit)";

fs::path absPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }

fs::path resolved(const fs::path& p) {
    std::error_code ec;
    const fs::path r = fs::weakly_canonical(fs::absolute(p), ec);
    return ec ? fs::absolute(p).lexically_normal() : r;
}

bool sameComponent(const fs::path& a, const fs::path& b) {
    std::string x = pathToUtf8(a), y = pathToUtf8(b);
    if (mg::platform::kWindows) {
        auto low = [](std::string s) {
            for (char& c : s)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return s;
        };
        return low(x) == low(y);
    }
    return x == y;
}

// evidence.py rel_to: Path(p).resolve().relative_to(root).as_posix(), else "<external>/<name>"
std::string relTo(const fs::path& root, const std::string& p) {
    const fs::path full = resolved(pathFromUtf8(p));
    auto it = full.begin();
    for (auto r = root.begin(); r != root.end(); ++r, ++it)
        if (it == full.end() || !sameComponent(*r, *it)) return "<external>/" + pathToUtf8(full.filename());
    std::string rel;
    for (; it != full.end(); ++it) rel += (rel.empty() ? "" : "/") + pathToUtf8(*it);
    return rel.empty() ? "." : rel;
}

// run_experiment.git: stdout when git exits 0, else "" (evidence.py's `git(...) or ""`)
std::string gitOut(const fs::path& root, const std::vector<std::string>& args) {
    const ProcResult r = runGit(root, args);
    return r.rc == 0 ? crlfToLf(r.out) : std::string();
}

[[maybe_unused]] std::vector<std::string> splitWs(const std::string& s) {
    std::istringstream in(s);
    std::vector<std::string> out;
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < s.size()) {
        std::size_t end = s.find_first_of("\r\n", start);
        if (end == std::string::npos) end = s.size();
        out.push_back(s.substr(start, end - start));
        start = end + (end + 1 < s.size() && s[end] == '\r' && s[end + 1] == '\n' ? 2 : 1);
    }
    return out;
}

mg::Json strings(std::vector<std::string> v, bool sort) {
    if (sort) std::sort(v.begin(), v.end());
    mg::Json a = mg::Json::array();
    for (auto& s : v) a.push(mg::Json(s));
    return a;
}

// evidence.py checkout_state
mg::Json checkoutState(const fs::path& root) {
    mg::Json s = mg::Json::object();
    std::string head = gitOut(root, {"rev-parse", "HEAD"});
    while (!head.empty() && std::isspace(static_cast<unsigned char>(head.back()))) head.pop_back();
    while (!head.empty() && std::isspace(static_cast<unsigned char>(head.front()))) head.erase(head.begin());
    s["head"] = mg::Json(head);
    // `git branch --list --format=%(refname)`: the process helper refuses '%' on Windows, so the same refnames come
    // from `git show-ref --heads` (second field of each line)
    std::vector<std::string> branches;
    for (const auto& ln : splitLines(gitOut(root, {"show-ref", "--heads"}))) {
        const auto sp = ln.find(' ');
        if (sp != std::string::npos) branches.push_back(ln.substr(sp + 1));
    }
    s["branches"] = strings(branches, true);
    std::vector<std::string> wts;
    for (const auto& ln : splitLines(gitOut(root, {"worktree", "list", "--porcelain"})))
        if (ln.rfind("worktree ", 0) == 0) wts.push_back(relTo(root, ln.substr(9)));
    s["worktrees"] = strings(wts, true);
    s["status"] = strings(splitLines(gitOut(root, {"status", "--porcelain"})), false);
    return s;
}

// evidence.py step: append {name, exit_code}; -1 when the start fails or the timeout ends it
bool step(mg::Json& steps, const std::string& name, const std::vector<std::string>& argv, const fs::path& cwd,
          double timeout = 7200) {
    const TimedResult r = runTimed(argv, cwd, timeout);
    mg::Json s = mg::Json::object();
    s["name"] = mg::Json(name);
    s["exit_code"] = mg::Json(static_cast<std::int64_t>(r.exit ? *r.exit : -1));
    steps.push(s);
    return r.exit && *r.exit == 0;
}

void pushStep(mg::Json& steps, const std::string& name, int code) {
    mg::Json s = mg::Json::object();
    s["name"] = mg::Json(name);
    s["exit_code"] = mg::Json(static_cast<std::int64_t>(code));
    steps.push(s);
}

std::string str(const mg::Json& j) { return j.isString() ? j.asString() : std::string(); }

// evidence.py cleanroom_presets (chore C43): (configure preset, build preset), or two empty strings
std::pair<std::string, std::string> cleanroomPresets(const mg::Json& rel, const mg::Json& presets) {
    std::map<std::string, mg::Json> builds;
    std::set<std::string> configures;
    if (presets.isObject() && presets["buildPresets"].isArray())
        for (const auto& b : presets["buildPresets"].asArray())
            if (b.isObject()) builds[str(b["name"])] = b["configurePreset"];
    if (presets.isObject() && presets["configurePresets"].isArray())
        for (const auto& c : presets["configurePresets"].asArray())
            if (c.isObject()) configures.insert(str(c["name"]));
    const std::string preset = str(rel["preset"]).empty() ? "windows-msvc" : str(rel["preset"]);
    const std::string named = str(rel["named_as"]).empty() ? "windows-msvc-release" : str(rel["named_as"]);
    if (auto it = builds.find(preset); it != builds.end()) return {str(it->second), preset};
    if (configures.count(preset) && builds.count(named) && str(builds[named]) == preset) return {preset, named};
    return {"", ""};
}

// evidence.py cleanroom_build plus the clean room's own mg_evidence (copied to <run>/driver)
std::optional<fs::path> cleanroomBuild(const fs::path& src, const fs::path& root, const fs::path& work, mg::Json& steps,
                                       fs::path& driver) {
    const auto record = readJson(root / pathFromUtf8(kEvidenceBuild));
    const mg::Json rec = record && record->isObject() ? *record : mg::Json::object();
    const mg::Json confs = rec["configurations"].isObject() ? rec["configurations"] : mg::Json::object();
    const mg::Json rel = confs["release"].isObject() ? confs["release"] : mg::Json::object();
    std::vector<std::string> clis;
    if (rel["clis"].isArray() && rel["clis"].size() > 0)
        for (const auto& c : rel["clis"].asArray()) clis.push_back(str(c));
    else
        clis = {"midigenesis", "midigenesis_studio_core"};
    const auto presetsDoc = readJson(src / "CMakePresets.json");
    const auto [configure, buildPreset] = cleanroomPresets(rel, presetsDoc ? *presetsDoc : mg::Json::object());
    if (configure.empty()) {
        pushStep(steps, "configure", kExitValidation);
        return std::nullopt;
    }
    if (!step(steps, "configure", {"cmake", "--preset", configure}, src)) return std::nullopt;
    std::string targets;
    for (const auto& c : clis) targets += " " + c;
    targets += " mg_evidence";
    std::vector<std::string> build;
    if (mg::platform::kWindows)
        build = {"cmd", "/c", "start /belownormal /wait /b cmake --build --preset " + buildPreset + " -j 8 --target" +
                                  targets + " & call exit %^errorlevel%"};
    else
        build = {"nice", "-n", "10", "cmake", "--build", "--preset", buildPreset, "-j", "8", "--target"};
    if (!mg::platform::kWindows) {
        for (const auto& c : clis) build.push_back(c);
        build.push_back("mg_evidence");
    }
    if (!step(steps, "build", build, src)) return std::nullopt;
    // the first target's Release folder (sorted rglob, parent named Release), as evidence.py
    std::vector<fs::path> found;
    std::error_code ec;
    const std::string exe = pathToUtf8(exePath(fs::path(), clis.front()).filename());
    for (fs::recursive_directory_iterator it(src / "build", ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && pathToUtf8(it->path().filename()) == exe &&
            pathToUtf8(it->path().parent_path().filename()) == "Release")
            found.push_back(it->path());
    std::sort(found.begin(), found.end());
    const fs::path ev = found.empty() ? fs::path() : found.front().parent_path() / exePath(fs::path(), "mg_evidence").filename();
    if (found.empty() || !fs::is_regular_file(ev, ec)) {
        pushStep(steps, "build_output", kExitIo);
        return std::nullopt;
    }
    fs::create_directories(work / "bin", ec);
    fs::copy(found.front().parent_path(), work / "bin" / "release", fs::copy_options::recursive, ec);
    fs::create_directories(work / "driver", ec);
    fs::copy_file(ev, work / "driver" / ev.filename(), ec);
    // mg_evidence starts its poller from its own folder
    const fs::path poll = found.front().parent_path() / exePath(fs::path(), "mg_evidence_poll").filename();
    if (fs::is_regular_file(poll, ec)) fs::copy_file(poll, work / "driver" / poll.filename(), ec);
    driver = work / "driver" / ev.filename();
    return work / "bin";
}

std::string utcStamp() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%dT%H%M%SZ", &tm);
    return buf;
}

struct Options {
    fs::path root;
    std::string reference, candidate, commit, devBin, reportDir;
};

// evidence.py cleanroom (commit mode); fills reportDir
mg::Json cleanroom(const Options& a, fs::path& reportDir) {
    const fs::path ref = resolved(pathFromUtf8(a.reference));
    std::error_code ec;
    if (!fs::is_regular_file(ref, ec))
        throw EvidenceError(kExitIo, "evidence.io.bundle", "reference bundle " + pathToUtf8(ref.filename()) + " missing");
    std::string sha = gitOut(a.root, {"rev-parse", "--verify", "--quiet", a.commit + "^{commit}"});
    while (!sha.empty() && std::isspace(static_cast<unsigned char>(sha.back()))) sha.pop_back();
    const std::string rid = "cleanroom-" + utcStamp() + "-" + (sha.empty() ? std::string("nocommit") : sha.substr(0, 10));
    const fs::path base = a.root / pathFromUtf8(kCleanroomDir);
    int n = 1;
    fs::path work = base / rid;
    while (fs::exists(work, ec) || fs::exists(base / (pathToUtf8(work.filename()) + "-report"), ec)) {
        ++n;
        work = base / (rid + "-" + std::to_string(n));
    }
    const fs::path src = work / "src";
    mg::Json doc = mg::Json::object();
    mg::Json steps = mg::Json::array();
    doc["mode"] = mg::Json(a.devBin.empty() ? "registered" : "dev");
    doc["commit"] = sha.empty() ? mg::Json() : mg::Json(sha);
    doc["worktree"] = mg::Json(relativeUtf8(work, a.root) + "/src");
    const mg::Json before = checkoutState(a.root);
    std::exception_ptr failure;  // evidence.py's try/finally: the cleanup always runs, then the error propagates
    try {
        fs::create_directories(work);
        bool ok = !sha.empty() &&
                  step(steps, "worktree_add", {"git", "-C", pathToUtf8(a.root), "worktree", "add", "--detach", pathToUtf8(src), sha},
                       a.root, 600);
        if (sha.empty()) pushStep(steps, "worktree_add", kExitUsage);
        if (ok) {
            std::vector<std::string> bins;
            fs::path driver = exePath(programDir(), "mg_evidence");
            if (!a.devBin.empty()) {
                bins = {"--dev-bin", pathToUtf8(resolved(pathFromUtf8(a.devBin)))};
            } else if (auto binRoot = cleanroomBuild(src, a.root, work, steps, driver)) {
                bins = {"--bin-root", pathToUtf8(*binRoot)};
            }
            const fs::path run = work / "run";
            std::vector<std::string> cmd = {pathToUtf8(driver), "run-all", "--root", pathToUtf8(src), "--out", pathToUtf8(run)};
            cmd.insert(cmd.end(), bins.begin(), bins.end());
            // MG-2084: the sealed list is the driving tree's current one, so a revision older than the list still runs
            // under it (the guard fails closed when it is missing)
            cmd.insert(cmd.end(), {"--sealed-list", pathToUtf8(a.root / pathFromUtf8(guard::kSealedListFile))});
            ok = !bins.empty() && step(steps, "run_all", cmd, work);
            const fs::path cand = run / "bundle.zip";
            if (ok && !fs::is_regular_file(cand, ec)) {
                pushStep(steps, "bundle", kExitIo);
                ok = false;
            }
            if (ok) {
                const mg::Json cmp = compareReport(ref, cand);
                for (const char* k : {"reference", "candidate", "content_differences", "environment_differences", "invalid",
                                      "outcome"})
                    doc[k] = cmp[k];
                pushStep(steps, "compare", 0);
            }
        }
    } catch (...) {
        failure = std::current_exception();
    }
    // evidence.py's finally part
    bool removed = true;
    std::vector<std::string> kept;
    if (fs::exists(src, ec)) kept = worktreeKept(a.root, src);
    if (kept.empty() && fs::exists(src, ec))
        removed = step(steps, "worktree_remove", {"git", "-C", pathToUtf8(a.root), "worktree", "remove", "--force", pathToUtf8(src)},
                       a.root, 600);
    runGit(a.root, {"worktree", "prune"});
    if (kept.empty() && fs::exists(src, ec)) {
        fs::remove_all(src, ec);
        runGit(a.root, {"worktree", "prune"});
    }
    doc["worktree_removed"] = mg::Json(removed && !fs::exists(src, ec));
    if (!kept.empty()) doc["worktree_kept"] = strings(kept, false);
    if (fs::is_directory(work, ec) && fs::is_empty(work, ec)) fs::remove(work, ec);
    const mg::Json after = checkoutState(a.root);
    mg::Json afterOwn = after;  // a worktree that was kept on purpose is no change of the main checkout
    if (!kept.empty()) {
        std::vector<std::string> others;
        for (const auto& w : after["worktrees"].asArray())
            if (w.asString() != relTo(a.root, pathToUtf8(src))) others.push_back(w.asString());
        afterOwn["worktrees"] = strings(others, true);
    }
    mg::Json mc = mg::Json::object();
    mc["before"] = before;
    mc["after"] = after;
    mc["unchanged"] = mg::Json(before == afterOwn);
    doc["main_checkout"] = mc;
    doc["steps"] = steps;
    if (failure) {
        try {
            std::rethrow_exception(failure);
        } catch (const EvidenceError&) {
            throw;  // a Fail of the compare (MG-910 verify): its own exit code, no report, as evidence.py
        } catch (const std::exception& e) {
            throw EvidenceError(kExitIo, "evidence.io.internal", std::string("cleanroom internal: ") + e.what());
        }
    }
    std::string failed;
    for (const auto& s : steps.asArray())
        if (s["exit_code"].asInt() != 0) {
            failed = s["name"].asString();
            break;
        }
    if (!doc.contains("outcome") || !failed.empty()) {
        if (!doc.contains("reference")) {
            mg::Json r = mg::Json::object();
            r["bundle"] = mg::Json(pathToUtf8(ref.filename()));
            r["content_root"] = mg::Json();
            doc["reference"] = r;
        }
        doc["outcome"] = mg::Json("cleanroom_failed");
        doc["failed_step"] = failed.empty() ? mg::Json() : mg::Json(failed);
    }
    reportDir = a.reportDir.empty() ? base / (pathToUtf8(work.filename()) + "-report") : resolved(pathFromUtf8(a.reportDir));
    return doc;
}

}  // namespace

Command cleanroomCommand() {
    Command c;
    c.name = "cleanroom";
    c.summary = "compare two bundles, or rebuild a commit in a clean room and compare (evidence.py cleanroom)";
    c.schema = kCleanroomSchema;
    c.usage = "--reference BUNDLE (--candidate BUNDLE | --commit REV [--dev-bin DIR]) [--report-dir DIR] [--root DIR]";
    c.valueOptions = {"reference", "candidate", "commit", "dev-bin", "report-dir", "root"};
    c.run = [](const Args& args) {
        Options a;
        a.root = resolved(absPath(args.value("root").value_or(".")));
        a.reference = args.value("reference").value_or("");
        a.candidate = args.value("candidate").value_or("");
        a.commit = args.value("commit").value_or("");
        a.devBin = args.value("dev-bin").value_or("");
        a.reportDir = args.value("report-dir").value_or("");
        if (a.reference.empty() || a.candidate.empty() == a.commit.empty() || (!a.devBin.empty() && a.commit.empty()))
            throw EvidenceError(kExitUsage, "evidence.usage.cleanroom", kUsage);
        for (const char* opt : {"reference", "candidate", "dev-bin", "report-dir"})  // not --root: the repository holds the fixture sets
            if (auto v = args.value(opt))
                if (auto r = refusedPath(absPath(*v), a.root, std::string("--") + opt))
                    throw EvidenceError(kExitUsage, r->code, r->message);
        mg::Json doc;
        fs::path report;
        std::error_code ec;
        if (!a.candidate.empty()) {
            for (const auto& p : {a.reference, a.candidate})
                if (!fs::is_regular_file(pathFromUtf8(p), ec))
                    throw EvidenceError(kExitIo, "evidence.io.bundle", "bundle " + pathToUtf8(pathFromUtf8(p).filename()) + " missing");
            doc = compareReport(resolved(pathFromUtf8(a.reference)), resolved(pathFromUtf8(a.candidate)));
            report = a.reportDir.empty() ? a.root / pathFromUtf8(kCleanroomDir) / "compare-report" : resolved(pathFromUtf8(a.reportDir));
        } else {
            doc = cleanroom(a, report);
        }
        // evidence.py cleanroom_main's default keys
        mg::Json full = mg::Json::object();
        full["schema"] = mg::Json(kCleanroomSchema);
        full["failed_step"] = mg::Json();
        full["invalid"] = mg::Json::array();
        full["candidate"] = mg::Json();
        full["content_differences"] = mg::Json::array();
        full["environment_differences"] = mg::Json::array();
        for (const auto& [k, v] : doc.asObject()) full[k] = v;
        fs::create_directories(report, ec);
        const std::string text = dumps(full, Form::PrettyUnicode) + "\n";
        if (!atomicWrite(report / "cleanroom-report.json", text))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write cleanroom-report.json");
        if (!atomicWrite(report / "cleanroom-report.md", cleanroomMd(full)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write cleanroom-report.md");
        Outcome o = Outcome::ok(full);
        o.text = text;
        return o;
    };
    return c;
}

}  // namespace mgevidence
