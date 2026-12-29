// Round 7 group G5b "Validity sets": the validity fixtures the experiment scripts built in Python, now behind studio
// commands of the one command table (both hosts).
//  - validity critique-set write|check (MG-927): the MG-701 critique validation set regenerated from its facts and the
//    frozen template list, byte for byte, and its check (regeneration diff, manifest hashes, construction-label rules).
//    Contract: specs/927-mg-927-studio-validity-critique-set/contracts/critique-set-cli.md.
//  - validity paraphrase-audit and validity plan-fields (MG-928): the MG-713 audit of the frozen brief paraphrase set
//    and the MG-716 plan fields and pair comparison E42 uses.
//    Contract: specs/928-mg-928-studio-validity-paraphrase-audit/contracts/validity-commands-cli.md.
//  - lab check-set and validity levels --summary rho (MG-929): the E43 level-set freeze check, the E06/E60 case-set
//    checks and the E43 per-song / per-metric summaries. Contract: specs/929-mg-929-studio-lab-check-set/contracts/check-set-cli.md.
// Verdicts of a check that ran are result.outcome with exit 0; usage 2, input 3, parse 4, impossible regeneration 5,
// refused output 7. No clock, host or path in any result. Qt-free, offline: no provider, network or process launch.
#include <algorithm>
#include <filesystem>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/case_sets.h"
#include "midigenesis/analysis/critique_set.h"
#include "midigenesis/analysis/level_summary.h"
#include "midigenesis/analysis/paraphrase_audit.h"
#include "midigenesis/analysis/plan_fields.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace mg::studio {

