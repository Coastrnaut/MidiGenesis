// `mg_evidence release assemble|check` (MG-955): scripts/experiments/evidence.py captured, studio_program,
// table_list, release_rows, readme_md, release_assemble, release_check and release_main in C++, with the cli-reference
// write step (studio_catalog, render_cli_reference) it calls. Each ported step runs in-process through the mg_evidence
// command table with stdout and stderr captured (evidence.py's `captured`); run-all, the CLI catalog of the studio
// program and the retained citation tool are children with timeouts. Declared differences (equivalence.md): run-all is
// a child `mg_evidence run-all`; `--python` names the interpreter of the citation tool (and with `--runner` is passed to
// run-all and reproduce); citations.py is <root>/scripts/experiments/citations.py; a step that throws an unexpected exception is
// recorded as exit 3 `internal: <what>`; a manifest or README write failure exits 3; `--root` defaults to the current
// folder; the work folder is out/r6-release/<stamp>-<n> when <stamp> is already taken (MAC-TEST-037b: evidence.py reuses
// it, and a second assemble in the same UTC second refused the first one's pipeline folder); the C41 `release pins`
// action stays evidence.py's. The only git use is evidence.py's read-only
// `git rev-parse HEAD` for run.source_commit. Portable standard C++; no Qt, no network.
#include "bundle.h"
#include "canonjson.h"
#include "claims.h"
#include "cli.h"
#include "coverage.h"
#include "experiments.h"
#include "files.h"
#include "release.h"
#include "licences.h"
#include "freeze.h"
#include "frozen_paths.h"
#include "proc.h"
#include "pyfmt.h"
#include "refusals.h"
#include "registry.h"
#include "results.h"
#include "run.h"
#include "tables.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <regex>
#include <set>

namespace mgevidence {

namespace {

using mg::Json;

constexpr const char* kReleaseSchema = "midigenesis.r6.release_manifest.v1";
constexpr const char* kCheckSchema = "midigenesis.r6.release_check.v1";
constexpr const char* kReleaseOut = "out/r6-release";
constexpr const char* kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
constexpr const char* kCliReference = "docs/lab/engineering/rounds/round6/evidence-release/cli.md";
constexpr const char* kLiveCliReference = "tests/resources/generated/reference/cli/cli-reference.md";
constexpr const char* kCliReferenceSchema = "midigenesis.r6.cli_reference.v1";
constexpr const char* kTableListSchema = "midigenesis.r6.table_list.v1";
constexpr const char* kReproduceCommand = "python -I scripts/experiments/evidence.py reproduce --build-dir <evidence build>";
constexpr const char* kUsage = "release needs an action: assemble or check";

fs::path absPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }


fs::path resolved(const fs::path& p) {
    std::error_code ec;
    const fs::path r = fs::weakly_canonical(fs::absolute(p), ec);
    return ec ? fs::absolute(p).lexically_normal() : r;
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool sameComponent(const fs::path& a, const fs::path& b) {
    return mg::platform::kWindows ? lowerAscii(pathToUtf8(a)) == lowerAscii(pathToUtf8(b)) : a == b;
}

bool samePath(const fs::path& a, const fs::path& b) {
    return mg::platform::kWindows ? lowerAscii(pathToUtf8(a.lexically_normal())) == lowerAscii(pathToUtf8(b.lexically_normal()))
                                  : a.lexically_normal() == b.lexically_normal();
}

// true when p lies strictly below folder (Path.parents)
bool below(const fs::path& p, const fs::path& folder) {
    auto it = p.begin();
    for (auto f = folder.begin(); f != folder.end(); ++f, ++it)
        if (it == p.end() || !sameComponent(*f, *it)) return false;
    return it != p.end();
}

// evidence.py rel_to
std::string relTo(const fs::path& root, const fs::path& p) {
    const fs::path full = resolved(p);
    auto it = full.begin();
    for (auto r = root.begin(); r != root.end(); ++r, ++it)
        if (it == full.end() || !sameComponent(*r, *it)) return "<external>/" + pathToUtf8(full.filename());
    std::string rel;
    for (; it != full.end(); ++it) rel += (rel.empty() ? "" : "/") + pathToUtf8(*it);
    return rel.empty() ? "." : rel;
}

const Json& at(const Json& o, const std::string& k) {
    static const Json null;
    return o.isObject() && o.contains(k) ? o[k] : null;
}
Json orEmpty(const Json& v) { return pyTruthy(v) ? v : Json::object(); }
Json readOr(const fs::path& p) {  // read_json(p) or {}
    const auto v = readJson(p);
    return v && pyTruthy(*v) ? *v : Json::object();
}
const Json& listOf(const Json& v) {
    static const Json empty = Json::array();
    return v.isArray() ? v : empty;
}

// json.JSONDecoder().raw_decode(text.lstrip())[0], or nullopt
std::optional<Json> firstJson(const std::string& text) {
    std::size_t i = text.find_first_not_of(" \t\r\n");
    if (i == std::string::npos) return std::nullopt;
    const char open = text[i];
    if (open != '{' && open != '[') {
        const std::size_t nl = text.find('\n', i);
        return parseJson(text.substr(i, nl == std::string::npos ? std::string::npos : nl - i));
    }
    int depth = 0;
    bool str = false, esc = false;
    for (std::size_t j = i; j < text.size(); ++j) {
        const char c = text[j];
        if (str) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') str = false;
        } else if (c == '"') {
            str = true;
        } else if (c == '{' || c == '[') {
            ++depth;
        } else if ((c == '}' || c == ']') && --depth == 0) {
            return parseJson(text.substr(i, j - i + 1));
        }
    }
    return std::nullopt;
}

std::string lastLine(const std::string& s) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= s.size()) {
        std::size_t nl = s.find('\n', start);
        if (nl == std::string::npos) nl = s.size();
        std::string ln = s.substr(start, nl - start);
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        lines.push_back(ln);
        start = nl + 1;
    }
    // str.strip().splitlines()[-1]
    while (!lines.empty()) {
        std::string t = lines.back();
        const auto b = t.find_first_not_of(" \t\r\n\f\v");
        if (b == std::string::npos) {
            lines.pop_back();
            continue;
        }
        return lines.back().substr(0, lines.back().find_last_not_of(" \t\r\n\f\v") + 1);
    }
    return "";
}

struct Captured {
    Json exit;  // an integer, or null (a child that did not finish)
    std::optional<Json> doc;
    std::string error;
};

// evidence.py captured: one ported command in-process
Captured captured(const std::vector<std::string>& argv) {
    Captured r;
    std::string out, err;
    try {
        r.exit = Json(static_cast<std::int64_t>(runCli(argv, out, err)));
    } catch (const std::exception& e) {  // runCli catches its own; anything left is an internal failure
        r.exit = Json(static_cast<std::int64_t>(kExitIo));
        err += std::string("internal: ") + e.what() + "\n";
    }
    if (r.exit.asInt() == kExitInternal) {  // an unexpected exception inside the step (declared): exit 3, internal
        const std::string last = lastLine(err);
        r.exit = Json(static_cast<std::int64_t>(kExitIo));
        err += "internal: " + (last.rfind("error: ", 0) == 0 ? last.substr(7) : last) + "\n";
    }
    r.doc = firstJson(out);
    r.error = lastLine(err);
    return r;
}

