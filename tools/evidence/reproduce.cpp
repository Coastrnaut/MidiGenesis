// `mg_evidence reproduce` (MG-954): scripts/experiments/evidence.py Compare, shadow_root, reproduce and
// reproduce_main in C++. The build is checked against the evidence-build record (MG-916); `mg_evidence run-all
// --rerun-all` re-runs every registered entry into <out>/pipeline; the claim table and the Results v2 tables are
// re-rendered from the re-run results in a shadow root (MG-911/914) and every value is compared with the committed one
// under the three frozen classes (timing, volatile, exact). Declared differences (equivalence.md): the re-run is
// `mg_evidence run-all`; a run-all summary without `outcome` exits 5 naming the key (Python read it as null); an --out
// that is or lies under a run of record is refused (exit 2); the root defaults to the current folder.
// Portable standard C++; no Qt, no network.
#include "bundle.h"
#include "canonjson.h"
#include "claims.h"
#include "cli.h"
#include "coverage.h"
#include "experiments.h"
#include "files.h"
#include "proc.h"
#include "pyfmt.h"
#include "refusals.h"
#include "reproduce.h"
#include "reproduce_track.h"
#include "runner_checks.h"
#include "status_guard.h"
#include "tables.h"

#include <algorithm>
#include <regex>
#include <map>
#include <set>

namespace mgevidence {

namespace {

using mg::Json;

constexpr const char* kSchema = "midigenesis.r6.reproduce.v1";
constexpr const char* kOut = "out/reproduce";
constexpr const char* kEvidenceBuild = "docs/lab/engineering/rounds/round6/evidence-build.json";
constexpr const char* kResults = kReproduceResults;
constexpr const char* kInventory = "docs/lab/round6/inventory.md";
constexpr const char* kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
constexpr const char* kTableSpecs = "docs/lab/engineering/rounds/round6/evidence-release/table-specs";
const char* const kShadowFiles[] = {"docs/lab/round6/experiments-r6.md", "scripts/experiments/frozen.json",
                                    "docs/lab/engineering/rounds/round6/claim-table-rules.md",
                                    "scripts/experiments/multiplicity_registry.json", "docs/lab/round6/inventory.md"};
const char* const kRunFiles[] = {"result.json", "manifest.json"};
const std::vector<std::string> kTimingKeys = {"start_utc", "end_utc", "started_utc", "ended_utc",
                                              "wall_ms",   "duration_s", "duration_ms"};
const std::vector<std::string> kTimingEntries = {"E46"};

// MG-769 amendment 001 (research acceptance 2026-12-09): run_environment is EXCLUDED from the comparison (as the
// bundle's VOLATILE_KEYS exclude it), never counted, and reported beside it: both runs' records and every field that
// differs, for information only (no failure rule)
const std::vector<std::string> kExcludedKeys = {"run_environment"};

// REPRODUCE_VOLATILE: (the bundle's VOLATILE_KEYS | {driving_commit}) - TIMING_KEYS - the excluded keys, sorted
std::vector<std::string> reproduceVolatile() {
    std::set<std::string> v = {"started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s",
                               "elapsed_ms", "host", "hostname", "pid", "cwd", "binary_sha256_informational",
                               "envelope_sha256", "manifest_sha256", "samples", "achieved_interval_ms", "bound_sweeps",
                               "recorded_inputs", "driving_commit"};
    for (const auto& t : kTimingKeys) v.erase(t);
    return {v.begin(), v.end()};
}

Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::string pyStrOf(const Json& v) { return v.isString() ? v.asString() : pyStr(v); }

// run_environment fields as dotted names (drives.temp, variables.MG_EVIDENCE); a non-object value is one field
void flattenEnv(const Json& v, const std::string& path, std::map<std::string, Json>& out) {
    if (v.isObject() && !v.asObject().empty()) {
        for (const auto& kv : v.asObject()) flattenEnv(kv.second, path.empty() ? kv.first : path + "." + kv.first, out);
        return;
    }
    out[path] = v;
}

// One manifest's environment pair: both records side by side and every field that differs (informational)
Json environmentPair(const std::string& where, const Json* oldM, const Json* newM) {
    auto rec = [](const Json* m) { return m && m->isObject() && m->contains("run_environment") ? (*m)["run_environment"] : Json(); };
    const Json o = rec(oldM), n = rec(newM);
    std::map<std::string, Json> fo, fn;
    if (o.isObject()) flattenEnv(o, "", fo);
    if (n.isObject()) flattenEnv(n, "", fn);
    std::set<std::string> fields;
    for (const auto& kv : fo) fields.insert(kv.first);
    for (const auto& kv : fn) fields.insert(kv.first);
    Json differs = Json::array();
    for (const auto& f : fields) {
        const Json a = fo.count(f) ? fo[f] : Json("<absent>"), b = fn.count(f) ? fn[f] : Json("<absent>");
        if (pyEqual(a, b) && pyTypeName(a) == pyTypeName(b)) continue;
        Json d = Json::object();
        d["field"] = Json(f);
        d["original"] = a;
        d["rerun"] = b;
        differs.push(d);
    }
    Json e = Json::object();
    e["where"] = Json(where);
    e["original"] = o;
    e["rerun"] = n;
    e["differs"] = differs;
    return e;
}

// evidence.py Compare
struct Compare {
    Json diffs = Json::array(), timing = Json::array();
    std::int64_t volatileCount = 0, values = 0;
    const std::vector<std::string> vol = reproduceVolatile();