namespace {

namespace cs = analysis::critiqueset;
constexpr const char* kCritiqueSetSchema = "mg.studio.critique_set/1";
constexpr std::size_t kMaxInputBytes = 64u * 1024u * 1024u;

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

bool hasArgs(const Invocation& inv) { return inv.params["args"].isArray() && inv.params["args"].size() > 0; }

// An LF-normalised input file; errors keep `area` in their code (studio.io.<area>).
Result<std::string> readInput(const std::string& path, const std::string& area, const std::string& what) {
    auto t = readText(path, kMaxInputBytes);
    if (!t.ok()) return Result<std::string>::fail("studio.io." + area, "cannot read " + what + ": " + t.error().message);
    return analysis::pyjson::lf(t.value());
}

// A core error of the critique-set module as a studio code.
Error critiqueSetError(const Error& e) {
    if (e.code == "critique_set.parse") return Error{"studio.parse.critique_set", e.message};
    return Error{"studio.validation.critique_set", e.message};
}

std::string joinPath(const std::string& dir, const std::string& name) {
    return (std::filesystem::path(dir) / name).string();
}

// ---------------- validity critique-set write ----------------
Result<Json> cmdCritiqueSetWrite(Invocation& inv) {
    using R = Result<Json>;
    if (hasArgs(inv)) return R::fail("studio.usage.critique_set", "validity critique-set write takes no positional words");
    for (const char* k : {"facts", "templates", "out"})
        if (!inv.params[k].isString()) return R::fail("studio.usage.critique_set", std::string("--") + k + " is required");
    auto facts = readInput(inv.params["facts"].asString(), "critique_set", "the facts file");
    if (!facts.ok()) return R(facts.error());
    auto tpl = readInput(inv.params["templates"].asString(), "critique_set", "the template list");
    if (!tpl.ok()) return R(tpl.error());
    auto out = cs::regenerate(facts.value(), tpl.value());
    if (!out.ok()) return R(critiqueSetError(out.error()));
    const std::string dir = inv.params["out"].asString();
    std::error_code ec;
    if (!std::filesystem::is_directory(std::filesystem::path(dir), ec))
        return R::fail("studio.io.output", "the output folder does not exist; create it first");
    Json files = Json::array();
    const std::pair<const char*, const std::string*> items[] = {
        {"statements.jsonl", &out->statements}, {"README.md", &out->readme}, {"manifest.json", &out->manifest}};
    // Every refusal before any write: an existing file without --overwrite refuses the whole command.
    for (const auto& [name, bytes] : items)
        if (auto kept = inv.keepInputs({joinPath(dir, name)}); !kept.ok()) return R(kept.error());  // MG-4917
    for (const auto& [name, bytes] : items) {
        if (std::filesystem::exists(std::filesystem::path(joinPath(dir, name)), ec) && !inv.params["overwrite"].asBool())
            return R::fail("studio.output.exists", std::string(name) + " already exists in the output folder; pass --overwrite to replace it");
    }
    for (const auto& [name, bytes] : items) {
        auto w = inv.writeOutput(joinPath(dir, name), *bytes, name == std::string("README.md") ? "markdown" : name == std::string("manifest.json") ? "json" : "jsonl");
        if (!w.ok()) return R(w.error());
        Json f = w.value();
        f["name"] = name;
        files.push(f);
    }
    Json j = Json::object();
    j["schema"] = kCritiqueSetSchema;
    j["action"] = "write";
    j["outcome"] = "written";
    j["statements"] = Json(static_cast<std::int64_t>(out->statementCount));
    j["counts"] = out->counts;
    j["set_sha256"] = out->setSha256;
    j["manifest_sha256"] = sha256Hex(out->manifest);
    j["files"] = files;
    return j;
}

// ---------------- validity critique-set check ----------------
Result<Json> cmdCritiqueSetCheck(Invocation& inv) {
    using R = Result<Json>;
    if (hasArgs(inv)) return R::fail("studio.usage.critique_set", "validity critique-set check takes no positional words");
    for (const char* k : {"set", "templates"})
        if (!inv.params[k].isString()) return R::fail("studio.usage.critique_set", std::string("--") + k + " is required");
    const std::string dir = inv.params["set"].asString();
    std::map<std::string, std::string> data;
    auto tpl = readInput(inv.params["templates"].asString(), "critique_set", "the template list");
    if (!tpl.ok()) return R(tpl.error());
    data[cs::kTemplatesPath] = tpl.value();
    for (const char* name : {"facts.json", "statements.jsonl", "README.md", "manifest.json"}) {
        auto b = readInput(joinPath(dir, name), "critique_set", std::string("the set's ") + name);
        if (!b.ok()) return R(b.error());
        data[std::string(cs::kSetDir) + "/" + name] = b.value();
    }
    auto probs = cs::check(data);
    if (!probs.ok()) return R(critiqueSetError(probs.error()));
    auto regen = cs::regenerate(data[cs::kFactsPath], data[cs::kTemplatesPath]);
    Json list = Json::array();
    for (const auto& p : probs.value()) list.push(p);
    Json j = Json::object();
    j["schema"] = kCritiqueSetSchema;
    j["action"] = "check";
    j["outcome"] = probs->empty() ? "matches" : "differs";
    j["problems"] = list;
    j["statements"] = regen.ok() ? Json(static_cast<std::int64_t>(regen->statementCount)) : Json();
    j["counts"] = regen.ok() ? regen->counts : Json();
    j["set_sha256"] = regen.ok() ? Json(regen->setSha256) : Json();
    j["manifest_sha256"] = sha256Hex(data[cs::kManifestPath]);
    return j;
}

const char* kCountsOut = R"json("counts": {"type": "object", "description": "{by_label, by_class} of the regenerated statements"})json";

CatalogInfo critiqueSetWriteCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["facts", "templates", "out"], "properties": {
        "facts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the MG-701 facts.json (midigenesis.r6.critique_facts.v1)"},
        "templates": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the frozen template list (scripts/experiments/critique_templates.json)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing output folder for statements.jsonl, README.md and manifest.json"},
        "overwrite": {"type": "boolean", "description": "replace files that exist in the output folder"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})json");
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "action", "outcome", "statements", "counts", "set_sha256", "manifest_sha256", "files"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.critique_set/1"]}, "action": {"type": "string", "enum": ["write"]},
        "outcome": {"type": "string", "enum": ["written"]}, "statements": {"type": "integer", "minimum": 0},
        "set_sha256": {"type": "string"}, "manifest_sha256": {"type": "string"},
        "files": {"type": "array", "items": {"type": "object", "required": ["name", "format", "bytes", "sha256", "written"], "properties": {
            "name": {"type": "string"}, "format": {"type": "string"}, "bytes": {"type": "integer", "minimum": 0}, "sha256": {"type": "string"}, "written": {"type": "boolean"}}}}, )json") +
                         kCountsOut + "}}")
                            .c_str());
    c.outcomes = {"written"};
    c.sideEffect = "write";
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "critique-set", "write", "--facts", "{outdir}/facts.json", "--templates", "{outdir}/templates.json", "--out",
                    "{outdir}", "--json"},
                   3, "a facts file that does not exist is studio.io.critique_set"},
                  {{"studio", "validity", "critique-set", "write", "--facts", "{outdir}/facts.json", "--json"}, 2,
                   "write without --templates and --out is studio.usage.params"}};
    return c;
}