std::string pythonProgram(const std::optional<std::string>& opt) {
    if (opt && !opt->empty()) return *opt;
    if (auto env = mg::platform::getEnv("MG_EVIDENCE_PYTHON"); env && !env->empty()) return *env;
    return mg::platform::kWindows ? "python" : "python3";  // PEP 394: POSIX systems name the interpreter python3
}

struct Options {
    fs::path root, registryPath;
    std::optional<std::string> out, binRoot, devBin, run, reproduceBuild, manuscript, studio, release, bundle, python, runner;
};

// evidence.py studio_program
std::optional<fs::path> studioProgram(const Options& a) {
    if (a.studio) return resolved(pathFromUtf8(*a.studio));
    std::vector<std::optional<fs::path>> dirs = {
        a.binRoot ? std::optional<fs::path>(pathFromUtf8(*a.binRoot) / "release") : std::nullopt,
        a.binRoot ? std::optional<fs::path>(pathFromUtf8(*a.binRoot)) : std::nullopt,
        a.devBin ? std::optional<fs::path>(pathFromUtf8(*a.devBin)) : std::nullopt,
        a.reproduceBuild ? std::optional<fs::path>(pathFromUtf8(*a.reproduceBuild) / "release") : std::nullopt};
    std::error_code ec;
    for (const auto& d : dirs)
        if (d && fs::is_regular_file(exePath(resolved(*d), "midigenesis_ws"), ec)) return exePath(resolved(*d), "midigenesis_ws");
    return std::nullopt;
}

// evidence.py studio_catalog (throws the same Fail texts)
Json studioCatalog(const fs::path& program) {
    std::error_code ec;
    if (!fs::is_regular_file(program, ec))
        throw EvidenceError(kExitIo, "evidence.io.studio", "studio program " + pathToUtf8(program.filename()) + " not found");
    const fs::path cwd = fs::temp_directory_path(ec) /
                         ("mg-catalog-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(cwd, ec);
    const TimedResult t = runTimed({pathToUtf8(resolved(program)), "studio", "--help", "--json"}, cwd, 120);
    fs::remove_all(cwd, ec);
    if (!t.started || !t.exit)
        throw EvidenceError(kExitIo, "evidence.io.studio", "cannot run " + pathToUtf8(program.filename()) +
                                                               " studio --help --json: " + (t.started ? "timed out" : t.startError));
    const auto env = parseJson(t.out);
    bool ok = env && env->isObject() && env->contains("result") && (*env)["result"].isObject() && *t.exit == 0 &&
              pyEqual(at((*env)["result"], "schema"), Json("mg.studio.catalog/1")) && at((*env)["result"], "commands").isArray();
    if (!ok)
        throw EvidenceError(kExitValidation, "evidence.validation.studio",
                            "studio --help --json did not answer with a mg.studio.catalog/1 catalog");
    Json cat = (*env)["result"];
    Json fields = Json::array();
    for (const auto& kv : env->asObject()) fields.push(Json(kv.first));  // sorted (std::map order)
    cat["envelope_fields"] = fields;
    return cat;
}

std::string joinTicks(const Json& list) {
    std::string s;
    for (const auto& x : listOf(list).asArray()) s += (s.empty() ? "" : ", ") + ("`" + pyStr(x) + "`");
    return s;
}

// evidence.py render_cli_reference
std::string renderCliReference(const Json& cat) {
    std::vector<std::string> out = {
        "# Studio CLI reference (Paper v2 evidence pack, part d)", "",
        "Generated by `python -I scripts/experiments/evidence.py cli-reference write --program <midigenesis_ws>` from",
        "`" + pyStr(cat["host"]["program"]) + " studio --help --json` (catalog `" + pyStr(cat["schema"]) + "` version " +
            pyStr(cat["version"]["major"]) + "." + pyStr(cat["version"]["minor"]) + ", " +
            std::to_string(cat["commands"].asArray().size()) + " commands). Do not edit by hand.",
        "",
        "How to use the commands: the [studio CLI guide](../../../../../cli/README.md#start-here) and the",
        "[experiment cookbook](../../../../../cli/README.md#reference-studio-cli-experiment-cookbook). Full per-command contracts (parameters,",
        "examples): the [command catalog](../../../../../../tests/resources/generated/reference/cli/command-catalog.md).", "",
        "## Envelope", "",
        "Every command prints one JSON object (schema `mg.studio.cli/1`) when run with `--json`. Its fields: " +
            joinTicks(cat["envelope_fields"]) + "; a failed call adds `error` (`code`, `message`). The",
        "fields listed per command below are those of `result`.", "",
        "## Exit classes", "", "| Code | Key | Meaning |", "|---|---|---|"};
    for (const auto& e : listOf(cat["exit_codes"]).asArray())
        out.push_back("| " + pyStr(e["code"]) + " | " + pyStr(e["key"]) + " | " + pyStr(e["meaning"]) + " |");
    out.insert(out.end(), {"", "## Commands", ""});
    for (const auto& c : cat["commands"].asArray()) {
        const Json needs = c.contains("needs") ? c["needs"] : Json::object();
        std::vector<std::string> need;
        for (const auto& [n, k] : std::vector<std::pair<std::string, std::string>>{
                 {"song folder", "persistent_store"}, {"consent", "consent"}, {"budget", "budget"}})
            if (pyTruthy(at(needs, k))) need.push_back(n);
        need.push_back("base revision " + (needs.isObject() && needs.contains("base_revision") ? pyStr(needs["base_revision"]) : "none"));
        std::string needText;
        for (const auto& n : need) needText += (needText.empty() ? "" : ", ") + n;
        const Json schema = orEmpty(at(c, "output_schema"));
        const Json props = orEmpty(at(schema, "properties"));
        std::string fields;
        if (props.isObject())
            for (const auto& kv : props.asObject()) fields += (fields.empty() ? "" : ", ") + ("`" + kv.first + "`");
        std::string answer = "- Answer fields: ";
        if (!fields.empty()) answer += fields;
        else answer += "any object (" + (schema.isObject() && schema.contains("description") ? pyStr(schema["description"]) : std::string("see the catalog")) + ")";
        std::string exits;
        for (const auto& e : listOf(c["exit_codes"]).asArray()) exits += (exits.empty() ? "" : ", ") + pyStr(e["code"]) + " " + pyStr(e["key"]);
        out.insert(out.end(), {"### studio " + pyStr(c["id"]), "", pyStr(c["summary"]), "",
                               "- Side effect: " + pyStr(c["side_effect"]), "- Needs: " + needText, answer,
                               "- Exit classes: " + exits, ""});
    }
    std::string text;
    for (std::size_t i = 0; i < out.size(); ++i) text += (i ? "\n" : "") + out[i];
    return text;
}

// evidence.py cli_reference_main write, as a captured step. The page goes into the assembly's own folder only: the
// repository's evidence-release/cli.md is research's record and is never rewritten here (research releases and moves it),
// and the current list is tests/resources/generated/reference/cli/cli-reference.md (cmake/regen_generated.cmake). An
// assembly into the repository's evidence-release folder therefore writes no page and says so.
Captured cliReferenceStep(const fs::path& root, const fs::path& out, const std::optional<fs::path>& program) {
    Captured r;
    try {
        std::error_code ec;
        if (!program || !fs::is_regular_file(*program, ec))
            throw EvidenceError(kExitIo, "evidence.io.studio", "write needs the studio program (--program <midigenesis_ws>)");
        const std::string text = renderCliReference(studioCatalog(*program));
        Json doc = Json::object();
        doc["schema"] = Json(kCliReferenceSchema);
        if (samePath(out, root / pathFromUtf8(kRelease))) {
            doc["outcome"] = Json("not_written");
            doc["written"] = Json();
            doc["reason"] = Json(std::string(kCliReference) + " is research's record; the current list is " + kLiveCliReference);
        } else {
            refuseFrozen(root, pathToUtf8(fs::relative(out / "cli.md", root, ec)));
            if (!atomicWrite(out / "cli.md", text))
                throw EvidenceError(kExitIo, "evidence.io.write", "cannot write cli.md");
            doc["outcome"] = Json("complete");
            doc["written"] = Json("cli.md");
        }
        r.exit = Json(static_cast<std::int64_t>(0));
        r.doc = doc;
    } catch (const EvidenceError& e) {
        r.exit = Json(static_cast<std::int64_t>(e.exit));
        r.error = std::string("error: ") + e.what();
    } catch (const std::exception& e) {
        r.exit = Json(static_cast<std::int64_t>(kExitIo));
        r.error = std::string("internal: ") + e.what();
    }
    return r;
}

// evidence.py table_list
Json tableList(const fs::path& root, const fs::path& out, const std::map<std::string, std::string>& entries) {
    const auto specs = tableSpecEntries(root);
    const FreezeLoad load = loadFreezeEntries(root);
    std::vector<std::pair<std::string, std::string>> folder;  // file order
    for (const auto& e : load.entries) folder.emplace_back(e.id, "E-" + e.id.substr(1));
    auto folderOf = [&](const std::string& id) -> std::optional<std::string> {
        for (const auto& [k, v] : folder)
            if (k == id) return v;
        return std::nullopt;
    };
    auto have = [&](const std::string& f) { return entries.count("content/" + f + "/result.json") > 0; };
    Json tables = Json::array();
    for (const auto& [id, ids] : specs) {
        std::vector<std::string> list;
        if (ids.isString() && ids.asString() == "all")
            for (const auto& kv : folder) list.push_back(kv.first);
        else
            for (const auto& x : listOf(ids).asArray()) list.push_back(pyStr(x));
        Json res = Json::array();
        for (const auto& i : list)
            if (auto f = folderOf(i); f && have(*f)) res.push(Json(*f + "/result.json"));
        if (!res.asArray().empty()) {
            Json t = Json::object();
            t["id"] = Json(id);
            t["results"] = res;
            tables.push(t);
        }
    }
    Json numbers = Json::array();
    static const std::regex line(R"(^- (E-[0-9]+)/(\w+): )");
    const std::string text = readTextLf(out / "tables" / "numbers.md").value_or("");
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t nl = text.find('\n', start);
        if (nl == std::string::npos) nl = text.size();
        const std::string ln = text.substr(start, nl - start);
        start = nl + 1;
        std::smatch m;
        if (!std::regex_search(ln, m, line) || !have(m[1].str())) continue;
        const auto top = parseJson(entries.at("content/" + m[1].str() + "/result.json"));
        Json n = Json::object();
        n["id"] = Json(m[1].str() + "/" + m[2].str());
        n["result"] = Json(m[1].str() + "/result.json");
        n["field"] = Json(top && top->isObject() && top->contains(m[2].str()) ? m[2].str() : std::string("primary"));
        numbers.push(n);
    }
    Json doc = Json::object();
    doc["schema"] = Json(kTableListSchema);
    doc["tables"] = tables;
    doc["numbers"] = numbers;
    return doc;
}