    void note(const std::string& where, const std::string& path, const Json& oldV, const Json& newV, bool isTiming) {
        Json d = Json::object();
        d["where"] = Json(where);
        d["path"] = Json(path);
        d["committed"] = oldV;
        d["rebuilt"] = newV;
        d["class"] = Json(isTiming ? "timing" : "exact");
        (isTiming ? timing : diffs).push(d);
    }

    static Json getOr(const Json& o, const std::string& k, const Json& def) { return o.contains(k) ? o[k] : def; }

    void json(const std::string& where, const Json& oldV, const Json& newV, const std::string& path = "",
              bool isTiming = false) {
        if (oldV.isObject() && newV.isObject()) {
            std::set<std::string> keys;
            for (const auto& kv : oldV.asObject()) keys.insert(kv.first);
            for (const auto& kv : newV.asObject()) keys.insert(kv.first);
            const std::size_t dot = path.rfind('.');
            const std::string last = dot == std::string::npos ? path : path.substr(dot + 1);
            static const std::regex sms("_(s|ms)$");
            for (const auto& k : keys) {
                const std::string sub = path.empty() ? k : path + "." + k;
                if (contains(kExcludedKeys, k)) {
                    continue;  // excluded: reported in the report's run_environment block, never compared or counted
                }
                if (contains(kTimingKeys, k) || (last == "stages" && std::regex_search(k, sms))) {
                    ++values;
                    if (!pyEqual(getOr(oldV, k, Json()), getOr(newV, k, Json())))
                        note(where, sub, getOr(oldV, k, Json()), getOr(newV, k, Json()), true);
                } else if (contains(vol, k) || (k == "detail" && pyEqual(getOr(oldV, "step", Json()), Json("clean_tree")))) {
                    ++volatileCount;
                } else if (!oldV.contains(k) || !newV.contains(k)) {
                    note(where, sub, getOr(oldV, k, Json("<absent>")), getOr(newV, k, Json("<absent>")), isTiming);
                } else {
                    json(where, oldV[k], newV[k], sub, isTiming);
                }
            }
            return;
        }
        if (oldV.isArray() && newV.isArray()) {
            const auto &a = oldV.asArray(), &b = newV.asArray();
            if (a.size() != b.size()) {
                note(where, path + ".length", Json(static_cast<std::int64_t>(a.size())),
                     Json(static_cast<std::int64_t>(b.size())), isTiming);
                return;
            }
            for (std::size_t i = 0; i < a.size(); ++i) {
                const bool tagged = a[i].isObject() && a[i].contains("step") && pyTruthy(a[i]["step"]);
                const std::string tag = tagged ? pyStrOf(a[i]["step"]) : std::to_string(i);
                json(where, a[i], b[i], path + "[" + tag + "]", isTiming);
            }
            return;
        }
        if (oldV.isString() && newV.isString() && volatileString(oldV.asString()) && volatileString(newV.asString())) {
            ++volatileCount;
            return;
        }
        ++values;
        if (!pyEqual(oldV, newV) || pyTypeName(oldV) != pyTypeName(newV)) note(where, path, oldV, newV, isTiming);
    }