CatalogInfo critiqueSetCheckCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["set", "templates"], "properties": {
        "set": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a critique set folder holding facts.json, statements.jsonl, README.md and manifest.json"},
        "templates": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the frozen template list"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})json");
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "action", "outcome", "problems", "manifest_sha256"], "description": "statements, counts and set_sha256 are always present and null when the set could not be regenerated", "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.critique_set/1"]}, "action": {"type": "string", "enum": ["check"]},
        "outcome": {"type": "string", "enum": ["matches", "differs"]}, "problems": {"type": "array", "items": {"type": "string"}},
        "manifest_sha256": {"type": "string"}}})json"))
                            .c_str());
    c.outcomes = {"matches", "differs"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "critique-set", "check", "--set", "{outdir}", "--templates", "{outdir}/templates.json", "--json"}, 3,
                   "a set folder without its files is studio.io.critique_set"},
                  {{"studio", "validity", "critique-set", "check", "--json"}, 2, "check without --set and --templates is studio.usage.params"}};
    return c;
}


// ---------------------------------------------------------------- validity paraphrase-audit (MG-928)
constexpr const char* kParaphraseSchema = "mg.studio.paraphrase_audit/1";

Result<Json> readJsonFile(const std::string& path, const std::string& area, const std::string& what) {
    auto t = readInput(path, area, what);
    if (!t.ok()) return Result<Json>(t.error());
    auto j = Json::parse(t.value());
    if (!j.ok()) return Result<Json>::fail("studio.parse." + area, what + " is not JSON: " + j.error().message);
    return j.value();
}

std::string baseName(const std::string& rel) {
    const auto p = rel.find_last_of("/\\");
    return p == std::string::npos ? rel : rel.substr(p + 1);
}

Result<Json> cmdParaphraseAudit(Invocation& inv) {
    using R = Result<Json>;
    namespace pa = analysis::paraphrase;
    const std::string area = "paraphrase_audit";
    if (hasArgs(inv)) return R::fail("studio.usage." + area, "validity paraphrase-audit takes no positional words");
    for (const char* k : {"briefs", "sidecars", "paraphrases"})
        if (!inv.params[k].isString()) return R::fail("studio.usage." + area, std::string("--") + k + " is required");
    const std::string pdir = inv.params["paraphrases"].asString();
    std::error_code ec;
    if (!std::filesystem::is_directory(std::filesystem::path(pdir), ec))
        return R::fail("studio.io." + area, "the paraphrase folder does not exist");
    auto manifest = readJsonFile(joinPath(pdir, "manifest.json"), area, "the paraphrase manifest");
    if (!manifest.ok()) return manifest;
    std::vector<std::string> names;
    for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(pdir), ec)) {
        const std::string n = e.path().filename().string();
        if (e.is_regular_file() && n.size() > 5 && n.substr(n.size() - 5) == ".json" && n != "manifest.json") names.push_back(n);
    }
    std::sort(names.begin(), names.end());
    if (names.empty()) return R::fail("studio.io." + area, "the paraphrase folder holds no paraphrase set file");
    Json rows = Json::array(), briefs = Json::array(), problems = Json::array();
    std::size_t count = 0;
    for (const auto& n : names) {
        auto doc = readJsonFile(joinPath(pdir, n), area, n);
        if (!doc.ok()) return doc;
        const Json& d = doc.value();
        if (!d["source"].isString() || !d["sidecar"].isString())
            return R::fail("studio.validation." + area, n + " names no source or sidecar");
        auto brief = readInput(joinPath(inv.params["briefs"].asString(), baseName(d["source"].asString())), area, "the brief of " + n);
        if (!brief.ok()) return R(brief.error());
        auto side = readJsonFile(joinPath(inv.params["sidecars"].asString(), baseName(d["sidecar"].asString())), area, "the sidecar of " + n);
        if (!side.ok()) return side;
        auto a = pa::auditDoc(d, pa::briefText(brief.value()), side.value());
        if (!a.ok()) return R::fail("studio.validation." + area, n + ": " + a.error().message);
        Json bp = Json::array();
        for (const auto& p : a->docProblems) bp.push(p);
        Json b = Json::object();
        b["brief_id"] = a->briefId;
        b["problems"] = bp;
        briefs.push(b);
        for (const auto& [id, ps] : a->rows) {
            Json pl = Json::array();
            for (const auto& p : ps) pl.push(p);
            Json r = Json::object();
            r["id"] = id;
            r["brief_id"] = a->briefId;
            r["problems"] = pl;
            rows.push(r);
            ++count;
        }
        for (const auto& p : a->problems) problems.push(p);
    }
    std::map<std::string, std::string> present;
    if (manifest.value()["files"].isObject())
        for (const auto& [name, h] : manifest.value()["files"].asObject()) {
            (void)h;
            const std::string path = joinPath(pdir, name);
            if (std::filesystem::is_regular_file(std::filesystem::path(path), ec)) {
                auto b = readInput(path, area, name);
                if (!b.ok()) return R(b.error());
                present[name] = b.value();
            }
        }
    const auto sc = pa::setCheck(manifest.value(), present);
    Json setProblems = Json::array();
    for (const auto& p : sc.problems) setProblems.push(p);
    Json set = Json::object();
    set["files"] = sc.files;
    set["set_sha256"] = sc.setSha256;
    set["manifest_set_sha256"] = sc.manifestSetSha256;
    set["set_matches"] = sc.matches;
    set["problems"] = setProblems;
    Json j = Json::object();
    j["schema"] = kParaphraseSchema;
    j["paraphrases"] = Json(static_cast<std::int64_t>(count));
    j["rows"] = rows;
    j["briefs"] = briefs;
    j["problems"] = problems;
    j["problem_count"] = Json(static_cast<std::int64_t>(problems.size()));
    j["set"] = set;
    j["outcome"] = (problems.size() == 0 && sc.matches) ? "clean" : "problems";
    return j;
}