// evidence.py release_rows
Json releaseRows(const fs::path& root, const Json& reg, const Json& summary, const Json& ft) {
    const FreezeLoad frozen = loadFreezeEntries(root);
    std::map<std::string, Json> results, status, fam, level;
    const Json registry = resultsBuild(root);  // kept alive: the range below refers into it
    for (const auto& r : listOf(at(registry, "entries")).asArray()) results[pyStr(at(r, "id"))] = r;
    for (const auto& s : listOf(at(summary, "entries")).asArray()) status[pyStr(at(s, "id"))] = s;
    for (const auto& f : listOf(at(ft, "families")).asArray())
        for (const auto& m : listOf(at(f, "members")).asArray()) fam[pyStr(at(m, "id"))] = m;
    for (const auto& m : listOf(at(at(ft, "round_level"), "members")).asArray()) level[pyStr(at(m, "id"))] = m;
    auto get = [](const std::map<std::string, Json>& mp, const std::string& k) {
        const auto it = mp.find(k);
        return it == mp.end() ? Json::object() : it->second;
    };
    const std::set<std::string> skipped = coverage::skippedIds(summary);
    Json rows = Json::array();
    for (const auto& e : listOf(at(reg, "entries")).asArray()) {
        const std::string eid = pyStr(at(e, "id"));
        const FreezeEntry* fe = frozen.find(eid);
        const Json r = get(results, eid), s = get(status, eid);
        const Json st = at(s, "status");
        const std::string result = pyEqual(st, Json("ran")) ? "re-run" : pyEqual(st, Json("reused")) ? "reused" : "not_run";
        Json reason;
        if (result != "not_run") {
            reason = pyTruthy(at(s, "rerun_because")) ? at(s, "rerun_because") : pyTruthy(at(s, "reason")) ? at(s, "reason") : Json("");
        } else if (pyTruthy(at(s, "reason"))) {
            reason = at(s, "reason");
        } else {
            Json alt = st;
            if (pyTruthy(at(s, "blocked_by"))) {
                std::string ids;
                for (const auto& b : listOf(at(s, "blocked_by")).asArray()) ids += (ids.empty() ? "" : ", ") + pyStr(b);
                alt = Json("blocked by " + ids);
            }
            reason = pyTruthy(alt) ? alt : Json("not in the run");
        }
        if (pyEqual(at(r, "outcome"), Json("not_estimable")) && pyTruthy(at(r, "reason"))) reason = at(r, "reason");
        Json row = Json::object();
        row["id"] = Json(eid);
        row["weight"] = fe ? Json(fe->weight) : Json();
        row["family"] = fe && fe->family ? Json(*fe->family) : Json();
        row["p_raw"] = at(r, "p_raw");
        row["adjusted_p"] = at(get(fam, eid), "adjusted_p");
        row["round_adjusted_p"] = at(get(level, eid), "adjusted_p");
        row["outcome"] = result != "not_run" || pyTruthy(at(r, "outcome")) ? at(r, "outcome") : Json();
        if (skipped.count(eid)) {  // MG-3811: an older committed result is not this run's
            for (const char* k : {"p_raw", "adjusted_p", "round_adjusted_p", "outcome"}) row[k] = Json();
            reason = Json(coverage::reasonOf(summary, eid));
        }
        row["result"] = Json(result);
        row["reason"] = reason;
        rows.push(row);
    }
    return rows;
}