    // `leftOut` names the skipped entries (MG-3811): a line that names one is not compared, only counted. Returns that
    // count over the committed and the rebuilt text.
    std::int64_t text(const std::string& where, const std::string& oldT, const std::string& newT,
                      const std::set<std::string>& leftOut) {
        std::int64_t dropped = 0;
        auto named = [&](const std::string& l) {
            return std::any_of(leftOut.begin(), leftOut.end(), [&](const std::string& id) {
                return guard::holdsId(l, id) || guard::holdsId(l, "E-" + id.substr(1));
            });
        };
        auto split = [&](const std::string& s) {
            const std::string t = crlfToLf(s);
            std::vector<std::pair<std::size_t, std::string>> out;  // the line number and the line
            std::size_t start = 0;
            for (std::size_t number = 1;; ++number) {
                const std::size_t nl = t.find('\n', start);
                const std::string l = t.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
                if (named(l)) ++dropped;
                else out.emplace_back(number, l);
                if (nl == std::string::npos) break;
                start = nl + 1;
            }
            return out;
        };
        auto a = split(oldT), b = split(newT);
        if (dropped > 0) {  // a table's marker holds the hash of all its lines, so it is about the left out ones too
            const auto marker = [&](const std::pair<std::size_t, std::string>& l) {
                const bool is = l.second.rfind("<!-- r6:table ", 0) == 0;
                dropped += is;
                return is;
            };
            a.erase(std::remove_if(a.begin(), a.end(), marker), a.end());
            b.erase(std::remove_if(b.begin(), b.end(), marker), b.end());
        }
        static const std::regex e46(R"(^\| E46 \||r6:num E-46/)");
        for (std::size_t i = 0; i < std::max(a.size(), b.size()); ++i) {
            const std::string x = i < a.size() ? a[i].second : "<absent>", y = i < b.size() ? b[i].second : "<absent>";
            ++values;
            if (x != y) {
                bool isE46 = true;
                for (const auto* s : {&x, &y})
                    if (*s != "<absent>" && !std::regex_search(*s, e46)) isE46 = false;
                note(where, "line " + std::to_string(i < a.size() ? a[i].first : b[i].first), Json(x), Json(y), isE46);
            }
        }
        return dropped;
    }
};

void copyIfFile(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    if (!fs::is_regular_file(from, ec)) return;
    fs::create_directories(to.parent_path(), ec);
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
}

// evidence.py shadow_root
void shadowRoot(const fs::path& root, const fs::path& run, const fs::path& shadow, const std::vector<std::string>& ids) {
    for (const char* rel : kShadowFiles) copyIfFile(root / pathFromUtf8(rel), shadow / pathFromUtf8(rel));
    std::error_code ec;
    if (fs::is_directory(root / pathFromUtf8(kTableSpecs), ec)) {
        fs::create_directories(shadow / pathFromUtf8(kTableSpecs), ec);
        fs::copy(root / pathFromUtf8(kTableSpecs), shadow / pathFromUtf8(kTableSpecs), fs::copy_options::recursive, ec);
    }
    for (const auto& id : ids) {
        const fs::path src = run / ("E-" + id.substr(1));
        if (!fs::is_directory(src, ec)) continue;
        for (const char* name : kRunFiles)
            copyIfFile(src / name, shadow / pathFromUtf8(kResults) / src.filename() / name);
    }
}

std::string tail(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }

}  // namespace

std::vector<std::string> reproduceEntryOrder(const fs::path& root) {
    std::vector<std::string> ids;
    const auto text = readTextLf(root / "docs/lab/round6/experiments-r6.md");
    if (!text) return ids;
    static const std::regex head("## (E[0-9]+)[ \t\r\f\v]*");
    const auto texts = entryTexts(*text);
    std::size_t start = 0;
    while (start <= text->size()) {
        std::size_t nl = text->find('\n', start);
        if (nl == std::string::npos) nl = text->size();
        const std::string line = text->substr(start, nl - start);
        std::smatch m;
        if (std::regex_match(line, m, head) && texts.count(m[1].str()) && !contains(ids, m[1].str())) ids.push_back(m[1].str());
        start = nl + 1;
    }
    return ids;
}

Json reproduceJsonDiffs(const std::string& where, const Json& committed, const Json& rebuilt) {
    Compare cmp;
    cmp.json(where, committed, rebuilt);
    return cmp.diffs;
}

// evidence.py reproduce
Json reproduceRun(const fs::path& root, const fs::path& build, const fs::path& out, const std::vector<std::string>& passThrough) {
    const auto record = readJson(root / pathFromUtf8(kEvidenceBuild));
    if (!record || !record->isObject() || !pyTruthy((*record)["source_commit"]))
        throw EvidenceError(kExitIo, "evidence.io.record",
                            std::string(kEvidenceBuild) + " missing: no evidence build to reproduce (MG-769 pending)");
    std::error_code ec;
    if (!fs::is_directory(build, ec))
        throw EvidenceError(kExitIo, "evidence.io.build", "build folder " + pathToUtf8(build.filename()) + " missing");
    Json classes = Json::object();
    classes["timing_keys"] = strings(kTimingKeys);
    classes["timing_stages"] = Json("keys under stages ending in _s or _ms");
    classes["timing_entries"] = strings(kTimingEntries);
    classes["volatile_keys"] = strings(reproduceVolatile());
    classes["volatile_strings"] = Json("ISO times and absolute paths");
    classes["excluded_keys"] = strings(kExcludedKeys);
    classes["exact"] = Json("every other value and rendered line");
    std::vector<std::string> configs;
    if ((*record)["configurations"].isObject())
        for (const auto& kv : (*record)["configurations"].asObject()) configs.push_back(kv.first);
    std::sort(configs.begin(), configs.end());
    const std::string why = evidenceBuildReason(*record, build, configs);
    Json doc = Json::object();
    doc["schema"] = Json(kSchema);
    Json bc = Json::object();
    bc["ok"] = Json(why == "ok");
    bc["reason"] = Json(why);
    doc["build_check"] = bc;
    doc["classes"] = classes;
    if (why != "ok") {
        doc["outcome"] = Json("wrong_build");
        doc["first_difference"] = Json();
        return doc;
    }
    if (fs::exists(out, ec) && !fs::is_empty(out, ec))
        throw EvidenceError(kExitIo, "evidence.io.out", "run folder " + pathToUtf8(out.filename()) + " exists and is not empty");
    fs::create_directories(out, ec);
    std::vector<std::string> runArgs = {"run-all", "--rerun-all", "--bin-root", pathToUtf8(build), "--out",
                                        pathToUtf8(out / "pipeline"), "--root", pathToUtf8(root)};
    runArgs.insert(runArgs.end(), passThrough.begin(), passThrough.end());
    // MG-769 amendment 001 (FZ-01 F2/F3): the registered re-run takes only <build>/release/mg_evidence, so it starts
    // the build's own copy when it has one (a nested run inherits the rule, as E26's do); else the one beside this
    // program, which the re-run then refuses as wrong_build
    const fs::path frozenTool = exePath(build / "release", "mg_evidence");
    const fs::path childTool = fs::is_regular_file(frozenTool, ec) ? frozenTool : exePath(programDir(), "mg_evidence");
    const ProcResult child = runProgram(pathToUtf8(childTool), runArgs, root);
    std::string trimmed = child.out;
    trimmed.erase(0, std::min(trimmed.find_first_not_of(" \t\r\n"), trimmed.size()));
    const auto summary = child.rc == 0 && !trimmed.empty() && trimmed.front() == '{' ? parseJson(child.out) : std::nullopt;
    if (!summary || !summary->isObject())
        throw EvidenceError(kExitIo, "evidence.io.run_all",
                            "run-all could not re-run the entries (exit " + std::to_string(child.rc) + "): " + tail(child.err, 400));
    if (!summary->contains("outcome"))
        throw EvidenceError(kExitValidation, "evidence.validation.missing_key", "missing_key: outcome in the run-all summary");
    // MG-3811: an entry the re-run skipped is not compared with anything and is listed apart
    const std::set<std::string> skipped = coverage::skippedIds(*summary);
    std::vector<std::string> ids;
    for (const auto& id : reproduceEntryOrder(root))
        if (!skipped.count(id)) ids.push_back(id);
    std::int64_t linesLeftOut = 0;
    Compare cmp;
    std::int64_t entries = 0, files = 0;
    Json notCommitted = Json::array(), environments = Json::array();
    for (const auto& id : ids) {
        const std::string num = id.substr(1);
        const fs::path oldDir = root / pathFromUtf8(kResults) / ("E-" + num), newDir = out / "pipeline" / ("E-" + num);
        for (const char* name : kRunFiles) {
            const auto o = readJson(oldDir / name), n = readJson(newDir / name);
            if (!o && !n) continue;
            const std::string where = "E-" + num + "/" + name;
            if (std::string(name) == "manifest.json") environments.push(environmentPair(where, o ? &*o : nullptr, n ? &*n : nullptr));
            ++files;
            if (!o || !n)
                cmp.note(where, "", Json(!o ? "<absent>" : "present"), Json(!n ? "<absent>" : "present"), false);
            else
                cmp.json(where, *o, *n, "", contains(kTimingEntries, id));
        }
        if (fs::is_regular_file(oldDir / "result.json", ec) || fs::is_regular_file(newDir / "result.json", ec)) ++entries;
    }
    const fs::path shadow = out / "shadow";
    shadowRoot(root, out / "pipeline", shadow, ids);
    std::map<std::string, std::string> rendered;
    const bool inv = fs::is_regular_file(root / pathFromUtf8(kInventory), ec);
    const bool specs = fs::is_directory(root / pathFromUtf8(kTableSpecs), ec);
    if (inv || specs) {
        try {
            const Json ft = familyTable(shadow);
            if (inv) rendered["claim-table.md"] = claimTableMd(claimTable(shadow, ft));
            if (specs)
                for (const auto& [k, v] : tablesRender(shadow, ft).files) rendered["tables/" + k] = v;
        } catch (const EvidenceError&) {
            throw;
        } catch (const std::exception& e) {
            throw EvidenceError(kExitIo, "evidence.io.shadow", std::string("shadow render: ") + e.what());
        }
    }
    std::vector<std::string> order;
    for (const auto& kv : rendered) order.push_back(kv.first);
    std::stable_sort(order.begin(), order.end(), [](const std::string& a, const std::string& b) {
        const bool ca = a != "claim-table.md", cb = b != "claim-table.md";
        return ca != cb ? ca < cb : a < b;
    });
    for (const auto& rel : order) {
        const fs::path committed = root / pathFromUtf8(kRelease) / pathFromUtf8(rel);
        if (!fs::is_regular_file(committed, ec)) {
            notCommitted.push(Json(rel));
            continue;
        }
        ++files;
        linesLeftOut += cmp.text(rel, readBytes(committed).value_or(""), rendered[rel], skipped);
    }
    const bool differs = !cmp.diffs.asArray().empty();
    // MG-3925 (rp-statistics-wrap.md section 8): "reproduced" needs at least one compared entry; when every entry was skipped
    // or none had a result, nothing was compared and the outcome says so (the exit is then not 0).
    doc["outcome"] = Json(differs ? "differs" : entries == 0 ? "nothing_compared" : "reproduced");
    if (!differs && entries == 0)
        doc["outcome_reason"] = Json("0 entries were compared (" + std::to_string(skipped.size()) +
                                     " skipped); nothing was reproduced");
    doc["run"] = Json(pathToUtf8(out.filename()));
    doc["pipeline"] = (*summary)["outcome"];
    Json compared = Json::object();
    compared["entries"] = Json(entries);
    compared["files"] = Json(files);
    compared["values"] = Json(cmp.values);
    if (coverage::has(*summary)) {
        compared["lines_left_out"] = Json(linesLeftOut);
        doc["coverage"] = (*summary)["coverage"];
    }
    doc["compared"] = compared;
    doc["first_difference"] = differs ? cmp.diffs.asArray().front() : Json();
    doc["differences"] = cmp.diffs;
    doc["timing"] = cmp.timing;
    doc["volatile_ignored"] = Json(cmp.volatileCount);
    doc["not_committed"] = notCommitted;
    Json env = Json::object();
    env["class"] = Json("excluded");
    env["note"] = Json("informational: both runs' environment records and every field that differs; never a difference "
                       "or a failure");
    env["entries"] = environments;
    doc["run_environment"] = env;
    return doc;
}

namespace {

// FR-008: never an output folder that is or lies under a run of record
bool runOfRecord(const fs::path& root, const fs::path& out) {
    std::error_code ec;
    const fs::path results = (root / pathFromUtf8(kResults)).lexically_normal();
    const fs::path release = (root / pathFromUtf8(kRelease)).lexically_normal();
    for (fs::path p = out.lexically_normal(); !p.empty(); p = p.parent_path()) {
        if (p == results || p == release) return true;
        if (fs::is_regular_file(p / "summary.json", ec) || fs::is_regular_file(p / "journal.jsonl", ec)) return true;
        if (p == p.parent_path()) break;
    }
    return false;
}

}  // namespace

Command reproduceCommand() {
    Command c;
    c.name = "reproduce";
    c.summary = "re-run every registered entry on the evidence build and compare every reported value (evidence.py reproduce)";
    c.schema = kSchema;
    c.usage = "--build-dir DIR [--root DIR] [--out DIR] [--track A|B|C [--causes FILE] [--rules-file FILE]] [--python EXE] [--runner FILE]";
    c.valueOptions = {"build-dir", "root", "out", "track", "causes", "rules-file", "python", "runner"};
    c.run = [](const Args& a) {
        if (!a.value("build-dir"))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "the following arguments are required: --build-dir");
        // MG-954 Part 2: --track A|B|C, --causes only with --track (usage, exit 2)
        const std::string track = a.value("track").value_or("");
        if (a.value("track") && track != "A" && track != "B" && track != "C")
            throw EvidenceError(kExitUsage, "evidence.usage.track", "--track takes A, B or C");
        if (a.value("causes") && !a.value("track"))
            throw EvidenceError(kExitUsage, "evidence.usage.causes", "--causes needs --track");
        if (a.value("rules-file") && !a.value("track"))
            throw EvidenceError(kExitUsage, "evidence.usage.rules_file", "--rules-file needs --track");
        const fs::path root = fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal();
        for (const char* opt : {"build-dir", "out", "causes", "rules-file"})  // the root itself holds the fixtures (run-all reads it)
            if (auto v = a.value(opt))
                if (auto r = refusedPath(fs::absolute(pathFromUtf8(*v)).lexically_normal(), root, std::string("--") + opt))
                    throw EvidenceError(kExitRefused, r->code, r->message);
        fs::path out;
        if (auto o = a.value("out")) {
            out = fs::absolute(pathFromUtf8(*o)).lexically_normal();
        } else {
            // MG-769 amendment 001: HEAD read only from the root's own repository ("nogit" otherwise)
            const ProcResult h = notOwnGitTree(root) ? ProcResult{} : runGit(root, {"rev-parse", "--short=10", "HEAD"});
            std::string head = h.rc == 0 && !h.out.empty() ? h.out : std::string("nogit");
            while (!head.empty() && std::isspace(static_cast<unsigned char>(head.back()))) head.pop_back();
            int n = 1;
            std::error_code ec;
            while (fs::exists(root / pathFromUtf8(kOut) / (head + "-" + std::to_string(n)), ec)) ++n;
            out = root / pathFromUtf8(kOut) / (head + "-" + std::to_string(n));
        }
        if (runOfRecord(root, out))
            throw EvidenceError(kExitUsage, "evidence.usage.run_of_record", "reproduce never writes over a run of record");
        if (!track.empty())  // MG-1115: the pinned rules, checked before the entries run
            checkReproductionRules(root, a.value("rules-file") ? fs::absolute(pathFromUtf8(*a.value("rules-file"))).lexically_normal()
                                                               : fs::path());
        // --python and --runner go to the run-all child as they are (evidence.py's child used its own interpreter and
        // the run_experiment.py beside it)
        std::vector<std::string> passThrough;
        for (const char* opt : {"python", "runner"})
            if (auto v = a.value(opt)) passThrough.insert(passThrough.end(), {std::string("--") + opt, *v});
        const Json doc = reproduceRun(root, fs::absolute(pathFromUtf8(*a.value("build-dir"))).lexically_normal(), out,
                                      passThrough);
        const std::string text = dumps(doc, Form::Pretty);
        std::error_code ec;
        if (fs::is_directory(out, ec) && !atomicWrite(out / "reproduce-report.json", text))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write reproduce-report.json");
        Json wrapped = Json::object();  // --json: the envelope's result holds `report` and, with --track, `track`
        wrapped["report"] = doc;
        int exit = doc["outcome"].asString() == "reproduced" ? kExitOk : kExitValidation;
        if (!track.empty()) {  // stdout and reproduce-report.json stay the report; the track verdict sets the exit
            const fs::path causes = a.value("causes") ? fs::absolute(pathFromUtf8(*a.value("causes"))).lexically_normal() : fs::path();
            const Json trackDoc = reproduceTrack(root, out, doc, text, track, causes);
            if (fs::is_directory(out, ec) && !atomicWrite(out / "reproduce-track.json", dumps(trackDoc, Form::Pretty)))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write reproduce-track.json");
            wrapped["track"] = trackDoc;
            exit = reproduceTrackPasses(trackDoc) ? kExitOk : kExitValidation;
            if (doc["outcome"].asString() == "nothing_compared") exit = kExitValidation;  // MG-3925: never a pass with 0 compared
        }
        Outcome o = Outcome::ok(wrapped);
        o.text = text;
        o.exit = exit;
        return o;
    };
    return c;
}

}  // namespace mgevidence