CatalogInfo paraphraseAuditCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["briefs", "sidecars", "paraphrases"], "properties": {
        "briefs": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "folder of the brief .md files (tests/fixtures/r6/main/briefs)"},
        "sidecars": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "folder of the brief target sidecars (tests/fixtures/r6/main/sidecars)"},
        "paraphrases": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the frozen paraphrase set folder with manifest.json (tests/r6/metamorphic/briefs)"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "paraphrases", "rows", "briefs", "problems", "problem_count", "set"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.paraphrase_audit/1"]}, "outcome": {"type": "string", "enum": ["clean", "problems"]},
        "paraphrases": {"type": "integer", "minimum": 0},
        "rows": {"type": "array", "items": {"type": "object", "required": ["id", "brief_id", "problems"], "properties": {
            "id": {"type": "string"}, "brief_id": {"type": "string"}, "problems": {"type": "array", "items": {"type": "string"}}}}},
        "briefs": {"type": "array", "items": {"type": "object", "required": ["brief_id", "problems"], "properties": {
            "brief_id": {"type": "string"}, "problems": {"type": "array", "items": {"type": "string"}}}}},
        "problems": {"type": "array", "items": {"type": "string"}, "description": "every problem in the order of the Python para_target_problems"},
        "problem_count": {"type": "integer", "minimum": 0},
        "set": {"type": "object", "required": ["files", "set_sha256", "manifest_set_sha256", "set_matches", "problems"], "properties": {
            "files": {"type": "object"}, "set_sha256": {"type": "string"}, "manifest_set_sha256": {"type": "string"},
            "set_matches": {"type": "boolean"}, "problems": {"type": "array", "items": {"type": "string"}}}}}})json");
    c.outcomes = {"clean", "problems"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "paraphrase-audit", "--briefs", "{outdir}", "--sidecars", "{outdir}", "--paraphrases", "{outdir}/none", "--json"}, 3,
                   "a paraphrase folder that does not exist is studio.io.paraphrase_audit"},
                  {{"studio", "validity", "paraphrase-audit", "--json"}, 2, "the audit without its folders is studio.usage.params"}};
    return c;
}

// ---------------------------------------------------------------- validity plan-fields (MG-928)
constexpr const char* kPlanFieldsSchema = "mg.studio.plan_fields/1";

Result<Json> planOf(const Invocation& inv, const char* fileKey, const char* genreKey) {
    namespace pf = analysis::planfields;
    auto t = readInput(inv.params[fileKey].asString(), "plan_fields", std::string("the plan of --") + (std::string(fileKey) == "probe" ? "probe" : fileKey));
    if (!t.ok()) return Result<Json>(t.error());
    auto f = pf::planFields(t.value(), inv.params[genreKey].isString() ? Json(inv.params[genreKey].asString()) : Json());
    if (!f.ok()) return Result<Json>::fail("studio.parse.plan_fields", f.error().message);
    return f;
}