// evidence.py readme_md
std::string readmeMd(const Json& m) {
    const Json& ev = m["evidence"];
    const bool ofRecord = pyTruthy(m["of_record"]);
    std::vector<std::string> lines = {
        "# Round 6 evidence release (Paper v2 evidence pack)", "",
        "Written by `python -I scripts/experiments/evidence.py release assemble`. Do not edit; verify with "
        "`python -I scripts/experiments/evidence.py release check`.",
        "",
        std::string("- Of record: ") + (ofRecord ? "yes" : "no (development assembly, not evidence)"),
        "- Evidence source commit: `" + pyStr(at(ev, "source_commit")) + "`, preset `" + pyStr(at(ev, "preset")) +
            "`, compiler `" + pyStr(at(ev, "compiler")) + "`",
        "- Bundle content root: `" + pyStr(at(m["bundle"], "content_root")) + "`", "",
        "## Contents", "",
        "- [Claim table (before and after)](claim-table.md), from [family-table.json](family-table.json)",
        "- [Results v2 tables](tables/) and [inline numbers](tables/numbers.md), with [lineage](lineage/)",
        "- [Studio CLI reference](cli.md)",
        std::string("- Reproduce every number: `") + kReproduceCommand + "` (MG-823)",
        "- [Release manifest](release-manifest.json): every registered entry with weight, family, raw and "
        "Holm-adjusted p, outcome or not_run reason, and whether it was reused or re-run",
        "",
        "## Findings for the research lead", "",
        "- Round level: " + pyStr(at(m["holm"]["round_level"], "count")) + " reasons newly backed (threshold " +
            pyStr(at(m["holm"]["round_level"], "threshold")) + ")",
        "- Drift: " + pyStr(at(m["drift"], "outcome")) + "; citations: " + pyStr(at(m["citations"], "outcome")) +
            "; reproduce: " + pyStr(at(m["reproduce"], "outcome")) + "; E26: " + pyStr(at(m["e26"], "outcome")),
        "- Self-check: " + pyStr(at(m["selfcheck"], "outcome")), ""};
    if (coverage::has(m["run"])) {  // MG-3811: a partial set says so and promises no more than it holds
        for (auto& l : lines) {
            if (l.rfind("- Bundle content root: ", 0) == 0) l += "\n- Entries: " + coverage::line(m["run"]["coverage"]);
            if (l.rfind("- Reproduce every number: ", 0) == 0)
                l = std::string("- Reproduce the entries that ran (the skipped ones are not reproduced): `") +
                    kReproduceCommand + "` (MG-823)";
        }
        if (coverage::has(m["reproduce"]))
            lines.insert(lines.end() - 1, "- Reproduction covered: " + coverage::line(m["reproduce"]["coverage"]));
    }
    // MG-1247 (declared C++-only difference): the licence classes section after "## Contents".
    const auto at2 = std::find(lines.begin(), lines.end(), std::string("## Findings for the research lead"));
    std::vector<std::string> lic = licenceReadmeLines();
    lic.push_back("");
    lines.insert(at2, lic.begin(), lic.end());
    std::string text;
    for (std::size_t i = 0; i < lines.size(); ++i) text += (i ? "\n" : "") + lines[i];
    return text;
}

std::string utcStamp() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%dT%H%M%SZ", &tm);
    return buf;
}

// MAC-TEST-037b: the work folder <stamp> under out/r6-release, or <stamp>-2, -3, ... when an earlier assemble of the
// same UTC second (another tool or process) already has it; reserved by creating it, so two runs never share one.
fs::path reserveWork(const fs::path& base, const std::string& stamp) {
    std::error_code ec;
    fs::create_directories(base, ec);
    fs::path w = base / stamp;
    for (int n = 2; !fs::create_directory(w, ec) && n < 10000; ++n) w = base / (stamp + "-" + std::to_string(n));
    return w;
}

void writeOrFail(const fs::path& p, const std::string& text) {
    if (!atomicWrite(p, text))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p.filename()));
}

