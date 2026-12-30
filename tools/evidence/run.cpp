// `mg_evidence run --entry Exx` (MG-951): run_experiment.py main, Run.__init__, Run.execute, Run.analyze (start of the
// analysis step), Run.check_cluster_counts, validate and Run.manifest, then the MG-952 finish (run_render.cpp).
// Texts, exit codes and record fields are run_experiment.py's; see run.h for the process layout.
#include "run.h"

#include "bundle.h"
#include "canonjson.h"
#include "experiments.h"
#include "freeze.h"
#include "midigenesis/core/platform.h"
#include "proc.h"
#include "pyvalue.h"
#include "run_preflight.h"
#include "runner_checks.h"
#include "spend_stream.h"
#include "status_guard.h"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <set>
#include <stdlib.h>

#ifndef _WIN32
extern char** environ;  // the process environment (MG-769 amendment 001, the run environment record)
#endif

namespace mgevidence::run {

namespace {

const char* const kConfigs[] = {"release", "core-release", "fp-fast-probe"};
const char* const kStudioClis[] = {"midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"};
const char* const kDryResults = "out/r6-dry";
const char* const kSongs = "out/experiments";

std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

std::string strip(const std::string& s) {
    const char* ws = " \t\n\r\f\v";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

mg::Json optStr(const std::optional<std::string>& s) { return s ? mg::Json(*s) : mg::Json(); }

// int(s) for one --seeds item (Python's int(): surrounding whitespace, a sign, digits with single underscores)
std::optional<long long> pyInt(const std::string& raw) {
    std::string s = strip(raw);
    if (s.empty()) return std::nullopt;
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '+' || s[0] == '-') {
        neg = s[0] == '-';
        i = 1;
    }
    if (i >= s.size()) return std::nullopt;
    long long v = 0;
    bool lastDigit = false;
    for (; i < s.size(); ++i) {
        if (s[i] == '_' && lastDigit && i + 1 < s.size() && s[i + 1] != '_') {
            lastDigit = false;
            continue;
        }
        if (s[i] < '0' || s[i] > '9') return std::nullopt;
        v = v * 10 + (s[i] - '0');
        lastDigit = true;
    }
    if (!lastDigit) return std::nullopt;
    return neg ? -v : v;
}

fs::path sibling(const std::string& name) {
    const fs::path dir = programDir();
    const fs::path exe = exePath(dir.empty() ? fs::path() : dir, name);
    return dir.empty() ? pathFromUtf8(name) : exe;
}

std::string pythonOf(const Args& a) {
    if (auto p = a.value("python")) return *p;
    if (auto e = mg::platform::getEnv("MG_EVIDENCE_PYTHON"); e && !e->empty()) return *e;
    return mg::platform::kWindows ? "python" : "python3";  // PEP 394: POSIX systems name the interpreter python3
}

// MG-769 amendment 001 (FZ-01 F5): the interpreter the analysis step runs on, as it names itself (sys.executable and
// the version); the given name and null when it does not start or answer.
std::pair<mg::Json, mg::Json> pythonIdentity(const std::string& python) {
    std::error_code ec;
    const ProcResult r = runProgram(python, {"-I", "-c", "import sys; print(sys.executable); print(sys.version.split()[0])"},
                                    fs::current_path(ec));
    std::vector<std::string> lines;
    std::string cur;
    for (char c : r.out + "\n") {
        if (c == '\n') {
            if (!strip(cur).empty()) lines.push_back(strip(cur));
            cur.clear();
        } else if (c != '\r') {
            cur.push_back(c);
        }
    }
    if (r.rc != 0 || lines.size() != 2) return {mg::Json(python), mg::Json()};
    return {mg::Json(lines[0]), mg::Json(lines[1])};
}

// MG-769 amendment 001 (FZ-02 safeguard 5): a name or value that looks like a credential is never recorded.
bool secretLike(const std::string& name, const std::string& value) {
    std::string n = upper(name);
    for (const char* w : {"KEY", "TOKEN", "SECRET", "PASSWORD", "PASSWD", "CREDENTIAL", "AUTH", "COOKIE", "SESSION"})
        if (n.find(w) != std::string::npos) return true;
    return value.rfind("sk-", 0) == 0 || value.find("Bearer ") != std::string::npos;
}

// The recorded environment never names the home directory (FR-008, no machine path of the user in a manifest): every
// occurrence of it, with either separator (case-insensitive on Windows), becomes "~".
std::string withoutHome(std::string value) {
    const auto home = mg::platform::getEnv(mg::platform::kWindows ? "USERPROFILE" : "HOME");
    if (!home || home->size() < 3) return value;
    std::string h = *home;
    while (h.size() > 1 && (h.back() == '/' || h.back() == '\\')) h.pop_back();
    auto fold = [](std::string s) {
        for (char& c : s) {
            if (c == '\\') c = '/';
            if (mg::platform::kWindows && c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
        return s;
    };
    const std::string fh = fold(h);
    std::string folded = fold(value);
    for (std::size_t at = folded.find(fh); at != std::string::npos; at = folded.find(fh, at + 1)) {
        value.replace(at, fh.size(), "~");
        folded.replace(at, fh.size(), "~");
    }
    return value;
}

// True when text holds an absolute path: a drive letter (C:\ or C:/) not inside a word, or a rooted or UNC path
// (/x, \\host) at the start of a token (the run_rendering and RN-017 rule: no written run file holds one).
bool holdsAbsolutePath(const std::string& s) {
    auto alnum = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    auto alpha = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); };
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (alpha(s[i]) && (i == 0 || !alnum(s[i - 1])) && i + 2 < s.size() && s[i + 1] == ':' &&
            (s[i + 2] == '\\' || s[i + 2] == '/'))
            return true;
        const bool tokenStart = i == 0 || std::string_view(" \t\r\n\"'=([,").find(s[i - 1]) != std::string_view::npos;
        if (tokenStart && (s[i] == '/' || (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == '\\')) && i + 1 < s.size())
            return true;
    }
    return false;
}

// A recorded environment value: the home folder as "~"; a value that still holds an absolute path is recorded as
// "sha256:<hex>" of the value, so a change between runs shows and no machine path is written (FR-008).
mg::Json pathFact(const std::string& value) {
    const std::string v = withoutHome(value);
    return mg::Json(holdsAbsolutePath(v) ? "sha256:" + sha256(v) : v);
}

mg::Json runEnvironment(const fs::path& root, const std::string& python) {
    mg::Json env = mg::Json::object();
    const auto [path, version] = pythonIdentity(python);
    // F5: the interpreter as a path fact plus the sha256 of its executable (identity without a machine path)
    env["python_interpreter"] = path.isString() ? pathFact(path.asString()) : path;
    std::optional<std::string> pySha;
    if (path.isString()) pySha = fileSha256(pathFromUtf8(path.asString()));
    env["python_interpreter_sha256"] = pySha ? mg::Json(*pySha) : mg::Json();
    env["python_version"] = version;
    env["python_isolated"] = mg::Json(true);  // the analysis step always starts with -I
    // read only from the root's own repository (null when --root is not one): never an enclosing checkout's config
    const bool own = !notOwnGitTree(root);
    const ProcResult crlf = own ? runGit(root, {"config", "--get", "core.autocrlf"}) : ProcResult{};
    env["git_core_autocrlf"] = own && crlf.rc == 0 ? mg::Json(strip(crlf.out)) : mg::Json();
    const auto attrs = fileSha256(root / ".gitattributes");
    env["gitattributes_sha256_on_disk"] = attrs ? mg::Json(*attrs) : mg::Json();
    for (const char* k : {"TEMP", "TMP", "QT_QPA_PLATFORM", "PYTHONDONTWRITEBYTECODE"}) {
        const auto v = mg::platform::getEnv(k);
        env[std::string("env_") + k] = v ? pathFact(*v) : mg::Json();
    }
    mg::Json drives = mg::Json::object();
    drives["root"] = mg::Json(pathToUtf8(fs::absolute(root).root_name()));
    if (const auto t = mg::platform::getEnv(mg::platform::kWindows ? "TEMP" : "TMPDIR"))
        drives["temp"] = mg::Json(pathToUtf8(pathFromUtf8(*t).root_name()));
    env["drives"] = drives;
    mg::Json vars = mg::Json::object();
    long long withheld = 0;
#ifdef _WIN32
    char** e = _environ;
#else
    char** e = environ;
#endif
    for (; e && *e; ++e) {
        const std::string kv = *e;
        const auto eq = kv.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        const std::string name = kv.substr(0, eq), value = kv.substr(eq + 1), u = upper(name);
        if (u.rfind("MG_", 0) != 0 && u.rfind("MIDIGENESIS_", 0) != 0) continue;
        if (secretLike(name, value)) {
            ++withheld;
            continue;
        }
        vars[name] = pathFact(value);
    }
    env["variables"] = vars;  // MG_* and MIDIGENESIS_*, credential-like ones withheld (name and value)
    env["variables_withheld"] = mg::Json(static_cast<std::int64_t>(withheld));
    return env;
}

std::string nn2(const std::string& number) {
    std::string n = number;
    while (n.size() < 2) n = "0" + n;
    return n;
}

void removeTree(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

// MG-5356: the first file in `dir` that isn't known to come from a dry run (a registered run's, or one whose kind can't be read);
// empty when the folder is free. Reads only.
std::string recordNotFromADryRun(const fs::path& dir) {
    bool dry = false;
    for (const fs::path& f : {dir / "result.json", dir / "manifest.json", stateFile(dir)}) {
        std::error_code ec;
        if (!fs::exists(f, ec)) continue;
        const auto j = readJson(f);
        if (!j || !j->isObject() || (*j)["mode"].asString() != "dry") return pathToUtf8(f.filename());
        dry = true;
    }
    if (dry) return {};
    for (const char* name : {"attempts.jsonl", "result.md", "deviations.md", "runner-run.json"}) {  // these don't say what kind of run wrote them
        std::error_code ec;
        const auto size = fs::file_size(dir / name, ec);
        if (!ec && size > 0) return name;
    }
    return {};
}

}  // namespace

// `mg_evidence freeze-env` (MG-769 amendment 001, research certificate B, F5 completion): the freeze-environment record
// that operator-contract.md section 8 item 9 compares every run of record against. The Python fields come from
// runEnvironment (the interpreter resolved as `run` resolves it: --python, MG_EVIDENCE_PYTHON, python/python3), the
// runtime fields from the bundle's runtimeRecord, the toolchain fields and commit from the given evidence-build.json.
// No time field: one machine and one input give the same bytes. Any missing pin is a named refusal (exit 7) and no
// file is written.
Outcome freezeEnvCommand(const Args& a) {
    const auto rootArg = a.value("root"), recordArg = a.value("record"), outArg = a.value("out");
    if (!rootArg || !recordArg || !outArg)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "freeze-env needs --root DIR --record FILE --out FILE");
    auto refuse = [](const std::string& reason, const std::string& detail) {
        return EvidenceError(kExitRefused, "evidence.refused." + reason, "refused: " + reason + ": " + detail);
    };
    const fs::path root = resolvePath(pathFromUtf8(*rootArg));
    if (const auto why = notOwnGitTree(root)) throw refuse("root_not_own_repository", *why);
    const ProcResult head = runGit(root, {"rev-parse", "HEAD"});
    const std::string rootHead = strip(head.out);
    if (head.rc != 0 || rootHead.empty()) throw refuse("root_head_unreadable", "git rev-parse HEAD failed in --root");
    const auto bytes = readBytes(pathFromUtf8(*recordArg));
    if (!bytes) throw refuse("record_unreadable", "cannot read the evidence-build record");
    const auto rec = parseJson(*bytes);
    if (!rec || !rec->isObject()) throw refuse("record_unreadable", "the evidence-build record is not a JSON object");
    const mg::Json& rel = (*rec)["configurations"]["release"];
    if (!rel.isObject()) throw refuse("record_field_missing", "configurations.release is missing");
    for (const char* k : {"compiler", "make_program"})
        if (rel[k].isNull() || (rel[k].isString() && rel[k].asString().empty()))
            throw refuse("record_field_missing", std::string("configurations.release.") + k + " is missing");
    const mg::Json& commit = (*rec)["source_commit"];
    if (!commit.isString() || commit.asString().empty()) throw refuse("record_field_missing", "source_commit is missing");
    if (commit.asString() != rootHead)
        throw refuse("commit_mismatch", "record source_commit " + commit.asString() + " != --root HEAD " + rootHead);
    const mg::Json env = runEnvironment(root, pythonOf(a));
    if (env["python_version"].isNull()) throw refuse("python_not_runnable", "the Python interpreter did not start or answer");
    if (env["python_interpreter_sha256"].isNull()) throw refuse("python_unreadable", "the interpreter executable could not be hashed");
    const mg::Json rt = runtimeRecord({});
    mg::Json doc = mg::Json::object();
    doc["schema"] = mg::Json("mg.r6.freeze_env/1");
    doc["root_head"] = mg::Json(rootHead);
    doc["record_source_commit"] = commit;
    doc["evidence_build_sha256"] = mg::Json(sha256(*bytes));
    doc["compiler"] = rel["compiler"];
    doc["make_program"] = rel["make_program"];
    for (const char* k : {"python_interpreter", "python_interpreter_sha256", "python_version", "python_isolated"}) doc[k] = env[k];
    doc["env_PYTHONDONTWRITEBYTECODE"] = env["env_PYTHONDONTWRITEBYTECODE"];  // as every Python child gets it ("1")
    const auto& shell = operatorPycEnv();
    doc["env_PYTHONDONTWRITEBYTECODE_operator_shell"] = shell ? pathFact(*shell) : mg::Json();
    for (const char* k : {"ucrtbase", "crt_mode", "math_runtime"}) doc[k] = rt[k];
    if (rt["ucrtbase"].isNull()) {
        if (mg::platform::kWindows) throw refuse("ucrtbase_unreadable", "the ucrtbase version could not be read");
        doc["ucrtbase_note"] = mg::Json("no ucrtbase on this platform (recorded null)");
    }
    const std::string text = dumps(doc, Form::Pretty);
    if (!atomicWrite(resolvePath(pathFromUtf8(*outArg)), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write --out");
    Outcome o = Outcome::ok(doc);
    o.text = text;
    return o;
}

Outcome runEntryCommand(const Args& a) {
    const auto entryArg = a.value("entry");
    if (!entryArg) throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry Exx is required");
    const std::string& entry = *entryArg;
    if (entry.find('/') != std::string::npos || entry.find('\\') != std::string::npos ||
        (entry.size() >= 9 && entry.compare(entry.size() - 9, 9, "prereg.md") == 0))
        return runPreregCommand(a, entry);
    const fs::path root = resolvePath(pathFromUtf8(a.value("root").value_or(".")));
    const std::string eid = upper(entry);
    if (!entryIdOk(eid))
        throw EvidenceError(kExitUsage, "evidence.usage.entry", "entry id " + py::repr(mg::Json(entry)) + " is not of the form Exx");
    auto binRootArg = a.value("bin-root");
    const auto devBinArg = a.value("dev-bin");
    if (binRootArg && devBinArg)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--bin-root and --dev-bin exclude each other");
    // MG-1743 (CAP-0272 AC-3): a future freeze's evidence-build record kept outside the root; checked before anything is
    // written, and --bin-root comes from it when not given
    std::optional<fs::path> evidenceRecordArg;
    if (auto er = a.value("evidence-record"); er && !er->empty()) {
        if (a.value("cleanroom-record"))
            throw EvidenceError(kExitUsage, "evidence.usage.evidence_record",
                                "--evidence-record and --cleanroom-record exclude each other");
        std::optional<fs::path> given;
        if (binRootArg && !binRootArg->empty()) given = resolvePath(pathFromUtf8(*binRootArg));
        const EvidenceRecordCheck chk = checkEvidenceRecord(root, resolvePath(pathFromUtf8(*er)), given);
        if (!chk.code.empty())
            throw EvidenceError(kExitRefused, "evidence.refused." + chk.code, chk.code + ": " + chk.reason);
        evidenceRecordArg = resolvePath(pathFromUtf8(*er));
        binRootArg = pathToUtf8(chk.binRoot);
    }
    std::optional<std::vector<long long>> seedsArg;
    if (auto s = a.value("seeds"); s && !s->empty()) {
        std::vector<long long> v;
        std::string cur;
        for (char c : *s + ",") {
            if (c == ',') {
                if (!strip(cur).empty()) {
                    const auto n = pyInt(cur);
                    if (!n) throw EvidenceError(kExitUsage, "evidence.usage.seeds", "--seeds takes a comma-separated list of integers");
                    v.push_back(*n);
                }
                cur.clear();
            } else cur.push_back(c);
        }
        seedsArg = v;
    }
    // MG-1334: a profile that names a spend stream holds that stream's run lock from here, before anything is written,
    // until the command returns (stream_busy, stream_lock_unavailable); started by run-all with --stream-held yes, the
    // lock must instead be held by the run-all (stream_lock_not_held)
    const auto streamHeld = a.value("stream-held");
    if (streamHeld && *streamHeld != "yes") throw EvidenceError(kExitUsage, "evidence.usage.argument", "--stream-held takes yes");
    std::optional<fs::path> streamProfile;
    if (auto v = a.value("profile"); v && !v->empty()) streamProfile = resolvePath(pathFromUtf8(*v));
    const auto streamLock = takeStreamLock(streamProfile, streamHeld.has_value());
    const bool dryRun = a.flag("dry-run"), mock = a.flag("mock"), useFallback = a.flag("use-fallback");
    const std::string mode = (binRootArg && !binRootArg->empty() && !dryRun && !mock) ? "registered" : "dry";
    const bool registered = mode == "registered";
    // MG-2084: a single-entry run is refused only when the entry itself is sealed or paid; its dependencies are never
    // re-run (only their stored records are read), so their state does not refuse it. Nothing is written before this.
    {
        std::optional<fs::path> named;
        if (auto v = a.value("status-records")) named = resolvePath(pathFromUtf8(*v));
        std::optional<fs::path> sealedList;
        if (auto v = a.value("sealed-list")) sealedList = resolvePath(pathFromUtf8(*v));
        guard::refuseSealedOrPaid(guard::loadGuardInputs(root, named, sealedList), {eid}, "entry " + eid);
    }
    if (!registered) {  // MG-5356: the files of an earlier run are removed or replaced below; those of a registered run never are
        const auto refuseHeld = [](const fs::path& dir, const std::string& option) {
            if (const std::string held = recordNotFromADryRun(dir); !held.empty())
                throw EvidenceError(kExitRefused, "evidence.refused.out_holds_run",
                                    pathToUtf8(dir.filename()) + " holds the " + held +
                                        " of a registered run, or of one whose kind can't be read; nothing was changed. Name another " + option + " folder.");
        };
        refuseHeld(a.value("out") ? resolvePath(pathFromUtf8(*a.value("out"))) : root / pathFromUtf8(kDryResults) / ("E-" + nn2(eid.substr(1))), "--out");
        if (const auto copy = a.value("evidence-dir")) refuseHeld(resolvePath(pathFromUtf8(*copy)), "--evidence-dir");
    }
    const FreezeLoad loaded = loadFreezeEntries(root);
    const FreezeEntry* e = loaded.find(eid);
    if (!e)
        throw EvidenceError(kExitUsage, "evidence.usage.entry", "entry " + eid + " is not registered in " + std::string(kExperimentsFile));
    const std::string number = eid.substr(1), nn = nn2(number);
    // the driving tree's state before writing anything
    // (read only when --root is its own repository, registered or dry: MG-769 amendment 001, FZ-02 safeguard 2 and
    // research certificate B)
    const PreflightOptions::Tree tree = registered ? readRegisteredTree(root) : readDryTree(root);
    const std::optional<std::string> drivingCommit = tree.headRc == 0 ? std::optional<std::string>(strip(tree.headOut)) : std::nullopt;
    const bool drivingClean = tree.statusRc == 0 && strip(tree.statusOut).empty();
    fs::path out;
    if (registered) {
        out = a.value("out") ? resolvePath(pathFromUtf8(*a.value("out"))) : root / pathFromUtf8(kResultsDir) / ("E-" + nn);
        std::error_code ec;
        if (fs::is_regular_file(out / "result.json", ec)) {
            std::string shown = relativeUtf8(out, root);
            if (pathFromUtf8(shown).is_absolute()) shown = pathToUtf8(out.filename());
            throw EvidenceError(kExitRefused, "evidence.refused.recorded",
                                "a recorded result exists in " + shown + "; a recorded outcome is never re-run");
        }
    } else {
        out = a.value("out") ? resolvePath(pathFromUtf8(*a.value("out"))) : root / pathFromUtf8(kDryResults) / ("E-" + nn);
    }
    {
        std::error_code ec;
        fs::create_directories(out, ec);
        bool ok = !ec && fs::is_directory(out, ec);
        for (const char* name : kRunFiles)
            if (ok && fs::exists(out / name, ec)) ok = fs::remove(out / name, ec) && !ec;
        if (ok) removeTree(out / kStateDir);
        if (!ok) throw EvidenceError(kExitIo, "evidence.io.write", "output folder not writable: " + relativeUtf8(out, root));
    }
    // Run.__init__
    const std::string started = a.value("clock").value_or(utcNow());
    std::vector<std::string> deviations;
    const mg::Json frozen = readFrozen(root).value_or(mg::Json::object());
    const mg::Json rulesWant = frozen["claim_table_rules"]["sha256"];
    const std::optional<std::string> rulesSha = claimRulesSha256(root);
    const bool rulesFrozen = rulesSha && rulesWant == mg::Json(*rulesSha);
    const fs::path fm = root / pathFromUtf8(kFixtureManifestFile);
    const std::optional<mg::Json> fixtureManifest = readJson(fm);
    const std::optional<std::string> fixtureManifestSha = fileSha256Lf(fm);
    const mg::Json fixtureSetSha = fixtureManifest && fixtureManifest->isObject() ? (*fixtureManifest)["set_sha256"] : mg::Json();
    mg::Json defaultSeeds = fixtureManifest && fixtureManifest->isObject() && py::truthy((*fixtureManifest)["run_seeds"])
                                ? (*fixtureManifest)["run_seeds"] : mg::Json::array();
    mg::Json seeds = defaultSeeds;
    if (seedsArg) {
        seeds = mg::Json::array();
        for (long long v : *seedsArg) seeds.push(mg::Json(static_cast<std::int64_t>(v)));
        if (registered) deviations.push_back("seeds overridden on the command line: " + py::repr(seeds) + " (default " +
                                             py::repr(defaultSeeds) + ")");
    }
    State s;
    s.root = root;
    s.out = out;
    s.entry = eid;
    s.number = number;
    s.mode = mode;
    s.mock = mock;
    s.seeds = seeds;
    for (const char* cfg : kConfigs) {
        std::error_code ec;
        if (binRootArg && !binRootArg->empty() && fs::is_directory(pathFromUtf8(*binRootArg) / cfg, ec))
            s.binDirs.push_back({cfg, resolvePath(pathFromUtf8(*binRootArg) / cfg)});
        else if (!(binRootArg && !binRootArg->empty()) && devBinArg && !devBinArg->empty())
            s.binDirs.push_back({cfg, resolvePath(pathFromUtf8(*devBinArg))});
    }
    s.fixtureManifest = fixtureManifest.value_or(mg::Json());
    const fs::path songs = root / pathFromUtf8(kSongs) / ("E-" + nn);
    std::string stamp;
    for (char c : started)
        if (c != '-' && c != ':') stamp.push_back(c);
    fs::path runDir = songs / pathFromUtf8(stamp);
    for (int n = 2;; ++n) {
        std::error_code ec;
        if (!fs::exists(runDir, ec)) break;
        runDir = songs / pathFromUtf8(stamp + "-" + std::to_string(n));
    }
    s.songsDir = runDir / "songs";
    s.runId = pathToUtf8(runDir.filename());
    s.tool = sibling("mg_evidence");
    s.poller = sibling("mg_evidence_poll");
    if (!registered && !saveState(s))  // MG-5356: says from the start that this folder is a dry run's, also when it stops in its checks
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the run state");
    writeBytes(out / "attempts.jsonl", "");

    // the seven checks (MG-915 preflight)
    PreflightOptions po;
    po.entry = eid;
    if (binRootArg && !binRootArg->empty()) po.binRoot = resolvePath(pathFromUtf8(*binRootArg));
    if (devBinArg && !devBinArg->empty()) po.devBin = resolvePath(pathFromUtf8(*devBinArg));
    po.dryRun = dryRun;
    po.mock = mock;
    po.useFallback = useFallback;
    const auto cleanroomArg = a.value("cleanroom-record");
    if (cleanroomArg && !cleanroomArg->empty()) po.cleanroomRecord = resolvePath(pathFromUtf8(*cleanroomArg));
    po.evidenceRecord = evidenceRecordArg;
    // the evidence-build record this run is checked against: the parent's, inside the clean-room record (E26 arm B,
    // MG-769 amendment 001 ruling (b)), else the root's
    auto evidenceRecord = [&]() -> std::optional<mg::Json> {
        if (po.cleanroomRecord) {
            const auto cr = readJson(*po.cleanroomRecord);
            if (cr && cr->isObject()) return (*cr)["evidence_build"];
            return std::nullopt;
        }
        if (po.evidenceRecord) return readJson(*po.evidenceRecord);
        return readJson(root / pathFromUtf8(kEvidenceBuildFile));
    };
    // the tree state read above, before the output folder and attempts.jsonl were written (run_experiment.py order)
    po.tree = tree;
    // owner decision 97: the one registered-run preflight (run_preflight.h), phase start; without --revision and
    // --profile the MG-769 form (the record is bound to HEAD when its commit is in this tree's history)
    RunPreflightOptions rpo;
    rpo.base = po;
    rpo.revision = a.value("revision");
    if (auto v = a.value("profile"); v && !v->empty()) rpo.profile = resolvePath(pathFromUtf8(*v));
    if (auto v = a.value("spend-journal"); v && !v->empty()) rpo.spendJournal = resolvePath(pathFromUtf8(*v));
    rpo.legacy = !rpo.revision && !rpo.profile;
    const Preflight pf = runSharedPreflight(root, rpo);
    for (const auto& n : pf.report["notes"].asArray()) {
        const std::string line = "mg_evidence run: note: " + n.asString() + "\n";
        std::fwrite(line.data(), 1, line.size(), stderr);
        std::fflush(stderr);
    }
    mg::Json checks = mg::Json::array();
    for (const auto& st : pf.report["steps"].asArray()) {
        checks.push(st);
        mg::Json rec = mg::Json::object();
        rec["kind"] = mg::Json("check");
        rec["step"] = st["step"];
        rec["status"] = st["status"];
        rec["detail"] = st["detail"];
        appendAttempt(s, rec);
    }
    for (const auto& d : pf.report["deviations"].asArray()) deviations.push_back(py::str(d));
    const std::string methodGate = pf.report["method_gate"].asString("skipped");
    const mg::Json methodsRefused = pf.report["methods_refused"];
    const std::optional<std::string> fallbackUsed =
        pf.report["fallback_used"].isString() ? std::optional<std::string>(pf.report["fallback_used"].asString()) : std::nullopt;
    if (fallbackUsed) {
        s.fallbackActive = true;
        s.methodsRefused = methodsRefused;
    }
    const mg::Json provenance = pf.report["provenance"];
    mg::Json evidenceSourceCommit;
    bool buildReached = false;
    for (const auto& st : checks.asArray()) buildReached = buildReached || st["step"] == mg::Json("evidence_build");
    if (registered && buildReached) {
        const auto rec = evidenceRecord();
        if (rec && rec->isObject()) evidenceSourceCommit = (*rec)["source_commit"];
    }
    for (const auto& d : deviations) s.deviations.push(mg::Json(d));

    const mg::Json runEnv = runEnvironment(root, pythonOf(a));
    // Run.manifest (outcome and exit filled by the finish)
    auto manifest = [&](const State& st, const mg::Json& checksNow) {
        std::vector<std::string> cfgOrder;
        for (const auto& cfg : e->configurations)
            if (provenance.contains(cfg)) cfgOrder.push_back(cfg);
        const mg::Json first = cfgOrder.empty() ? mg::Json::object() : provenance[cfgOrder.front()];
        mg::Json v0 = mg::Json::object();
        bool haveV0 = false;
        for (const auto& cfg : cfgOrder) {
            const mg::Json clis = provenance[cfg]["clis"];
            std::vector<std::string> names;
            if (!registered) {
                for (const char* n : kStudioClis)
                    if (clis.contains(n)) names.push_back(n);
            } else {
                const auto recFile = evidenceRecord();
                const mg::Json listed = recFile ? (*recFile)["configurations"][cfg]["clis"] : mg::Json();
                if (listed.isArray())
                    for (const auto& n : listed.asArray()) names.push_back(py::str(n));
                else if (clis.isObject())
                    for (const auto& [n, v] : clis.asObject()) names.push_back(n);
            }
            if (!names.empty()) {  // the first listed CLI only (C4702: no loop that always breaks)
                const mg::Json vj = clis[names.front()]["version_json"];
                v0 = py::truthy(vj) ? vj : mg::Json::object();
                haveV0 = true;
            }
            if (haveV0) break;
        }
        auto firstOr = [&](const char* fk, const char* vk) { return py::truthy(first[fk]) ? first[fk] : v0[vk]; };
        mg::Json m = mg::Json::object();
        m["schema"] = mg::Json("midigenesis.r6.run_manifest.v1");
        m["entry"] = mg::Json(e->id);
        m["entry_sha256"] = mg::Json(e->sha256);
        m["entry_index_sha256"] = optStr(e->indexSha256);
        m["mode"] = mg::Json(mode);
        m["mock"] = mg::Json(mock);
        m["of_record"] = mg::Json(registered);
        m["runner_version"] = mg::Json(kRunnerVersion);
        m["scripts_r6_sha256"] = optStr(scriptsSha256(root));
        m["driving_commit"] = optStr(drivingCommit);
        m["driving_clean"] = mg::Json(drivingClean);
        m["evidence_source_commit"] = registered ? evidenceSourceCommit : v0["sourceCommit"];
        m["preset"] = first["preset"];
        m["run_environment"] = runEnv;  // MG-769 amendment 001 (FZ-01 F5, FZ-02 safeguards 2 and 5)
        if (po.cleanroomRecord) {  // E26 arm B: the parent's clean-room record this run was accepted under
            m["cleanroom_record"]["path"] = mg::Json(pathToUtf8(*po.cleanroomRecord));
            m["cleanroom_record"]["sha256"] = optStr(fileSha256(*po.cleanroomRecord));
        }
        m["compiler"] = firstOr("compiler", "compiler");
        m["compiler_flags"]["fp"] = firstOr("fp_mode", "fpMode");
        m["build_type"] = firstOr("build_type", "buildType");
        m["qt"] = first.contains("qt") ? first["qt"] : v0["qt"];
        m["engine_version"] = firstOr("engine_version", "engineVersion");
        m["configurations"] = provenance;
        m["binary_sha256"] = mg::Json("informational only (never used in a check; MSVC binaries embed paths and timestamps)");
        m["seeds"] = seeds;
        m["fixture_set_sha256"] = fixtureSetSha;
        m["fixture_manifest_sha256"] = optStr(fixtureManifestSha);
        m["weight"] = mg::Json(e->weight);
        m["family"] = optStr(e->family);
        m["moves"] = strings(e->moves);
        m["methods"] = strings(e->methods);
        m["fallback"] = optStr(e->fallback);
        m["support_rule"] = optStr(e->supportRule);
        m["configurations_declared"] = strings(e->configurations);
        m["method_gate"] = mg::Json(methodGate);
        m["methods_refused"] = methodsRefused;
        m["fallback_used"] = optStr(fallbackUsed);
        m["claim_table_rules_sha256"] = optStr(rulesSha);
        m["claim_table_rules_frozen"] = mg::Json(static_cast<bool>(rulesFrozen));
        m["checks"] = checksNow;
        m["studio_calls"] = mg::Json(static_cast<std::int64_t>(st.calls));
        m["exclusions"] = mg::Json(static_cast<std::int64_t>(st.exclusions));
        const fs::path index = st.songsDir / "index.csv";
        std::error_code ec;
        mg::Json songsRec = mg::Json::object();
        if (fs::is_regular_file(index, ec)) {
            songsRec["folder"] = mg::Json(relOf(root, pathToUtf8(st.songsDir)));
            songsRec["index_sha256"] = mg::Json(fileSha256(index).value_or(""));
            songsRec["count"] = mg::Json(static_cast<std::int64_t>(st.songCount));
        } else {
            songsRec["folder"] = mg::Json();
            songsRec["index_sha256"] = mg::Json();
            songsRec["count"] = mg::Json(0);
        }
        m["songs"] = songsRec;
        const fs::path listing = out / pathFromUtf8(kRecordedIndex);
        mg::Json recRec = mg::Json::object();
        recRec["run_id"] = mg::Json(st.runId);
        if (fs::is_regular_file(listing, ec)) {
            recRec["index"] = mg::Json(kRecordedIndex);
            const std::string text = readBytes(listing).value_or("");
            recRec["index_sha256"] = mg::Json(sha256(text));
            std::int64_t n = 0;
            for (const auto& line : splitLf(crlfToLf(text)))
                if (!strip(line).empty()) ++n;
            recRec["count"] = mg::Json(n);
        } else {
            recRec["index"] = mg::Json();
            recRec["index_sha256"] = mg::Json();
            recRec["count"] = mg::Json(0);
        }
        m["recorded_inputs"] = recRec;
        m["started_utc"] = mg::Json(started);
        m["ended_utc"] = mg::Json(a.value("clock").value_or(utcNow()));
        m["reuse_key"] = strings({"entry_sha256", "evidence_source_commit", "preset", "compiler", "seeds", "fixture_set_sha256",
                                  "driving_commit", "scripts_r6_sha256", "runner_version"});
        return m;
    };

    // printable_argv
    std::string printable = e->id;
    // MAC-TEST-036: a folder outside the root is written as the flag's placeholder, never as an absolute or ~/ path
    // (runner-run.json `command` is a declared field: run_experiment.py printable_argv writes ctx.rel there)
    if (binRootArg && !binRootArg->empty())
        printable += " --bin-root " + rootRelOr(root, pathToUtf8(resolvePath(pathFromUtf8(*binRootArg))), "<bin-root>");
    if (devBinArg && !devBinArg->empty())
        printable += " --dev-bin " + rootRelOr(root, pathToUtf8(resolvePath(pathFromUtf8(*devBinArg))), "<dev-bin>");
    if (auto sd = a.value("seeds"); sd && !sd->empty()) printable += " --seeds " + *sd;
    if (dryRun) printable += " --dry-run";
    if (mock) printable += " --mock";
    if (useFallback) printable += " --use-fallback";

    std::string outText, errText;
    auto finishWith = [&](const State& st, OValue result, int exitCode, const mg::Json& checksNow, const mg::Json& rawTables) {
        FinishInput in;
        in.root = root;
        in.out = out;
        if (auto ev = a.value("evidence-dir")) in.evidenceDir = pathFromUtf8(*ev);
        in.result = std::move(result);
        in.exitCode = exitCode;
        in.manifest = manifest(st, checksNow);
        for (const auto& d : st.deviations.asArray()) in.deviations.push_back(py::str(d));
        in.notes = st.notes;
        const std::string paperKey = [&]() -> std::string {
            const OValue* o = in.result.get("outcome");
            const std::string oc = o ? pyStrO(*o) : "";
            if (oc == "support") return "supported";
            if (oc == "null" || oc == "contrary") return oc;
            return "";
        }();
        mg::Json add = mg::Json::object();
        add["schema"] = mg::Json("midigenesis.r6.result.v1");
        add["entry"] = mg::Json(e->id);
        add["entry_sha256"] = mg::Json(e->sha256);
        add["mode"] = mg::Json(mode);
        add["of_record"] = mg::Json(registered);
        add["weight"] = mg::Json(e->weight);
        add["family"] = optStr(e->family);
        add["moves"] = strings(e->moves);
        add["support_rule"] = optStr(e->supportRule);
        add["exclusions"] = mg::Json(static_cast<std::int64_t>(st.exclusions));
        mg::Json paper;
        if (!paperKey.empty()) {
            const auto it = e->paper.find(paperKey);
            if (it != e->paper.end() && it->second) paper = mg::Json(*it->second);
        }
        add["paper_consequence"] = paper;
        add["margin"] = e->margin ? mg::Json(*e->margin) : mg::Json();
        in.addFields = add;
        in.addOrder = {"schema", "entry", "entry_sha256", "mode", "of_record", "weight", "family", "moves", "support_rule",
                       "exclusions", "paper_consequence", "margin"};
        in.fallbackUsed = fallbackUsed;
        in.rawTables = rawTables;
        in.inputsRead = st.inputsRead;
        in.entryId = e->id;
        in.printableArgv = printable;
        in.drivingCommit = drivingCommit.value_or("");
        const int rc = finish(std::move(in), outText, errText);
        removeTree(out / kStateDir);
        std::fwrite(errText.data(), 1, errText.size(), stderr);
        std::fflush(stderr);
        Outcome o;
        o.exit = rc;
        o.result = mg::Json::object();
        o.result["schema"] = mg::Json(kRunSchema);
        o.result["entry"] = mg::Json(e->id);
        o.result["exit"] = mg::Json(rc);
        o.result["out"] = mg::Json(relOf(root, pathToUtf8(out)));
        o.text = outText;
        return o;
    };
    auto refusal = [&](const std::string& reason) {
        OValue r;
        r.set("outcome", OValue{std::string("not_run")});
        r.set("reason", OValue{reason});
        return r;
    };
    if (pf.exit != kExitOk) return finishWith(s, refusal(pf.report["refusal"]["reason"].asString()), kExitRefused, checks, mg::Json());

    // Run.analyze: the analysis step
    std::error_code ec;
    fs::remove(out / "raw.json", ec);
    if (!saveState(s)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the run state");
    const fs::path runner = a.value("runner") ? resolvePath(pathFromUtf8(*a.value("runner")))
                                              : root / "scripts" / "experiments" / "run_experiment.py";
    const ProcResult step = runProgram(pythonOf(a), {"-I", nativeString(runner), "analysis-step", "--state", nativeString(stateFile(out))},
                                       fs::current_path(ec));
    std::fwrite(step.out.data(), 1, step.out.size(), stdout);
    std::fflush(stdout);
    std::fwrite(step.err.data(), 1, step.err.size(), stderr);
    std::fflush(stderr);
    State after = loadState(out).value_or(s);
    const auto reportText = readBytes(out / kStateDir / "analysis.json");
    const auto report = reportText ? parseOrdered(*reportText) : std::nullopt;
    if (report) {
        if (const OValue* calls = report->get("stats_calls"); calls && calls->isArray())
            for (const auto& c : std::get<OArray>(calls->v)) {
                mg::Json rec = mg::Json::object();
                rec["kind"] = mg::Json("stats");
                rec["function"] = c.get("function") ? toJson(*c.get("function")) : mg::Json();
                rec["method"] = c.get("method") ? toJson(*c.get("method")) : mg::Json();
                appendAttempt(after, rec);
            }
    }
    mg::Json rawTables;
    if (fs::is_regular_file(out / "raw.json", ec)) rawTables["raw.json"] = mg::Json(fileSha256(out / "raw.json").value_or(""));
    else if (report) {
        const OValue* why = report->get("raw_not_representable");
        if (why && truthy(*why)) rawTables["not_representable"] = toJson(*why);
    }
    if (!report) {
        after.deviations.push(mg::Json("analysis step failed: exit " + std::to_string(step.rc) + " without a report"));
        return finishWith(after, refusal("analysis_error: analysis_step_failed"), kExitRefused, checks, rawTables);
    }
    if (!after.technicalFailure.isNull()) {
        const std::string tf = after.technicalFailure.asString();
        after.deviations.push(mg::Json("technical failure: " + tf));
        return finishWith(after, refusal("technical_failure: " + tf), kExitValidation, checks, rawTables);
    }
    if (const OValue* ex = report->get("exception"); ex && ex->isObject()) {
        const std::string type = ex->get("type") ? pyStrO(*ex->get("type")) : "Exception";
        const std::string text = ex->get("text") ? pyStrO(*ex->get("text")) : "";
        after.deviations.push(mg::Json("analysis raised " + type + ": " + text));
        return finishWith(after, refusal("analysis_error: " + type), kExitRefused, checks, rawTables);
    }
    const OValue res = report->get("result") ? *report->get("result") : OValue{};
    // check_cluster_counts
    std::vector<long long> counts;
    if (const OValue* cb = report->get("cluster_bootstraps"); cb && cb->isArray())
        for (const auto& c : std::get<OArray>(cb->v))
            if (c.v.index() == 2) counts.push_back(std::get<long long>(c.v));
    for (const auto& c : after.clusterBootstraps.asArray())
        if (c.isInt()) counts.push_back(c.asInt());
    if (methodGate == "checked" && !counts.empty()) {
        const auto vm = readJson(root / pathFromUtf8(kValidatedMethodsFile));
        const mg::Json row = vm ? (*vm)["methods"]["cluster_bootstrap_ci"] : mg::Json();
        const mg::Json k = row["status"] == mg::Json("validated") ? row["min_clusters"] : mg::Json();
        const long long smallest = *std::min_element(counts.begin(), counts.end());
        std::optional<std::string> reason;
        if (k.isNull()) reason = "method_not_validated: cluster_bootstrap_ci";
        else if (k.isNumber() && static_cast<double>(smallest) < k.asDouble())
            reason = "method_not_validated: cluster_bootstrap_ci below " + py::str(k) + " clusters";
        auto addStep = [&](const std::string& st, const std::string& detail) {
            mg::Json c = mg::Json::object();
            c["step"] = mg::Json("cluster_count");
            c["status"] = mg::Json(st);
            c["detail"] = mg::Json(detail);
            checks.push(c);
            mg::Json rec = c;
            rec["kind"] = mg::Json("check");
            appendAttempt(after, rec);
        };
        if (!reason) {
            addStep("pass", std::to_string(counts.size()) + " cluster bootstrap(s), smallest " + std::to_string(smallest) +
                                " >= " + py::str(k));
        } else {
            std::set<long long> uniq(counts.begin(), counts.end());
            mg::Json sorted = mg::Json::array();
            for (long long v : uniq) sorted.push(mg::Json(static_cast<std::int64_t>(v)));
            addStep("fail", "cluster counts " + py::repr(sorted) + ", validated minimum " + py::str(k));
            after.deviations.push(mg::Json("result withheld: " + *reason + " (the analysis drew " + std::to_string(smallest) +
                                           " clusters)"));
            return finishWith(after, refusal(*reason), kExitRefused, checks, rawTables);
        }
    }
    // validate
    const auto registry = readJson(root / pathFromUtf8(kMultiplicityFile));
    std::vector<std::string> problems = validateResult(toJson(res), e->id, e->confirmatory, registry.value_or(mg::Json()));
    if (registered && res.isObject() && res.get("overrides")) problems.push_back("a registered result carries test overrides");
    if (!problems.empty()) {
        std::string joined;
        for (const auto& p : problems) {
            errText += "error: invalid analysis result: " + p + "\n";
            joined += (joined.empty() ? "" : "; ") + p;
        }
        after.deviations.push(mg::Json("analysis result rejected: " + joined));
        return finishWith(after, refusal("invalid_result: " + joined), kExitValidation, checks, rawTables);
    }
    const OValue* oc = res.get("outcome");
    const bool notRun = oc && pyStrO(*oc) == "not_run";
    return finishWith(after, res, notRun ? kExitRefused : kExitOk, checks, rawTables);
}

std::vector<Command> runCommands() {
    Command run;
    run.name = "run";
    run.summary = "run one registered entry as run_experiment.py does (checks, the Python analysis step, result, manifest)";
    run.schema = kRunSchema;
    run.usage = "--entry Exx [--bin-root DIR [--cleanroom-record FILE] | --evidence-record FILE [--bin-root DIR] | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds LIST] "
                "[--out DIR] [--evidence-dir DIR] [--root DIR] [--clock T] [--python EXE] [--runner FILE] "
                "[--revision REV] [--profile FILE] [--spend-journal FILE] [--stream-held yes] [--status-records FILE] [--sealed-list FILE] | "
                "--entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR] [--python EXE]";
    run.valueOptions = {"entry", "bin-root", "dev-bin", "seeds", "out", "evidence-dir", "root", "clock", "python", "runner", "bin",
                        "revision", "profile", "spend-journal", "stream-held",
                        "cleanroom-record", "evidence-record", "status-records", "sealed-list"};
    run.flagOptions = {"dry-run", "mock", "use-fallback"};
    run.run = runEntryCommand;
    Command step;
    step.name = "run step";
    step.summary = "one Context call of a running analysis step (studio, setup, mcp, legacy, evidence, keep-song, ...)";
    step.schema = kStepSchema;
    step.usage = "<studio|setup|mcp|legacy|evidence|check|exclude|note|declare|song-path|keep-song|recorded|call-log> "
                 "--run RUN_OUT --call FILE";
    step.valueOptions = {"run", "call"};
    step.minPositional = 1;
    step.maxPositional = 1;
    step.run = [](const Args& a) {
        const auto runDir = a.value("run"), callFile = a.value("call");
        if (!runDir || !callFile) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--run RUN_OUT and --call FILE are required");
        const auto text = readBytes(pathFromUtf8(*callFile));
        if (!text) throw EvidenceError(kExitIo, "evidence.io.read", "call file unreadable");
        const auto call = parseJson(*text);
        if (!call || !call->isObject()) throw EvidenceError(kExitIo, "evidence.io.read", "call file is not a JSON object");
        const StepAnswer s = runStep(a.positional[0], resolvePath(pathFromUtf8(*runDir)), *call);
        Outcome o;
        o.exit = s.exit;
        o.result = s.answer;
        o.text = dumps(s.answer, Form::Compact) + "\n";
        return o;
    };
    Command fenv;
    fenv.name = "freeze-env";
    fenv.summary = "write the freeze-environment record (Python, runtime and toolchain pins) every run of record is checked against";
    fenv.schema = "mg.r6.freeze_env/1";
    fenv.usage = "--root DIR --record evidence-build.json --out FILE [--python EXE]";
    fenv.valueOptions = {"root", "record", "out", "python"};
    fenv.run = freezeEnvCommand;
    return {run, step, fenv};
}

}  // namespace mgevidence::run