Result<Json> cmdPlanFields(Invocation& inv) {
    using R = Result<Json>;
    namespace pf = analysis::planfields;
    const std::string area = "plan_fields";
    if (hasArgs(inv)) return R::fail("studio.usage." + area, "validity plan-fields takes no positional words");
    for (const char* k : {"a", "b"})
        if (!inv.params[k].isString()) return R::fail("studio.usage." + area, std::string("--") + k + " is required");
    if (inv.params["targets"].isString() != inv.params["text"].isString())
        return R::fail("studio.usage." + area, "--targets and --text go together");
    std::vector<std::string> announced;
    if (inv.params["announced"].isString()) {
        std::stringstream ss(inv.params["announced"].asString());
        for (std::string f; std::getline(ss, f, ',');) {
            if (f.empty()) continue;
            const auto& names = pf::fieldNames();
            if (std::find(names.begin(), names.end(), f) == names.end())
                return R::fail("studio.usage." + area, "unknown announced field '" + f + "'");
            announced.push_back(f);
        }
    }
    auto a = planOf(inv, "a", "genre_a");
    if (!a.ok()) return a;
    auto b = planOf(inv, "b", "genre_b");
    if (!b.ok()) return b;
    Json defaults;
    if (inv.params["probe"].isString()) {
        auto p = planOf(inv, "probe", "genre_probe");
        if (!p.ok()) return p;
        defaults = p.value();
    }
    Json fields = Json::object();
    std::int64_t flips = 0;
    if (inv.params["targets"].isString()) {
        auto targets = readJsonFile(inv.params["targets"].asString(), area, "the targets");
        if (!targets.ok()) return targets;
        auto text = readInput(inv.params["text"].asString(), area, "the brief text");
        if (!text.ok()) return R(text.error());
        fields = pf::compare(a.value(), b.value(), targets.value(), text.value(), defaults, announced);
    } else {
        for (const auto& f : pf::fieldNames()) {
            Json blk = Json::object();
            blk["original"] = a.value()[f];
            blk["paraphrase"] = b.value()[f];
            blk["verdict"] = pf::same(f, a.value()[f], b.value()[f]) ? "same" : "flip";
            fields[f] = blk;
        }
    }
    for (const auto& f : pf::fieldNames())
        if (fields[f]["verdict"].asString() == "flip") ++flips;
    Json j = Json::object();
    j["schema"] = kPlanFieldsSchema;
    j["a"] = a.value();
    j["b"] = b.value();
    j["defaults"] = defaults;
    j["fields"] = fields;
    j["flips"] = Json(flips);
    j["outcome"] = flips == 0 ? "agree" : "differ";
    return j;
}

CatalogInfo planFieldsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["a", "b"], "properties": {
        "a": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "plan MGL of the original brief"},
        "b": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "plan MGL of the paraphrase"},
        "genre_a": {"type": "string", "minLength": 1, "maxLength": 128, "description": "genre used for plan a (result.genre.used)"},
        "genre_b": {"type": "string", "minLength": 1, "maxLength": 128, "description": "genre used for plan b"},
        "targets": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "brief target sidecar JSON (with --text)"},
        "text": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "file holding the paraphrase text (with --targets)"},
        "probe": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "plan MGL of the neutral probe (defaults)"},
        "genre_probe": {"type": "string", "minLength": 1, "maxLength": 128, "description": "genre used for the probe"},
        "announced": {"type": "string", "minLength": 1, "maxLength": 256, "description": "comma list of fields whose fallback was announced"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "a", "b", "fields", "flips"], "description": "defaults (an object, or null without --defaults) is always present", "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.plan_fields/1"]}, "outcome": {"type": "string", "enum": ["agree", "differ"]},
        "a": {"type": "object"}, "b": {"type": "object"},
        "fields": {"type": "object", "description": "per field {original, paraphrase, verdict} plus target, stated and target_check with --targets"},
        "flips": {"type": "integer", "minimum": 0}}})json");
    c.outcomes = {"agree", "differ"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "plan-fields", "--a", "{outdir}/a.mgl", "--b", "{outdir}/b.mgl", "--json"}, 3,
                   "a plan file that does not exist is studio.io.plan_fields"},
                  {{"studio", "validity", "plan-fields", "--a", "{outdir}/a.mgl", "--json"}, 2, "plan-fields without --b is studio.usage.params"}};
    return c;
}


// ---------------------------------------------------------------- lab check-set, validity levels --summary (MG-929)
constexpr const char* kCheckSetSchema = "mg.studio.check_set/1";
constexpr const char* kLevelsSummarySchema = "mg.studio.levels_summary/1";
constexpr std::size_t kMaxShownEntries = 20;