// evidence.py release_assemble
Json releaseAssemble(const Options& a) {
    const fs::path& root = a.root;
    const fs::path out = a.out ? resolved(pathFromUtf8(*a.out)) : root / pathFromUtf8(kRelease);
    const fs::path paper = root / "docs" / "lab" / "paper";
    if (samePath(out, paper) || below(out, paper))
        throw EvidenceError(kExitUsage, "evidence.usage.release", "release never writes under docs/lab/paper/");
    const Json reg = loadRegistry(a.registryPath);
    const fs::path work = reserveWork(root / pathFromUtf8(kReleaseOut), utcStamp());
    Json steps = Json::array();
    const std::string rootNative = pathToUtf8(root), rootPosix = pathToUtf8(fs::path(root.generic_string()));
    auto scrub = [&](std::string text) {
        for (const std::string& form : {rootNative, rootPosix}) {
            if (form.empty()) continue;
            for (std::size_t p = text.find(form); p != std::string::npos; p = text.find(form, p + 6)) text.replace(p, form.size(), "<root>");
        }
        return text;
    };
    auto record = [&](const std::string& name, const Captured& r) {
        Json s = Json::object();
        s["name"] = Json(name);
        s["exit"] = r.exit;
        s["outcome"] = r.doc && r.doc->isObject() ? at(*r.doc, "outcome") : Json();
        s["error"] = Json(scrub(r.error));
        steps.push(s);
    };
    auto step = [&](const std::string& name, const std::vector<std::string>& argv) {
        Captured r = captured(argv);
        record(name, r);
        return r;
    };
    fs::path run;
    std::string mode;
    std::error_code ec;
    if (a.run) {
        run = resolved(pathFromUtf8(*a.run));
        mode = "run";
        if (!fs::is_directory(run, ec))
            throw EvidenceError(kExitIo, "evidence.io.run", "run folder " + pathToUtf8(run.filename()) + " missing");
    } else {
        run = work / "pipeline";
        mode = a.binRoot ? "bin_root" : "dev_bin";
        std::vector<std::string> argv = {pathToUtf8(exePath(programDir(), "mg_evidence")), "run-all", "--out", pathToUtf8(run)};
        if (a.binRoot) argv.insert(argv.end(), {"--bin-root", *a.binRoot});
        else argv.insert(argv.end(), {"--dev-bin", *a.devBin});
        argv.insert(argv.end(), {"--root", pathToUtf8(root), "--registry", pathToUtf8(a.registryPath)});
        if (a.python) argv.insert(argv.end(), {"--python", *a.python});
        if (a.runner) argv.insert(argv.end(), {"--runner", *a.runner});
        fs::create_directories(work, ec);
        const TimedResult t = runTimed(argv, root, 7200);
        Captured r;
        if (t.exit) {
            r.exit = Json(static_cast<std::int64_t>(*t.exit));
            r.doc = firstJson(t.out);
            r.error = lastLine(t.err);
        } else {
            r.exit = Json(static_cast<std::int64_t>(kExitIo));
            r.error = t.started ? "internal: run-all did not finish within 7200 s" : "internal: " + t.startError;
        }
        record("run-all", r);
    }
    const auto summaryOpt = readJson(run / "summary.json");
    const fs::path zip = run / "bundle.zip";
    if (!summaryOpt || !summaryOpt->isObject() || !fs::is_regular_file(zip, ec)) {
        Json d = Json::object();
        d["schema"] = Json(kReleaseSchema);
        d["outcome"] = Json("run_failed");
        d["run"] = Json(relTo(root, run));
        d["steps"] = steps;
        d["reason"] = Json(!summaryOpt || !summaryOpt->isObject() ? std::string("the pipeline run left no summary.json")
                                                                   : "no bundle (run outcome " + pyStr(at(*summaryOpt, "outcome")) + ")");
        return d;
    }
    const Json& summary = *summaryOpt;
    // condition 10: required summary keys (declared: evidence.py read None)
    for (const char* k : {"outcome", "mode"})
        if (!summary.contains(k))
            throw EvidenceError(kExitValidation, "evidence.validation.missing_key", std::string("missing_key: ") + k + " in summary.json");
    for (const auto& s : listOf(summary["entries"]).asArray())
        for (const char* k : {"id", "status"})
            if (!s.isObject() || !s.contains(k))
                throw EvidenceError(kExitValidation, "evidence.validation.missing_key",
                                    std::string("missing_key: entries[].") + k + " in summary.json");
    const bool ofRecord = mode == "bin_root" && pyEqual(summary["mode"], Json("registered")) && currentKey(root, "").first.has_value();
    if (ofRecord)
        for (const auto& s : listOf(summary["entries"]).asArray()) {
            if (!pyEqual(at(s, "status"), Json("ran"))) continue;
            std::string num = pyStr(s["id"]).substr(1);
            while (num.size() < 2) num = "0" + num;
            const std::string d = "E-" + num;
            for (const char* name : run::kRunFiles)
                if (fs::is_regular_file(run / d / name, ec)) {
                    refuseFrozen(root, std::string(kResultsDir) + "/" + d + "/" + name);
                    fs::create_directories(root / pathFromUtf8(kResultsDir) / d, ec);
                    fs::copy_file(run / d / name, root / pathFromUtf8(kResultsDir) / d / name, fs::copy_options::overwrite_existing, ec);
                }
        }
    fs::create_directories(out, ec);
    const std::string R = pathToUtf8(root), O = pathToUtf8(out), Z = pathToUtf8(zip);
    const Captured ver = step("verify", {"bundle", "verify", Z});
    step("claims holm", {"claims", "holm", "--root", R, "--out", O});
    step("claims table", {"claims", "table", "--root", R, "--out", O});
    step("tables", {"tables", "render", "--root", R, "--out", pathToUtf8(out / "tables"), "--family-table",
                    pathToUtf8(out / "family-table.json")});
    if (fs::is_regular_file(out / "tables" / "numbers.md", ec)) {
        const fs::path lst = run / "release-table-list.json";
        writeOrFail(lst, dumps(tableList(root, out, openBundle(zip)), Form::Pretty));
        step("lineage", {"lineage", "write", Z, "--tables", pathToUtf8(lst), "--out", pathToUtf8(out / "lineage")});
    }
    Json reproduce = Json::object();
    const std::optional<std::string> build = a.reproduceBuild ? a.reproduceBuild : a.binRoot;
    if (build) {
        std::vector<std::string> argv = {"reproduce", "--build-dir", *build, "--root", R, "--out", pathToUtf8(work / "reproduce")};
        if (a.python) argv.insert(argv.end(), {"--python", *a.python});
        if (a.runner) argv.insert(argv.end(), {"--runner", *a.runner});
        const Captured rp = step("reproduce", argv);
        const Json rep = rp.doc && pyTruthy(*rp.doc) ? *rp.doc : Json::object();
        reproduce["outcome"] = pyTruthy(at(rep, "outcome")) ? at(rep, "outcome") : Json("not_run");
        const Json fd = at(rep, "first_difference");
        const std::string lastErr = steps.asArray().back()["error"].asString();
        const Json& why = at(rep, "outcome_reason");  // MG-3925: nothing_compared has no first difference, it says why here
        reproduce["reason"] = pyTruthy(fd) ? fd : pyTruthy(why) ? why : !lastErr.empty() ? Json(lastErr) : Json();
        if (coverage::has(rep)) reproduce["coverage"] = rep["coverage"];  // MG-3811
    } else {
        reproduce["outcome"] = Json("not_run");
        reproduce["reason"] = Json("no build given (--reproduce-build or --bin-root)");
    }
    record("cli-reference", cliReferenceStep(root, out, studioProgram(a)));
    const fs::path ms = a.manuscript ? resolved(pathFromUtf8(*a.manuscript)) : root / pathFromUtf8(kManuscriptFile);
    const Captured dr = step("drift-check", {"tables", "drift", "--manuscript", pathToUtf8(ms), "--tables", pathToUtf8(out / "tables")});
    Json drift = Json::object();
    if (dr.doc && dr.doc->isObject()) {
        drift["outcome"] = at(*dr.doc, "outcome");
        for (const auto& [k, v] : dr.doc->asObject())
            if (v.isInt() || v.isBool()) drift[k] = v;  // isinstance(v, int): bools too
        writeOrFail(out / "drift.json", dumps(*dr.doc, Form::Pretty));
    } else {
        drift["outcome"] = Json("not_run");
        drift["reason"] = Json(dr.error);
        drift["exit"] = dr.exit;
    }
    // the retained citation tool (FR-003): <python> -I <root>/scripts/experiments/citations.py
    std::string py = pythonProgram(a.python);
    if (!pathFromUtf8(py).has_parent_path()) py = onPath(py);
    const TimedResult c = runTimed({py, "-I", pathToUtf8(root / "scripts" / "experiments" / "citations.py"), "--paper-dir",
                                    pathToUtf8(paper), "--out-dir", pathToUtf8(work / "citations"), "--json"},
                                   fs::current_path(ec), 900);
    std::optional<Json> cdoc;
    Json code;
    std::string err;
    if (!c.started) {
        err = c.startError;
    } else if (!c.exit) {
        err = "citations.py did not finish within 900 s";
    } else {
        const bool any = c.out.find_first_not_of(" \t\r\n") != std::string::npos;
        cdoc = any ? firstJson(c.out) : std::nullopt;
        if (any && !cdoc) {
            err = "citations.py printed no JSON document";
        } else {
            code = Json(static_cast<std::int64_t>(*c.exit));
            err = scrub(lastLine(c.err));
        }
    }
    Json cs = Json::object();
    cs["name"] = Json("citations");
    cs["exit"] = code;
    cs["outcome"] = cdoc ? at(orEmpty(at(*cdoc, "result")), "outcome") : Json();
    cs["error"] = Json(err);
    steps.push(cs);
    Json citations = Json::object();
    if (cdoc && pyTruthy(*cdoc)) {
        citations["outcome"] = cs["outcome"];
        citations["ok"] = at(*cdoc, "ok");
        writeOrFail(out / "citations.json", dumps(*cdoc, Form::Pretty));
    } else {
        citations["outcome"] = Json("not_run");
        citations["reason"] = Json(err);
        citations["exit"] = code;
    }
    const Json ft = readOr(out / "family-table.json"), ct = readOr(out / "claim-table.json"), sc = readOr(run / "selfcheck.json");
    // condition 10 (plan census): required keys of the family and claim tables when the files exist
    auto require = [](bool ok, const std::string& key, const char* file) {
        if (!ok)
            throw EvidenceError(kExitValidation, "evidence.validation.missing_key",
                                "missing_key: " + key + " in " + file);
    };
    for (const auto& f : listOf(at(ft, "families")).asArray())
        for (const auto& mbr : listOf(at(f, "members")).asArray())
            require(mbr.isObject() && mbr.contains("id"), "families[].members[].id", "family-table.json");
    for (const auto& r : listOf(at(ct, "reasons")).asArray())
        for (const char* k : {"id", "after"})
            require(r.isObject() && r.contains(k), std::string("reasons[].") + k, "claim-table.json");
    const Json e26 = readOr(root / pathFromUtf8(kResultsDir) / "E-26" / "result.json");
    const Json rec = readOr(root / pathFromUtf8(kEvidenceBuildFile));
    const Json cfg = orEmpty(at(orEmpty(at(rec, "configurations")), "release"));
    const Json bm = readOr(run / "bundle-manifest.json");
    Json m = Json::object();
    m["schema"] = Json(kReleaseSchema);
    m["of_record"] = Json(ofRecord);
    Json ev = Json::object();
    ev["source_commit"] = at(rec, "source_commit");
    ev["preset"] = at(cfg, "preset");
    ev["compiler"] = at(cfg, "compiler");
    m["evidence"] = ev;
    Json rn = Json::object();
    rn["folder"] = Json(relTo(root, run));
    rn["mode"] = Json(mode);
    rn["outcome"] = at(summary, "outcome");
    const ProcResult head = runGit(root, {"rev-parse", "HEAD"});  // read-only, as evidence.py
    std::string sha = head.rc == 0 ? head.out : "";
    sha.erase(0, std::min(sha.find_first_not_of(" \t\r\n"), sha.size()));
    while (!sha.empty() && std::isspace(static_cast<unsigned char>(sha.back()))) sha.pop_back();
    rn["source_commit"] = sha.empty() ? Json() : Json(sha);
    rn["counts"] = at(summary, "counts");
    if (coverage::has(summary)) rn["coverage"] = summary["coverage"];  // MG-3811
    m["run"] = rn;
    Json bundle = Json::object();
    bundle["path"] = Json(relTo(root, zip));
    bundle["sha256"] = Json(sha256(readBytes(zip).value_or("")));
    bundle["content_root"] = at(bm, "content_root");
    bundle["environment_root"] = at(bm, "environment_root");
    bundle["verify"] = ver.doc ? at(orEmpty(*ver.doc), "outcome") : Json();
    m["bundle"] = bundle;
    Json self = Json::object();
    self["outcome"] = pyTruthy(at(sc, "outcome")) ? at(sc, "outcome") : Json("missing");
    Json failed = Json::array();
    for (const auto& ch : listOf(at(sc, "checks")).asArray())
        if (pyEqual(at(ch, "status"), Json("fail"))) failed.push(at(ch, "check"));
    self["failed"] = failed;
    m["selfcheck"] = self;
    m["entries"] = releaseRows(root, reg, summary, ft);
    Json holm = Json::object();
    Json fams = Json::array();
    for (const auto& f : listOf(at(ft, "families")).asArray()) {
        Json x = Json::object();
        x["family"] = at(f, "family");
        x["m"] = at(f, "m");
        Json named = Json::array();
        for (const auto& p : listOf(at(f, "p1_named")).asArray()) named.push(at(p, "id"));
        x["p1_named"] = named;
        fams.push(x);
    }
    holm["families"] = fams;
    Json rl = Json::object();
    rl["m"] = at(at(ft, "round_level"), "m");
    for (const char* k : {"count", "threshold", "met"}) rl[k] = at(orEmpty(at(ct, "round_level")), k);
    holm["round_level"] = rl;
    m["holm"] = holm;
    m["steps"] = steps;
    m["reproduce"] = reproduce;
    Json e = Json::object();
    e["outcome"] = pyTruthy(at(e26, "outcome")) ? at(e26, "outcome") : Json("not_run");
    e["reason"] = at(e26, "reason");
    if (coverage::skippedIds(summary).count("E26")) {  // MG-3811: the committed E26 is not this run's
        e["outcome"] = Json("not_run");
        e["reason"] = Json(coverage::reasonOf(summary, "E26"));
    }
    m["e26"] = e;
    m["drift"] = drift;
    m["citations"] = citations;
    Json statuses = Json::object();
    for (const auto& r : listOf(at(ct, "reasons")).asArray()) statuses[pyStr(at(r, "id"))] = at(r, "after");
    m["claim_statuses"] = statuses;
    const Json outputs = releaseOutputs(out);
    m["outputs"] = outputs;
    m["licences"] = licenceMap(outputs);  // MG-1247
    bool findings = !pyEqual(drift["outcome"], Json("clean")) ||
                    !(pyEqual(citations["outcome"], Json("pass")) || pyEqual(citations["outcome"], Json("ok"))) ||
                    !pyEqual(reproduce["outcome"], Json("reproduced")) || !pyEqual(self["outcome"], Json("pass"));
    for (const auto& s : steps.asArray())
        if (!pyEqual(s["exit"], Json(static_cast<std::int64_t>(0)))) findings = true;
    m["outcome"] = Json(findings ? "assembled_with_findings" : "assembled");
    writeOrFail(out / "release-manifest.json", dumps(m, Form::Pretty));
    writeOrFail(out / "README.md", readmeMd(m));
    Json d = Json::object();
    d["schema"] = Json(kReleaseSchema);
    d["outcome"] = m["outcome"];
    d["of_record"] = Json(ofRecord);
    d["out"] = Json(relTo(root, out));
    d["entries"] = Json(static_cast<std::int64_t>(m["entries"].asArray().size()));
    Json brief = Json::array();
    for (const auto& s : steps.asArray()) {
        Json x = Json::object();
        for (const char* k : {"name", "exit", "outcome"}) x[k] = s[k];
        brief.push(x);
    }
    d["steps"] = brief;
    if (coverage::has(m["run"])) d["coverage"] = m["run"]["coverage"];
    return d;
}

