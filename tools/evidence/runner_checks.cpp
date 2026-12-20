// See runner_checks.h. Function names follow run_experiment.py (Run.check_*, check_evidence_build, version_json,
// validate, wording_problems).
#include "runner_checks.h"

#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "freeze.h"
#include "midigenesis/core/platform.h"
#include "proc.h"
#include "pyvalue.h"

#include <algorithm>
#include <regex>

namespace mgevidence {

namespace {

const char* const kConfigs[] = {"release", "core-release", "fp-fast-probe"};
const char* const kStudioClis[] = {"midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"};
const std::pair<const char*, const char*> kVersionFields[] = {
    {"sourceCommit", "source_commit"}, {"buildType", "build_type"}, {"fpMode", "fp_mode"}, {"qt", "qt"}, {"compiler", "compiler"}};
const char* const kOutcomes[] = {"support", "null", "contrary", "not_estimable", "not_run"};

const mg::Json& get(const mg::Json& o, std::string_view k) { return o[k]; }

std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::string strip(const std::string& s) {
    const char* ws = " \t\n\r\f\v\x1c\x1d\x1e\x1f";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

std::string joinComma(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}

std::string pyBool(bool b) { return b ? "True" : "False"; }
std::string pyOpt(const std::optional<std::string>& s) { return s ? *s : "None"; }

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
bool isDir(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p, ec);
}

fs::path resolved(const fs::path& p) {
    std::error_code ec;
    fs::path r = fs::weakly_canonical(fs::absolute(p), ec);
    return ec ? fs::absolute(p).lexically_normal() : r;
}

void setPathVar(const std::string& value) { mg::platform::setEnv("PATH", value); }

// qt_path_env: the Qt bin folder appended to PATH when the build tree's CMakeCache.txt names Qt6_DIR
std::optional<std::string> qtBin(const fs::path& folder) {
    for (const fs::path& cache : {folder.parent_path() / "CMakeCache.txt", folder / "CMakeCache.txt"}) {
        if (!isFile(cache)) continue;
        const auto text = readTextLf(cache);
        if (!text) continue;
        for (const auto& line : splitLf(*text)) {
            if (line.rfind("Qt6_DIR:", 0) != 0) continue;
            const auto eq = line.find('=');
            fs::path d = pathFromUtf8(strip(eq == std::string::npos ? "" : line.substr(eq + 1)));
            return pathToUtf8(d.parent_path().parent_path().parent_path() / "bin");
        }
        return std::nullopt;
    }
    return std::nullopt;
}

// version_json: (parsed `--version --json` object or null, detail)
std::pair<mg::Json, std::string> versionJson(const fs::path& exe, const std::optional<std::string>& extraPath) {
    const std::string saved = mg::platform::getEnv("PATH").value_or("");
    if (extraPath) setPathVar(saved + (mg::platform::kWindows ? ";" : ":") + *extraPath);
    std::error_code ec;
    const ProcResult r = runProgram(pathToUtf8(exe), {"--version", "--json"}, fs::current_path(ec));
    if (extraPath) setPathVar(saved);
    if (r.rc == -1) return {mg::Json(), "could not run: FileNotFoundError"};
    if (r.rc != 0) return {mg::Json(), "exit " + std::to_string(r.rc)};
    std::vector<std::string> lines;
    std::string cur;
    const std::string out = strip(crlfToLf(r.out));
    for (char c : out + "\n") {
        if (c == '\n' || c == '\r') {
            lines.push_back(cur);
            cur.clear();
        } else cur.push_back(c);
    }
    if (out.empty() || lines.empty()) return {mg::Json(), "output is not JSON"};
    auto doc = parseJson(lines.back());
    if (!doc) return {mg::Json(), "output is not JSON"};
    if (!doc->isObject()) return {mg::Json(), "output is not a JSON object"};
    return {*doc, "ok"};
}

mg::Json cliRecord(const fs::path& exe, const mg::Json& doc) {
    mg::Json r = mg::Json::object();
    r["version_json"] = doc;
    r["binary_sha256_informational"] = mg::Json(fileSha256(exe).value_or(""));
    return r;
}

struct Refusal {
    std::string code, reason;
};

struct Steps {
    mg::Json list = mg::Json::array();
    void add(const std::string& name, const std::string& status, const std::string& detail) {
        mg::Json s = mg::Json::object();
        s["step"] = mg::Json(name);
        s["status"] = mg::Json(status);
        s["detail"] = mg::Json(detail);
        list.push(s);
    }
};

Refusal refusal(const std::string& code, const std::string& detail) {
    return {code, detail.empty() ? code : code + ": " + detail};
}

// check_evidence_build: reason ("ok" or "wrong_build: ...") and the provenance gathered so far
std::string checkEvidenceBuild(const mg::Json& record, const fs::path& binRoot, const std::vector<std::string>& configs,
                               mg::Json& prov) {
    prov = mg::Json::object();
    if (!record.isObject() || !get(record, "configurations").isObject())
        return "wrong_build: evidence-build record missing or without configurations";
    for (const auto& cfg : configs) {
        const mg::Json& rec = get(get(record, "configurations"), cfg);
        if (!rec.isObject()) return "wrong_build: configuration " + cfg + " not in the evidence-build record";
        const fs::path folder = binRoot / cfg;
        if (!isDir(folder)) return "wrong_build: configuration folder " + cfg + " missing under --bin-root";
        if (!py::truthy(get(rec, "clis"))) return "wrong_build: configuration " + cfg + " lists no CLI";
        mg::Json entry = mg::Json::object();
        for (const char* k : {"preset", "build_type", "fp_mode", "qt", "compiler", "engine_version"}) entry[k] = get(rec, k);
        entry["clis"] = mg::Json::object();
        mg::Json want = rec;
        want["source_commit"] = get(record, "source_commit");
        std::vector<std::string> names;
        if (get(rec, "clis").isArray())
            for (const auto& n : get(rec, "clis").asArray()) names.push_back(py::str(n));
        else if (get(rec, "clis").isObject())
            for (const auto& [n, v] : get(rec, "clis").asObject()) names.push_back(n);
        for (const auto& name : names) {
            const fs::path p = exePath(folder, name);
            if (!isFile(p)) return "wrong_build: " + name + " missing in " + cfg;
            auto [doc, detail] = versionJson(p, std::nullopt);
            if (doc.isNull()) return "wrong_build: " + name + " " + cfg + " --version --json " + detail;
            for (const auto& [gotKey, recKey] : kVersionFields)
                if (!py::eq(get(doc, gotKey), get(want, recKey)))
                    return "wrong_build: " + name + " " + cfg + " " + recKey + " " + py::repr(get(doc, gotKey)) +
                           " != " + py::repr(get(want, recKey));
            entry["clis"][name] = cliRecord(p, doc);
        }
        prov[cfg] = entry;
    }
    return "ok";
}

bool samePath(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    const bool same = fs::equivalent(a, b, ec);
    return !ec && same;
}

// MG-769 amendment 001 (FZ-01 F3): a registered run uses only the frozen folder. --bin-root must be the evidence-build
// record's bin_root (a relative record path is read against --root, where build-freeze writes it), and the running
// mg_evidence (whose folder also gives the poller and every sibling child) and mg_evidence_poll must be in
// <bin-root>/release. "ok" or the wrong_build reason.
// Research ruling (b), E26 arm B: with --cleanroom-record (argv only) the bin-root must be exactly the clean-room
// folder the parent E26 run recorded, for the clean-room worktree it recorded (--root), at the evidence-build
// source_commit, with every top-level file of <bin-root>/release listed in the parent's record at the same sha256.
// The CLIs' version fields are checked against the evidence-build record before (checkEvidenceBuild, the T017 rule).
std::string cleanroomReason(const mg::Json& cr, const mg::Json& record, const fs::path& root, const fs::path& binRoot) {
    if (!(get(cr, "schema") == mg::Json("midigenesis.r6.cleanroom_build.v1")) || !(get(cr, "parent_entry") == mg::Json("E26")))
        return "wrong_build: --cleanroom-record is not an E26 clean-room record";
    if (!get(cr, "root").isString() || !samePath(resolved(pathFromUtf8(get(cr, "root").asString())), resolved(root)))
        return "wrong_build: --root is not the clean-room worktree the parent E26 run recorded (a clean-room folder "
               "serves only E26's nested run)";
    if (!py::eq(get(cr, "commit"), get(record, "source_commit")))
        return "wrong_build: clean-room commit " + py::str(get(cr, "commit")) + " != evidence-build source_commit " +
               py::str(get(record, "source_commit"));
    if (!get(cr, "bin_root").isString() || !samePath(resolved(pathFromUtf8(get(cr, "bin_root").asString())), binRoot))
        return "wrong_build: --bin-root " + pathToUtf8(binRoot) + " is not the clean-room folder the parent E26 run recorded";
    const mg::Json& sums = get(cr, "binary_sha256");
    if (!sums.isObject() || sums.asObject().empty()) return "wrong_build: the clean-room record lists no binary";
    const fs::path release = binRoot / "release";
    for (const auto& [name, want] : sums.asObject())
        if (!(mg::Json(fileSha256(release / pathFromUtf8(name)).value_or("missing")) == want))
            return "wrong_build: " + name + " in the clean-room folder differs from the parent's recorded sha256";
    std::error_code ec;
    for (const auto& de : fs::directory_iterator(release, ec))
        if (de.is_regular_file(ec) && !sums.contains(pathToUtf8(de.path().filename())))
            return "wrong_build: " + pathToUtf8(de.path().filename()) + " in the clean-room folder is not in the parent's record";
    return "ok";
}

std::string frozenLocationReason(const mg::Json& record, const fs::path& root, const fs::path& binRoot,
                                 const mg::Json* cleanroom) {
    if (cleanroom) {
        const std::string why = cleanroomReason(*cleanroom, record, root, binRoot);
        if (why != "ok") return why;
    } else {
        const mg::Json& rb = get(record, "bin_root");
        if (!rb.isString() || rb.asString().empty()) return "wrong_build: the evidence-build record names no bin_root";
        fs::path recorded = pathFromUtf8(rb.asString());
        if (recorded.is_relative()) recorded = root / recorded;
        if (!samePath(resolved(recorded), binRoot))
            return "wrong_build: --bin-root " + pathToUtf8(binRoot) + " is not the evidence-build record's bin_root " +
                   rb.asString();
    }
    const fs::path release = binRoot / "release";
    const fs::path self = programDir();
    if (self.empty() || !samePath(self, release))
        return "wrong_build: the running mg_evidence (" + (self.empty() ? std::string("folder unknown") : pathToUtf8(self)) +
               ") is not the frozen " + pathToUtf8(release) + "/mg_evidence";
    if (!isFile(exePath(release, "mg_evidence_poll")))
        return "wrong_build: mg_evidence_poll missing in " + pathToUtf8(release);
    return "ok";
}

bool isWord(char c) {
    const auto u = static_cast<unsigned char>(c);
    return (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '_';
}

// NUMERIC_MARGIN = \bmargin\b[^0-9\n]{0,12}?\d (re.I), counted in code points
bool numericMargin(const std::string& s) {
    for (std::size_t at = 0; at + 6 <= s.size(); ++at) {
        if (lowerAscii(s.substr(at, 6)) != "margin" || (at > 0 && isWord(s[at - 1])) ||
            (at + 6 < s.size() && isWord(s[at + 6])))
            continue;
        std::size_t p = at + 6;
        for (int k = 0; k <= 12 && p < s.size(); ++k) {
            if (s[p] >= '0' && s[p] <= '9') return true;
            if (k == 12 || s[p] == '\n') break;
            ++p;
            while (p < s.size() && (static_cast<unsigned char>(s[p]) & 0xC0) == 0x80) ++p;
        }
    }
    return false;
}

}  // namespace

std::optional<std::string> notOwnGitTree(const fs::path& root) {
    const ProcResult top = runGit(root, {"rev-parse", "--show-toplevel"});
    const std::string shown = strip(top.out);
    if (top.rc != 0 || shown.empty()) return std::string("not a git tree");
    if (!samePath(resolved(pathFromUtf8(shown)), resolved(root)))
        return std::string("not a git tree (its repository's top level is not --root)");
    return std::nullopt;
}

IgnoredStatus ignoredTreeStatus(const fs::path& root) {
    // a root inside another checkout is never read through that checkout: status runs only on the root's own repository
    if (const auto why = notOwnGitTree(root)) return {-2, *why};
    std::vector<std::string> args = {"status", "--porcelain", "--untracked-files=all", "--ignored", "--"};
    for (const char* p : kInputClassPaths) args.emplace_back(p);
    const ProcResult r = runGit(root, args);
    return {r.rc, r.out};
}

std::optional<std::string> tempInsideRepository(const fs::path& root) {
    const char* names[] = {"TEMP", "TMP", "TMPDIR"};
    for (const char* name : names) {
        const auto v = mg::platform::getEnv(name);
        if (!v || v->empty()) continue;
        const fs::path temp = resolved(pathFromUtf8(*v));
        const fs::path r = resolved(root);
        const std::string t = pathToUtf8(temp), rr = pathToUtf8(r);
        auto under = [](std::string a, std::string b) {  // a is b or below it (case-insensitive on Windows)
            for (auto* s : {&a, &b})
                for (char& c : *s) {
                    if (c == '\\') c = '/';
                    if (mg::platform::kWindows && c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
                }
            while (!b.empty() && b.back() == '/') b.pop_back();
            return a == b || a.rfind(b + "/", 0) == 0;
        };
        if (under(t, rr)) return std::string(name) + " lies inside --root";
        std::error_code ec;
        if (!fs::is_directory(temp, ec)) continue;
        const ProcResult top = runGit(temp, {"rev-parse", "--show-toplevel"});
        if (top.rc == 0 && !strip(top.out).empty()) return std::string(name) + " lies inside a git repository";
    }
    return std::nullopt;
}

PreflightOptions::Tree readRegisteredTree(const fs::path& root) {
    PreflightOptions::Tree t;
    if (const auto why = notOwnGitTree(root)) {  // no git command runs over an enclosing checkout
        t.headRc = t.statusRc = -1;
        t.ignoredRc = -2;
        t.ignoredOut = *why;
        return t;
    }
    const ProcResult head = runGit(root, {"rev-parse", "HEAD"});
    const ProcResult status = runGit(root, {"status", "--porcelain"});
    t.headRc = head.rc;
    t.headOut = head.out;
    t.statusRc = status.rc;
    t.statusOut = status.out;
    const IgnoredStatus ig = ignoredTreeStatus(root);
    t.ignoredRc = ig.rc;
    t.ignoredOut = ig.out;
    return t;
}

PreflightOptions::Tree readDryTree(const fs::path& root) {
    PreflightOptions::Tree t;
    if (notOwnGitTree(root)) {  // never read an enclosing checkout
        t.headRc = t.statusRc = -1;
        return t;
    }
    const ProcResult head = runGit(root, {"rev-parse", "HEAD"});
    const ProcResult status = runGit(root, {"status", "--porcelain"});
    t.headRc = head.rc;
    t.headOut = head.out;
    t.statusRc = status.rc;
    t.statusOut = status.out;
    return t;
}

Preflight runPreflight(const fs::path& root, const PreflightOptions& o) {
    const std::string eid = upper(o.entry);
    if (!entryIdOk(eid))
        throw EvidenceError(kExitUsage, "evidence.usage.entry", "entry id " + py::repr(mg::Json(o.entry)) + " is not of the form Exx");
    if (o.binRoot && o.devBin)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--bin-root and --dev-bin exclude each other");
    const std::string mode = (o.binRoot && !o.dryRun && !o.mock) ? "registered" : "dry";
    const bool registered = mode == "registered";
    const FreezeLoad l = loadFreezeEntries(root);
    const FreezeEntry* e = l.find(eid);
    if (!e)
        throw EvidenceError(kExitUsage, "evidence.usage.entry",
                            "entry " + eid + " is not registered in " + std::string(kExperimentsFile));
    // the driving tree, read before anything else
    PreflightOptions::Tree t;
    if (o.tree) {
        t = *o.tree;
    } else if (registered) {
        t = readRegisteredTree(root);
    } else {
        t = readDryTree(root);
    }
    const std::optional<std::string> commit = t.headRc == 0 ? std::optional<std::string>(strip(t.headOut)) : std::nullopt;
    const bool clean = t.statusRc == 0 && strip(t.statusOut).empty();
    const std::string treeState = t.statusRc != 0 ? "not a git tree" : (strip(t.statusOut).empty() ? "clean" : "uncommitted changes");

    const mg::Json frozen = readFrozen(root).value_or(mg::Json::object());
    const mg::Json frozenEntry = get(get(frozen, "entries"), eid);
    const mg::Json rulesWant = get(get(frozen, "claim_table_rules"), "sha256");
    const std::optional<std::string> rulesSha = claimRulesSha256(root);
    const bool rulesFrozen = rulesSha && rulesWant == mg::Json(*rulesSha);
    const std::optional<mg::Json> fixture = readJson(root / pathFromUtf8(kFixtureManifestFile));
    const mg::Json setSha = fixture ? get(*fixture, "set_sha256") : mg::Json();
    std::vector<std::pair<std::string, fs::path>> binDirs;
    for (const char* cfg : kConfigs) {
        if (o.binRoot && isDir(*o.binRoot / cfg)) binDirs.push_back({cfg, resolved(*o.binRoot / cfg)});
        else if (!o.binRoot && o.devBin) binDirs.push_back({cfg, resolved(*o.devBin)});
    }
    auto binDir = [&](const std::string& cfg) -> const fs::path* {
        for (const auto& [c, p] : binDirs)
            if (c == cfg) return &p;
        return nullptr;
    };
    std::string nn = eid.substr(1);
    while (nn.size() < 2) nn = "0" + nn;
    const std::string analysisRel = "scripts/experiments/e" + nn + "/analysis.py";

    Steps steps;
    mg::Json deviations = mg::Json::array();
    mg::Json provenance = mg::Json::object();
    std::string methodGate = "skipped";
    std::vector<std::string> methodsRefused;
    std::optional<std::string> fallbackUsed;
    std::optional<Refusal> refused;
    mg::Json record;

    auto run = [&]() -> std::optional<Refusal> {
        // check_freeze
        if (e->indexSha256 != e->sha256 || !(frozenEntry == mg::Json(e->sha256))) {
            steps.add("entry_hash", "fail",
                      "computed " + e->sha256 + ", Index " + pyOpt(e->indexSha256) + ", frozen " + py::str(frozenEntry));
            return refusal("freeze_mismatch", eid + " computed " + e->sha256 + " registered " + pyOpt(e->indexSha256) +
                                                  " frozen " + py::str(frozenEntry));
        }
        steps.add("entry_hash", "pass", e->sha256);
        const auto fresh = readFrozen(root);
        const auto problems = multiplicityProblems(root, fresh ? *fresh : mg::Json(), l);
        if (!problems.empty()) {
            std::string j;
            for (const auto& p : problems) j += (j.empty() ? "" : "; ") + p;
            steps.add("multiplicity_registry", "fail", j);
            return refusal("freeze_mismatch", j);
        }
        steps.add("multiplicity_registry", "pass", py::str(get(get(*fresh, "multiplicity_registry"), "sha256")));
        // check_analysis
        if (!isFile(root / pathFromUtf8(analysisRel))) {
            steps.add("analysis_module", "fail", "missing");
            return refusal("analysis_missing", analysisRel);
        }
        steps.add("analysis_module", "pass", analysisRel);
        // check_rules
        if (!registered) {
            steps.add("claim_table_rules", "skipped", "dry run (frozen: " + pyBool(rulesFrozen) + ")");
        } else if (!rulesFrozen) {
            steps.add("claim_table_rules", "fail", "file " + pyOpt(rulesSha) + ", frozen " + py::str(rulesWant));
            return refusal("rules_not_frozen",
                           std::string(kRulesFile) + " sha256 " + pyOpt(rulesSha) + " != frozen " + py::str(rulesWant));
        } else {
            steps.add("claim_table_rules", "pass", *rulesSha);
        }
        // check_build
        if (!registered) {
            for (const auto& cfg : e->configurations) {
                const fs::path* folder = binDir(cfg);
                if (!folder) continue;
                const auto extra = qtBin(*folder);
                mg::Json clis = mg::Json::object();
                for (const char* name : kStudioClis) {
                    const fs::path p = exePath(*folder, name);
                    if (isFile(p)) clis[name] = cliRecord(p, versionJson(p, extra).first);
                }
                provenance[cfg]["clis"] = clis;
            }
            steps.add("evidence_build", "skipped", binDirs.empty() ? "dry run without binaries" : "dry run (binaries not checked)");
        } else {
            // E26 arm B (ruling (b)): the parent's evidence-build record comes with the clean-room record (argv), since
            // the clean-room worktree at the freeze commit cannot hold the record written after it
            std::optional<mg::Json> cleanroom;
            if (o.cleanroomRecord) {
                cleanroom = readJson(*o.cleanroomRecord);
                if (!cleanroom || !cleanroom->isObject()) {
                    steps.add("evidence_build", "fail", "clean-room record unreadable");
                    return refusal("wrong_build", "--cleanroom-record " + pathToUtf8(*o.cleanroomRecord) + " unreadable");
                }
            }
            // MG-1743: a future freeze's record kept outside the root (--evidence-record, checked by checkEvidenceRecord)
            const auto rec = cleanroom ? std::optional<mg::Json>((*cleanroom)["evidence_build"])
                             : o.evidenceRecord ? readJson(*o.evidenceRecord)
                                                : readJson(root / pathFromUtf8(kEvidenceBuildFile));
            if (!rec || (cleanroom && !rec->isObject())) {
                steps.add("evidence_build", "fail", "record missing");
                return refusal("wrong_build", std::string(kEvidenceBuildFile) + " missing");
            }
            record = *rec;
            std::string reason = checkEvidenceBuild(record, resolved(*o.binRoot), e->configurations, provenance);
            if (reason == "ok")
                // a relative bin_root is read against the root, or against the outside record's folder (MG-1743)
                reason = frozenLocationReason(record, o.evidenceRecord ? resolved(*o.evidenceRecord).parent_path() : root,
                                              resolved(*o.binRoot), cleanroom ? &*cleanroom : nullptr);
            if (reason != "ok") {
                steps.add("evidence_build", "fail", reason);
                const auto c = reason.find(": ");
                return refusal(reason.substr(0, c), c == std::string::npos ? "" : reason.substr(c + 2));
            }
            steps.add("evidence_build", "pass",
                      (o.evidenceRecord ? "record " + pathToUtf8(resolved(*o.evidenceRecord)) + ", bin_root " +
                                              pathToUtf8(resolved(*o.binRoot)) + ", "
                                        : std::string()) +
                          "source commit " + py::str(get(record, "source_commit")));
        }
        // check_fixture
        if (!registered) {
            steps.add("fixture_manifest", "skipped",
                      !fixture ? std::string(kFixtureManifestFile) + " missing (recorded as null)"
                               : "dry run (set " + py::str(setSha) + ")");
        } else {
            const mg::Json want = get(record, "fixture_set_sha256");
            if (!fixture || !py::eq(setSha, want)) {
                steps.add("fixture_manifest", "fail", "set " + py::str(setSha) + ", record " + py::str(want));
                return refusal("fixture_mismatch", "fixture set " + py::str(setSha) + " != evidence build " + py::str(want));
            }
            steps.add("fixture_manifest", "pass", py::str(setSha));
        }
        // MG-769 amendment 001 (FZ-02 safeguard 5, research certificate B): a registered run's TEMP/TMP/TMPDIR lies
        // outside every git checkout (a folder made there without its own .git must never resolve to a checkout).
        // Checked before the clean tree: the process helper captures git's stderr through a file in TEMP, so a TEMP
        // under --root makes the tree read dirty and would hide this reason. Only a refusal adds a step, so the passing
        // step list is unchanged.
        if (registered) {
            if (const auto why = tempInsideRepository(root)) {
                steps.add("temp_folder", "fail", *why);
                return refusal("dirty_tree", *why + " (the temporary folder must lie outside every git checkout)");
            }
        }
        // check_clean
        if (!registered) {
            steps.add("clean_tree", "skipped", "dry run (clean: " + pyBool(clean) + ")");
        } else if (t.ignoredRc == -2) {
            // MG-769 amendment 001 (FZ-02 safeguard 2): --root is not its own repository (e.g. a folder inside another
            // checkout); refused without reading the enclosing checkout
            steps.add("clean_tree", "fail", strip(t.ignoredOut));
            return refusal("dirty_tree", "the driving tree has uncommitted changes or is not a git tree (" +
                                             strip(t.ignoredOut) + ")");
        } else if (!clean) {
            steps.add("clean_tree", "fail", treeState);
            return refusal("dirty_tree", "the driving tree has uncommitted changes or is not a git tree");
        } else if (t.ignoredRc != 0 || !strip(t.ignoredOut).empty()) {
            // MG-769 amendment 001 (FZ-02 safeguard 2): ignored or untracked files under the input classes
            const std::string listed = strip(t.ignoredOut);
            const std::string first = t.ignoredRc != 0 ? "git status failed" : listed.substr(0, listed.find('\n'));
            steps.add("clean_tree", "fail", "ignored or untracked files under the input classes: " + first);
            return refusal("dirty_tree", "ignored or untracked files under the input classes (" + first + ")");
        } else {
            steps.add("clean_tree", "pass", pyOpt(commit));
        }
        // check_methods
        if (!e->confirmatory) {
            steps.add("method_gate", "skipped", "weight " + (e->weight.empty() ? std::string("-") : e->weight) +
                                                    " (no inferential primary)");
            return std::nullopt;
        }
        methodGate = "checked";
        const auto vm = readJson(root / pathFromUtf8(kValidatedMethodsFile));
        const mg::Json methods = vm && vm->isObject() && get(*vm, "methods").isObject() ? get(*vm, "methods") : mg::Json::object();
        auto validated = [&](const std::string& id) {
            return get(methods, id).isObject() && get(get(methods, id), "status") == mg::Json("validated");
        };
        for (const auto& m : e->methods)
            if (!validated(m)) methodsRefused.push_back(m);
        if (methodsRefused.empty()) {
            steps.add("method_gate", "pass", e->methods.empty() ? "no methods named" : joinComma(e->methods));
            return std::nullopt;
        }
        if (o.useFallback && e->fallback && (*e->fallback == "descriptive" || validated(*e->fallback))) {
            fallbackUsed = e->fallback;
            deviations.push(mg::Json("method " + joinComma(methodsRefused) + " refused (not validated in " +
                                     kValidatedMethodsFile + "); pre-named fallback " + *e->fallback + " used"));
            steps.add("method_gate", "pass", "refused " + joinComma(methodsRefused) + "; fallback " + *e->fallback + " used");
            return std::nullopt;
        }
        steps.add("method_gate", "fail", "not validated: " + joinComma(methodsRefused));
        return refusal("method_not_validated", joinComma(methodsRefused));
    };
    refused = run();

    mg::Json r = mg::Json::object();
    r["schema"] = mg::Json(kPreflightSchema);
    r["entry"] = mg::Json(eid);
    r["mode"] = mg::Json(mode);
    r["steps"] = steps.list;
    r["outcome"] = mg::Json(refused ? "refused" : "pass");
    if (refused) {
        r["refusal"]["code"] = mg::Json(refused->code);
        r["refusal"]["reason"] = mg::Json(refused->reason);
    } else {
        r["refusal"] = mg::Json();
    }
    r["deviations"] = deviations;
    r["provenance"] = provenance;
    r["method_gate"] = mg::Json(methodGate);
    mg::Json mr = mg::Json::array();
    for (const auto& m : methodsRefused) mr.push(mg::Json(m));
    r["methods_refused"] = mr;
    r["fallback_used"] = fallbackUsed ? mg::Json(*fallbackUsed) : mg::Json();
    return {refused ? kExitRefused : kExitOk, r};
}

std::vector<std::string> validateResult(const mg::Json& res, const std::string& entryId, bool confirmatory,
                                        const mg::Json& registry) {
    if (!res.isObject()) return {"result is not an object"};
    const mg::Json& outcome = get(res, "outcome");
    bool known = false;
    for (const char* k : kOutcomes) known = known || outcome == mg::Json(k);
    if (!known) return {"outcome " + py::repr(outcome) + " not in support, null, contrary, not_estimable, not_run"};
    std::vector<std::string> out = resultPProblems(res, entryId, registry);
    const mg::Json& primary = get(res, "primary");
    const std::string oc = outcome.asString();
    if (oc == "not_estimable" || oc == "not_run") {
        const mg::Json& reason = get(res, "reason");
        if (!reason.isString() || strip(reason.asString()).empty()) out.push_back(oc + " needs a reason");
        if (oc == "not_estimable" && !(get(res, "coverage").isArray() && get(res, "coverage").size() > 0))
            out.push_back("not_estimable needs a non-empty coverage table");
        return out;
    }
    if (!primary.isObject()) {
        out.push_back("primary block missing");
        return out;
    }
    if (!py::isNumber(get(primary, "estimate"))) out.push_back("primary.estimate missing or not a number");
    const mg::Json& mde = get(primary, "mde");
    if (confirmatory) {
        const mg::Json& iv = get(primary, "interval");
        const mg::Json& p = get(primary, "p_raw");
        if (!py::isNumber(mde)) out.push_back("primary.mde missing or not a number");
        const bool ivOk = iv.isArray() && iv.size() == 2 && py::isNumber(iv.asArray()[0]) && py::isNumber(iv.asArray()[1]);
        if (!ivOk) out.push_back("primary.interval missing (two numbers required for a contrast entry)");
        if (!(py::isNumber(p) && p.asDouble() >= 0.0 && p.asDouble() <= 1.0))
            out.push_back("primary.p_raw missing or outside [0, 1]");
    } else if (!(py::isNumber(mde) || (mde.isString() && mde.asString().rfind("not_applicable", 0) == 0))) {
        out.push_back("primary.mde missing (a number or a 'not_applicable ...' statement)");
    }
    return out;
}

std::string evidenceBuildReason(const mg::Json& record, const fs::path& binRoot, const std::vector<std::string>& configs) {
    mg::Json prov;
    return checkEvidenceBuild(record, binRoot, configs, prov);
}

std::optional<std::string> clusterCountReason(const fs::path& root, bool confirmatory, const std::vector<long long>& counts) {
    if (!confirmatory || counts.empty()) return std::nullopt;
    const auto vm = readJson(root / pathFromUtf8(kValidatedMethodsFile));
    const mg::Json none;
    const mg::Json& row = vm ? get(get(*vm, "methods"), "cluster_bootstrap_ci") : none;
    const mg::Json k = get(row, "status") == mg::Json("validated") ? get(row, "min_clusters") : mg::Json();
    const long long smallest = *std::min_element(counts.begin(), counts.end());
    if (k.isNull()) return "method_not_validated: cluster_bootstrap_ci";
    if (k.isNumber() && static_cast<double>(smallest) < k.asDouble())
        return "method_not_validated: cluster_bootstrap_ci below " + py::str(k) + " clusters";
    return std::nullopt;
}

std::vector<WordingRow> wordingProblems(const std::string& textIn) {
    static const std::regex overclaim("\\b(?:no effect(?! size)|no difference|did not change|same as)\\b", std::regex::icase);
    static const std::regex significant("\\b(?:non-?\\s?)?significant(?:ly)?\\b", std::regex::icase);
    static const std::regex claimReason("\\bC[0-9][0-9]-R[0-9]+\\b");
    static const std::string quoted = "Back to the paper: \"";
    const auto lines = splitLf(crlfToLf(textIn));
    std::vector<WordingRow> out;
    std::vector<std::pair<int, std::string>> para;
    auto close = [&]() {
        std::string body;
        for (std::size_t i = 0; i < para.size(); ++i) body += (i ? "\n" : "") + para[i].second;
        const std::string lowBody = lowerAscii(body);
        for (const auto& [no, t] : para) {
            for (std::sregex_iterator it(t.begin(), t.end(), overclaim), end; it != end; ++it)
                if (lowBody.find("equivalent within") == std::string::npos) out.push_back({no, "overclaim", it->str()});
            for (std::sregex_iterator it(t.begin(), t.end(), significant), end; it != end; ++it)
                if (!(lowBody.find("adjusted p") != std::string::npos && std::regex_search(body, claimReason)))
                    out.push_back({no, "unadjusted_significant", it->str()});
        }
        para.clear();
    };
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& t = lines[i];
        if (strip(t).empty()) close();
        else if (t.rfind(quoted, 0) != 0) para.push_back({static_cast<int>(i + 1), t});
    }
    close();
    std::vector<std::string> ownLines;
    for (const auto& t : lines)
        if (t.rfind(quoted, 0) != 0) ownLines.push_back(t);
    std::string own;
    for (std::size_t i = 0; i < ownLines.size(); ++i) own += (i ? "\n" : "") + ownLines[i];
    for (std::size_t i = 0; i < ownLines.size(); ++i) {
        const std::string& t = ownLines[i];
        const std::string head = "- Outcome: null";
        if (t.rfind(head, 0) != 0 || (t.size() > head.size() && isWord(t[head.size()]))) continue;
        const int at = static_cast<int>(i + 1);
        if (!(numericMargin(own) || lowerAscii(own).find("margin: not declared") != std::string::npos))
            out.push_back({at, "null_without_margin", "null result names no margin"});
        if (own.find("MDE") == std::string::npos) out.push_back({at, "null_without_mde", "null result names no MDE"});
        break;
    }
    std::stable_sort(out.begin(), out.end(), [](const WordingRow& a, const WordingRow& b) { return a.line < b.line; });
    return out;
}

EvidenceRecordCheck checkEvidenceRecord(const fs::path& root, const fs::path& file, const std::optional<fs::path>& binRoot) {
    EvidenceRecordCheck c;
    const auto refuse = [&c](const std::string& code, const std::string& reason) {
        c.code = code;
        c.reason = reason;
        return c;
    };
    const fs::path rec = resolved(file), top = resolved(root);
    for (fs::path p = rec; !p.empty(); p = p.parent_path()) {
        if (samePath(p, top))
            return refuse("evidence_record_inside_root", "--evidence-record " + pathToUtf8(rec) + " lies inside the root " +
                                                             pathToUtf8(top) + "; a future freeze keeps its record outside");
        if (p == p.parent_path()) break;
    }
    const auto record = readJson(rec);
    if (!record || !record->isObject())
        return refuse("wrong_build", "--evidence-record " + pathToUtf8(rec) + " is missing or not a JSON object");
    const mg::Json& rb = get(*record, "bin_root");
    const mg::Json& sc = get(*record, "source_commit");
    if (!rb.isString() || rb.asString().empty()) return refuse("wrong_build", "the evidence-build record names no bin_root");
    if (!sc.isString() || sc.asString().empty())
        return refuse("wrong_build", "the evidence-build record names no source_commit");
    fs::path recorded = pathFromUtf8(rb.asString());
    if (recorded.is_relative()) recorded = rec.parent_path() / recorded;
    c.binRoot = resolved(recorded);
    if (binRoot && !samePath(resolved(*binRoot), c.binRoot))
        return refuse("wrong_build", "--bin-root " + pathToUtf8(resolved(*binRoot)) +
                                         " is not the evidence-build record's bin_root " + pathToUtf8(c.binRoot));
    const ProcResult head = runGit(root, {"rev-parse", "HEAD"});
    const std::string h = head.rc == 0 ? strip(head.out) : std::string();
    if (h != sc.asString())
        return refuse("not_freeze_head", "HEAD " + (h.empty() ? std::string("unknown") : h) +
                                             " is not the evidence-build record's source_commit " + sc.asString() +
                                             "; a registered run starts at the freeze head");
    return c;
}

}  // namespace mgevidence