Json stringList(const std::vector<std::string>& v, std::size_t limit) {
    Json a = Json::array();
    for (std::size_t i = 0; i < v.size() && i < limit; ++i) a.push(v[i]);
    return a;
}

// The records of a recorded list (E43 stratum_songs over recorded `validity levels` results) and its stratum label.
Result<std::pair<analysis::levels::Records, std::string>> loadRecorded(const std::string& listPath, const std::string& area) {
    using R = Result<std::pair<analysis::levels::Records, std::string>>;
    auto list = readJsonFile(listPath, area, "the recorded list");
    if (!list.ok()) return R(list.error());
    const Json& l = list.value();
    if (!l.isObject() || !l.contains("results") || !l["results"].isArray())
        return R::fail("studio.validation." + area, "the recorded list has no results array");
    const std::string stratum = l.contains("stratum") && l["stratum"].isString() ? l["stratum"].asString() : std::string("main");
    const auto dir = std::filesystem::path(listPath).parent_path();
    analysis::levels::Records recs;
    std::size_t i = 0;
    for (const auto& e : l["results"].asArray()) {
        ++i;
        const std::string at = "results entry " + std::to_string(i);
        if (!e.isObject() || !e.contains("song") || !e["song"].isString() || e["song"].asString().empty() || !e.contains("seed") ||
            e["seed"].type() != Json::Type::Int || e["seed"].asInt() < 0 || !e.contains("file") || !e["file"].isString())
            return R::fail("studio.validation." + area, at + " needs song, seed (integer) and file");
        const std::string status = e.contains("status") && e["status"].isString() ? e["status"].asString() : std::string("ok");
        if (status != "ok" && status != "excluded" && status != "refused")
            return R::fail("studio.validation." + area, at + ": status must be ok, excluded or refused");
        const std::string song = e["song"].asString();
        auto& rec = recs[song];
        Json result;
        if (status == "ok" && rec.status == "ok") {
            auto f = readJsonFile((dir / e["file"].asString()).string(), area, "the recorded file of " + at);
            if (!f.ok()) return R(f.error());
            const Json& env = f.value();
            result = env.isObject() && env.contains("result") ? env["result"] : env;
        }
        analysis::levels::addResult(rec, song, static_cast<std::uint64_t>(e["seed"].asInt()), status, result);
    }
    return std::make_pair(std::move(recs), stratum);
}

// The .mgl songs of a folder (sorted, song id = file stem) planted in process.
Result<analysis::levels::Records> plantFolder(const std::string& dir, const std::string& area) {
    using R = Result<analysis::levels::Records>;
    std::error_code ec;
    if (!std::filesystem::is_directory(std::filesystem::path(dir), ec)) return R::fail("studio.io." + area, "the songs folder does not exist");
    std::vector<std::filesystem::path> files;
    for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(dir), ec))
        if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    if (files.empty()) return R::fail("studio.io." + area, "the songs folder holds no .mgl song");
    std::vector<std::pair<std::string, Composition>> songs;
    for (const auto& f : files) {
        const std::string name = f.stem().string();
        auto t = readText(f.string(), kMaxInputBytes);
        if (!t.ok()) return R::fail("studio.io." + area, "cannot read song " + name);
        auto p = mgl::parseText(t.value());
        if (!p.ok()) return R::fail("studio.validation." + area, "song " + name + " does not parse as MGL");
        auto c = mgl::compile(*p.document);
        if (!c.ok()) return R::fail("studio.validation." + area, "song " + name + " does not compile");
        songs.emplace_back(name, *c.composition);
    }
    auto recs = analysis::levels::plantLevelSet(songs);
    if (!recs.ok()) return R::fail("studio.validation." + area, recs.error().code + ": " + recs.error().message);
    return recs;
}