// evidence.py pinned_records + pin_defects over the working tree (C41; release check needs no commit)
std::vector<Json> pinDefects(const fs::path& root, const fs::path& folder) {
    std::vector<Json> defects;
    std::vector<std::pair<std::string, fs::path>> files;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (name.size() > 5 && name.compare(name.size() - 5, 5, ".json") == 0)
            files.emplace_back(mg::platform::kWindows ? lowerAscii(name) : name, it->path());
    }
    std::sort(files.begin(), files.end());
    auto defect = [&](const std::string& code, const std::string& detail) {
        Json d = Json::object();
        d["code"] = Json(code);
        d["detail"] = Json(detail);
        defects.push_back(d);
    };
    for (const auto& [key, p] : files) {
        std::error_code e2;
        if (!fs::is_regular_file(p, e2)) continue;
        const auto doc = readJson(p);
        if (!doc || !doc->isObject()) continue;
        const Json& ins = at(*doc, "inputs");
        if (!ins.isArray() || ins.asArray().empty() || !at(*doc, "run").isObject()) continue;
        bool all = true;
        for (const auto& i : ins.asArray())
            if (!i.isObject() || !i.contains("path") || !i.contains("sha256")) all = false;
        if (!all) continue;
        const std::string name = pathToUtf8(p.filename());
        const Json& run = (*doc)["run"];
        if (!pyTruthy(at(run, "source_commit")))
            defect("no_source_commit", name + " pins input sha256 values but names no source_commit");
        fs::path base = pathFromUtf8(pyTruthy(at(run, "paper_dir")) ? pyStr(run["paper_dir"]) : std::string("."));
        if (base.is_absolute() && below(resolved(base), root)) base = resolved(base).lexically_relative(root);
        for (const auto& i : ins.asArray()) {
            const fs::path relPath = (base / pathFromUtf8(pyStr(i["path"]))).lexically_normal();
            const std::string rel = pathToUtf8(fs::path(relPath.generic_string()));
            const fs::path full = relPath.is_absolute() ? relPath : root / relPath;
            const auto data = fs::is_regular_file(full, e2) ? readBytes(full) : std::nullopt;
            if (!data || !pyEqual(Json(sha256(*data)), i["sha256"]))
                defect("stale_input", name + ": " + rel + " " + (data ? "differs from the pinned sha256" : "missing") +
                                          " at the working tree; regenerate the record at the candidate commit");
        }
    }
    return defects;
}