Result<Json> cmdLabCheckSet(Invocation& inv) {
    using R = Result<Json>;
    namespace lv = analysis::levels;
    namespace pj = analysis::pyjson;
    const std::string area = "check_set";
    if (hasArgs(inv)) return R::fail("studio.usage." + area, "lab check-set takes no positional words");
    if (!inv.params["manifest"].isString()) return R::fail("studio.usage." + area, "--manifest is required");
    const bool hasRegen = inv.params["regenerate_from"].isString(), hasRecorded = inv.params["recorded"].isString();
    if (hasRegen == hasRecorded) return R::fail("studio.usage." + area, "give exactly one of --regenerate-from and --recorded");
    const std::string source = hasRegen ? inv.params["regenerate_from"].asString() : std::string();
    const std::string manifestPath = inv.params["manifest"].asString();
    Json j = Json::object();
    j["schema"] = kCheckSetSchema;
    if (source == "e06-cases" || source == "e60-cases") {
        auto frozen = readJsonFile(manifestPath, area, "the frozen case set");
        if (!frozen.ok()) return frozen;
        const Json regen = source == "e06-cases" ? analysis::casesets::e06Cases() : analysis::casesets::e60Cases();
        const auto cmp = analysis::casesets::compare(frozen.value(), regen);
        const std::string actual = sha256Hex(pj::dumps(regen, 1));
        j["kind"] = source;
        j["outcome"] = cmp.matches ? "matches" : "differs";
        j["matches"] = cmp.matches;
        j["expected_sha256"] = sha256Hex(pj::dumps(frozen.value(), 1));
        j["actual_sha256"] = actual;
        j["regenerated_sha256"] = actual;
        j["compared"] = static_cast<std::int64_t>(cmp.compared);
        j["differing"] = static_cast<std::int64_t>(cmp.differing.size());
        j["differing_entries"] = stringList(cmp.differing, kMaxShownEntries);
        return j;
    }
    lv::Records recs;
    if (hasRecorded) {
        auto r = loadRecorded(inv.params["recorded"].asString(), area);
        if (!r.ok()) return R(r.error());
        recs = std::move(r.value().first);
    } else if (source.rfind("levels:", 0) == 0 && source.size() > 7) {
        auto r = plantFolder(source.substr(7), area);
        if (!r.ok()) return R(r.error());
        recs = std::move(r).take();
    } else {
        return R::fail("studio.usage." + area, "--regenerate-from takes levels:DIR, e06-cases or e60-cases");
    }
    const std::string frozenPath = inv.params["frozen"].isString()
                                       ? inv.params["frozen"].asString()
                                       : (std::filesystem::path(manifestPath).parent_path() / "frozen.json").string();
    auto manifestBytes = readText(manifestPath, kMaxInputBytes);
    if (!manifestBytes.ok()) return R::fail("studio.io." + area, "cannot read the level manifest");
    auto frozenBytes = readText(frozenPath, kMaxInputBytes);
    if (!frozenBytes.ok()) return R::fail("studio.io." + area, "cannot read the frozen record");
    const Json regen = lv::levelManifest(recs);
    auto fc = lv::freezeCheck(manifestBytes.value(), frozenBytes.value(), regen);
    if (!fc.ok()) return R::fail("studio.parse." + area, fc.error().message);
    const auto& f = fc.value();
    j["kind"] = "levels";
    j["outcome"] = f.outcome;
    j["matches"] = f.outcome == "matches";
    j["expected_sha256"] = f.expectedSha256;
    j["actual_sha256"] = f.actualSha256;
    j["regenerated_sha256"] = sha256Hex(pj::dumps(regen, 1));
    j["regenerated_entries"] = static_cast<std::int64_t>(regen["entries"].asArray().size());
    j["compared"] = static_cast<std::int64_t>(f.compared);
    j["differing"] = f.differing ? Json(static_cast<std::int64_t>(*f.differing)) : Json();
    j["differing_entries"] = stringList(f.entries, kMaxShownEntries);
    if (!f.reason.empty()) j["reason"] = f.reason;
    return j;
}