// evidence.py release_check
Json releaseCheck(const Options& a) {
    const fs::path& root = a.root;
    const fs::path rel = a.release ? resolved(pathFromUtf8(*a.release)) : root / pathFromUtf8(kRelease);
    const auto mOpt = readJson(rel / "release-manifest.json");
    if (!mOpt || !mOpt->isObject())
        throw EvidenceError(kExitIo, "evidence.io.manifest", pathToUtf8(rel.filename()) + "/release-manifest.json missing or unreadable");
    const Json& m = *mOpt;
    Json defects = Json::array();
    auto bad = [&](const std::string& code, const std::string& detail) {
        Json d = Json::object();
        d["code"] = Json(code);
        d["detail"] = Json(detail);
        defects.push(d);
    };
    std::vector<Json> ids;
    for (const auto& r : listOf(at(m, "entries")).asArray()) ids.push_back(at(r, "id"));
    const Json reg = loadRegistry(a.registryPath);
    std::set<std::string> registered;
    for (const auto& e : listOf(at(reg, "entries")).asArray()) {
        const Json& id = at(e, "id");
        registered.insert(pyStr(id));
        const auto n = std::count_if(ids.begin(), ids.end(), [&](const Json& x) { return pyEqual(x, id) && pyTypeName(x) == pyTypeName(id); });
        if (n != 1) bad("incomplete", pyStr(id) + " listed " + std::to_string(n) + " times");
    }
    std::set<std::string> extra;
    for (const auto& i : ids)
        if (!registered.count(pyStr(i))) extra.insert(pyStr(i));
    for (const auto& i : extra) bad("incomplete", i + " is not a registered entry");
    const Json b = orEmpty(at(m, "bundle"));
    const fs::path z = a.bundle ? resolved(pathFromUtf8(*a.bundle))
                                : (at(b, "path").isString() ? root / pathFromUtf8(b["path"].asString()) : root);
    std::error_code ec;
    if (!fs::is_regular_file(z, ec))
        throw EvidenceError(kExitIo, "evidence.io.bundle", "bundle " + pathToUtf8((z == root ? root : z).filename()) + " missing");
    if (!pyEqual(Json(sha256(readBytes(z).value_or(""))), at(b, "sha256"))) bad("hash_mismatch", "bundle sha256 differs from the manifest");
    Json v, zm = Json::object();
    try {
        v = bundleVerify(z);
        const auto entries = openBundle(z);
        if (entries.count("bundle-manifest.json")) {
            const auto doc = parseJson(entries.at("bundle-manifest.json"));
            if (!doc) throw EvidenceError(kExitValidation, "evidence.validation.bundle", "bundle-manifest.json is not JSON");
            zm = *doc;
        } else {
            zm["content_root"] = at(v, "content_root");
        }
    } catch (const EvidenceError& e) {
        v = Json::object();
        v["outcome"] = Json("unreadable");
        v["mismatches"] = Json(std::string(e.what()));
        zm = Json::object();
    }
    if (!pyEqual(at(v, "outcome"), Json("verified"))) bad("hash_mismatch", "bundle does not verify: " + pyStr(at(v, "mismatches")));
    for (const char* k : {"content_root", "environment_root"})
        if (zm.isObject() && zm.contains(k) && !pyEqual(zm[k], at(b, k)))
            bad("hash_mismatch", std::string("manifest ") + k + " " + pyStr(at(b, k)) + " differs from the bundle's " + pyStr(zm[k]));
    const Json outputs = orEmpty(at(m, "outputs"));
    if (outputs.isObject())
        for (const auto& [name, h] : outputs.asObject()) {
            const fs::path p = rel / pathFromUtf8(name);
            if (!fs::is_regular_file(p, ec) || !pyEqual(Json(sha256(readBytes(p).value_or(""))), h))
                bad("hash_mismatch", name + " changed or missing since assembly");
        }
    const Json sc = orEmpty(at(m, "selfcheck"));
    if (!pyEqual(at(sc, "outcome"), Json("pass"))) bad("selfcheck_failed", "failed checks: " + pyStr(at(sc, "failed")));
    const auto ft = readJson(rel / "family-table.json"), ct = readJson(rel / "claim-table.json");
    if (ft && ft->isObject() && ct && ct->isObject()) {
        const Json want = claimTable(root, *ft);
        std::map<std::string, Json> got;
        for (const auto& r : listOf(at(*ct, "reasons")).asArray()) got[pyStr(at(r, "id"))] = at(r, "after");
        for (const auto& r : listOf(at(want, "reasons")).asArray()) {
            const std::string id = pyStr(at(r, "id"));
            const Json g = got.count(id) ? got[id] : Json();
            if (!pyEqual(g, at(r, "after")))
                bad("claim_status_mismatch", id + ": " + pyStr(g) + " where the frozen rules give " + pyStr(at(r, "after")));
        }
        for (const char* k : {"count", "met"}) {
            const Json have = at(orEmpty(at(*ct, "round_level")), k), w = at(at(want, "round_level"), k);
            if (!pyEqual(have, w))
                bad("claim_status_mismatch", std::string("round level ") + k + " " + pyStr(have) + " where the frozen rules give " + pyStr(w));
        }
        const Json fresh = familyTable(root);
        auto adj = [](const Json& t) {
            std::map<std::pair<std::string, std::string>, Json> o;
            for (const auto& f : listOf(at(t, "families")).asArray())
                for (const auto& x : listOf(at(f, "members")).asArray()) o[{pyStr(at(f, "family")), pyStr(at(x, "id"))}] = at(x, "adjusted_p");
            for (const auto& x : listOf(at(at(t, "round_level"), "members")).asArray()) o[{"round", pyStr(at(x, "id"))}] = at(x, "adjusted_p");
            return o;
        };
        const auto oldA = adj(*ft), newA = adj(fresh);
        std::set<std::pair<std::string, std::string>> keys;
        for (const auto& kv : oldA) keys.insert(kv.first);
        for (const auto& kv : newA) keys.insert(kv.first);
        for (const auto& k : keys) {
            const Json o = oldA.count(k) ? oldA.at(k) : Json(), n = newA.count(k) ? newA.at(k) : Json();
            if (!pyEqual(o, n)) bad("holm_mismatch", k.first + " " + k.second + ": adjusted p " + pyStr(o) + ", recomputed " + pyStr(n));
        }
    } else {
        bad("claim_status_mismatch", "family-table.json or claim-table.json missing");
    }
    for (const auto& d : pinDefects(root, rel)) defects.push(d);
    {  // MG-1247: every released file needs a known licence class; README lists every class
        const auto readme = fs::is_regular_file(rel / "README.md", ec) ? readBytes(rel / "README.md") : std::nullopt;
        for (const auto& [code, detail] : licenceDefects(m, readme.value_or(""), readme.has_value())) bad(code, detail);
    }
    const Json rp = at(orEmpty(at(m, "reproduce")), "outcome");
    // MG-3925: a reproduction that ran and compared nothing is a defect of every release, of record or not
    if (pyEqual(rp, Json("differs")) || pyEqual(rp, Json("wrong_build")) || pyEqual(rp, Json("nothing_compared")) ||
        (!pyEqual(rp, Json("reproduced")) && pyTruthy(at(m, "of_record"))))
        bad("reproduce_differs", "reproduce " + pyStr(rp) + ": " + pyStr(at(orEmpty(at(m, "reproduce")), "reason")));
    Json doc = Json::object();
    doc["schema"] = Json(kCheckSchema);
    doc["outcome"] = Json(defects.asArray().empty() ? "verified" : "defects");
    doc["defects"] = defects;
    doc["of_record"] = at(m, "of_record");
    doc["licences"] = orEmpty(at(m, "licences"));  // MG-1247
    Json findings = Json::object();
    for (const char* k : {"drift", "citations", "e26", "claim_statuses"}) findings[k] = at(m, k);
    if (coverage::has(orEmpty(at(m, "run")))) findings["coverage"] = m["run"]["coverage"];  // MG-3811
    doc["findings"] = findings;
    return doc;
}

}  // namespace

Json releaseOutputs(const fs::path& out) {
    Json outputs = Json::object();
    for (const auto& f : listAll(out)) {
        if (!f.regular) continue;
        const std::string name = pathToUtf8(f.path.filename());
        if (name == "README.md" || name == "release-manifest.json") continue;
        const std::string rel = pathToUtf8(f.path.lexically_relative(out));
        outputs[rel] = Json(sha256OrRefuse(f.path, rel));
    }
    return outputs;
}

Command releaseCommand() {
    Command c;
    c.name = "release";
    c.summary = "assemble the Paper v2 evidence release (manifest, README, every step) or check an assembled one "
                "(evidence.py release)";
    c.schema = kReleaseSchema;
    c.usage = "assemble|check [--root DIR] [--out DIR] [--registry FILE] [--bin-root DIR | --dev-bin DIR | --run DIR] "
              "[--reproduce-build DIR] [--manuscript FILE] [--studio EXE] [--python EXE] [--runner FILE] [--release DIR] [--bundle FILE]";
    c.valueOptions = {"root", "out", "registry", "bin-root", "dev-bin", "run", "reproduce-build", "manuscript", "studio",
                      "release", "bundle", "commit", "python", "runner"};
    c.minPositional = 0;
    c.maxPositional = 1;
    c.run = [](const Args& args) {
        const std::string action = args.positional.empty() ? "" : args.positional.front();
        if (action != "assemble" && action != "check") throw EvidenceError(kExitUsage, "evidence.usage.release", kUsage);
        Options a;
        a.root = resolved(absPath(args.value("root").value_or(".")));
        a.registryPath = args.value("registry") ? resolved(pathFromUtf8(*args.value("registry"))) : a.root / pathFromUtf8(kRegistryFile);
        a.out = args.value("out");
        a.binRoot = args.value("bin-root");
        a.devBin = args.value("dev-bin");
        a.run = args.value("run");
        a.reproduceBuild = args.value("reproduce-build");
        a.manuscript = args.value("manuscript");
        a.studio = args.value("studio");
        a.release = args.value("release");
        a.bundle = args.value("bundle");
        a.python = args.value("python");
        a.runner = args.value("runner");
        // usage before refusals, as evidence.py (argument checks precede any path check)
        if (action == "assemble" && (a.binRoot ? 1 : 0) + (a.devBin ? 1 : 0) + (a.run ? 1 : 0) != 1)
            throw EvidenceError(kExitUsage, "evidence.usage.release", "assemble needs exactly one of --bin-root, --dev-bin, --run");
        // not --root: the repository itself holds the fixture sets
        for (const char* opt : {"out", "registry", "bin-root", "dev-bin", "run", "reproduce-build", "manuscript", "studio",
                                "release", "bundle", "runner"})
            if (auto v = args.value(opt))
                if (auto r = refusedPath(absPath(*v), a.root, std::string("--") + opt))
                    throw EvidenceError(kExitRefused, r->code, r->message);
        Json doc;
        if (action == "assemble") {
            doc = releaseAssemble(a);
        } else {
            doc = releaseCheck(a);
        }
        Outcome o = Outcome::ok(doc);
        o.text = dumps(doc, Form::Pretty);
        if (action == "check" && doc["outcome"].asString() != "verified") o.exit = kExitValidation;  // MG-5170: defects never end with 0
        return o;
    };
    return c;
}

}  // namespace mgevidence