CatalogInfo labCheckSetCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["manifest"], "properties": {
        "manifest": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the frozen set: a cases.json (E06, E60) or the MG-717 level manifest"},
        "regenerate_from": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "e06-cases, e60-cases or levels:DIR (plant every .mgl of DIR in process)"},
        "recorded": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "list of recorded validity levels results {stratum, results [{song, seed, file, status}]} (level sets)"},
        "frozen": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "frozen record of a level manifest (default frozen.json beside it)"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "kind", "outcome", "matches", "expected_sha256", "actual_sha256", "regenerated_sha256", "compared", "differing_entries"], "description": "differing (a count, or null when the frozen record cannot be compared entry by entry) is always present", "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.check_set/1"]}, "kind": {"type": "string", "enum": ["levels", "e06-cases", "e60-cases"]},
        "outcome": {"type": "string", "enum": ["matches", "differs", "level_set_mismatch", "manifest_not_frozen"]}, "matches": {"type": "boolean"},
        "expected_sha256": {"type": "string", "description": "frozen record: frozen.json manifest_sha256, or the canonical dump of the frozen cases"},
        "actual_sha256": {"type": "string", "description": "the manifest file bytes, or the canonical dump of the regenerated cases"},
        "regenerated_sha256": {"type": "string"}, "regenerated_entries": {"type": "integer", "minimum": 0},
        "compared": {"type": "integer", "minimum": 0},
        "differing_entries": {"type": "array", "maxItems": 20, "items": {"type": "string"}}, "reason": {"type": "string"}}})json");
    c.outcomes = {"matches", "differs", "level_set_mismatch", "manifest_not_frozen"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "lab", "check-set", "--manifest", "{outdir}/none.json", "--regenerate-from", "e60-cases", "--json"}, 3,
                   "a frozen case set that does not exist is studio.io.check_set"},
                  {{"studio", "lab", "check-set", "--regenerate-from", "e06-cases", "--json"}, 2, "check-set without --manifest is studio.usage.params"}};
    return c;
}

}  // namespace

// MG-929: E43 song rows, metric rows and control verdicts of recorded `validity levels` results.
Result<Json> cmdLevelsSummary(Invocation& inv) {
    using R = Result<Json>;
    const std::string area = "levels_summary";
    if (hasArgs(inv)) return R::fail("studio.usage." + area, "validity levels --summary takes no positional words");
    if (!inv.params["summary"].isString() || inv.params["summary"].asString() != "rho")
        return R::fail("studio.usage." + area, "--summary takes rho");
    if (!inv.params["recorded"].isString()) return R::fail("studio.usage." + area, "--summary rho needs --recorded LIST");
    int minClusters = analysis::levels::kMinClusters;
    if (inv.params["min_clusters"].isString()) {
        const std::string s = inv.params["min_clusters"].asString();
        const bool digits = !s.empty() && s.size() <= 6 && std::all_of(s.begin(), s.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        minClusters = digits ? std::stoi(s) : 0;
        if (minClusters < 2) return R::fail("studio.usage." + area, "--min-clusters takes an integer of at least 2");
    }
    auto rec = loadRecorded(inv.params["recorded"].asString(), area);
    if (!rec.ok()) return R(rec.error());
    const std::string stratum = inv.params["stratum"].isString() ? inv.params["stratum"].asString() : rec.value().second;
    Json j = analysis::levels::summary(stratum, rec.value().first, minClusters);
    j["schema"] = kLevelsSummarySchema;
    return j;
}

void addValiditySetCommands(Registry& r) {
    CommandRow w{"validity critique-set write",
                 "regenerate the MG-701 critique validation set (statements.jsonl, README.md, manifest.json) from facts.json and the frozen template list",
                 nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdCritiqueSetWrite};
    w.catalog = critiqueSetWriteCatalog();
    w.songOptional = true;
    r.add(std::move(w));
    CommandRow c{"validity critique-set check",
                 "check a critique validation set folder against a fresh regeneration, its manifest hashes and the construction-label rules; outcome matches | differs",
                 nullptr, false, {0, 1, 2, 3, 4, 5}, cmdCritiqueSetCheck};
    c.catalog = critiqueSetCheckCatalog();
    c.songOptional = true;
    r.add(std::move(c));
    CommandRow pa{"validity paraphrase-audit",
                  "audit the frozen MG-713 brief paraphrase set: explicit mentions, targets and the manifest set sha256; outcome clean | problems",
                  nullptr, false, {0, 1, 2, 3, 4, 5}, cmdParaphraseAudit};
    pa.catalog = paraphraseAuditCatalog();
    pa.songOptional = true;
    r.add(std::move(pa));
    CommandRow pf{"validity plan-fields",
                  "the MG-716 fields of two generation plans and their same/flip verdicts, with target checks given --targets and --text",
                  nullptr, false, {0, 1, 2, 3, 4}, cmdPlanFields};
    pf.catalog = planFieldsCatalog();
    pf.songOptional = true;
    r.add(std::move(pf));
    CommandRow ck{"lab check-set",
                  "check a frozen set against its regeneration (E06/E60 cases, the MG-717 level set from recorded results or a songs folder); outcome matches | differs | level_set_mismatch | manifest_not_frozen",
                  nullptr, false, {0, 1, 2, 3, 4, 5}, cmdLabCheckSet};
    ck.catalog = labCheckSetCatalog();
    ck.songOptional = true;
    r.add(std::move(ck));
}

}  // namespace mg::studio
