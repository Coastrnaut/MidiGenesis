// Round 7 group G5b "Validity sets": the validity fixtures the experiment scripts built in Python, now behind studio
// commands of the one command table (both hosts).
//  - validity critique-set write|check (MG-927): the MG-701 critique validation set regenerated from its facts and the
//    frozen template list, byte for byte, and its check (regeneration diff, manifest hashes, construction-label rules).
//    Contract: specs/927-mg-927-studio-validity-critique-set/contracts/critique-set-cli.md.
// Verdicts of a check that ran are result.outcome with exit 0; usage 2, input 3, parse 4, impossible regeneration 5,
// refused output 7. No clock, host or path in any result. Qt-free, offline: no provider, network or process launch.
#include <filesystem>
#include <map>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/critique_set.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/project.h"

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

const char* kCountsOut = R"json("counts": {"type": ["object", "null"], "description": "{by_label, by_class} of the regenerated statements"})json";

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
    c.output = schemaOf((std::string(R"json({"type": "object", "required": ["schema", "action", "outcome", "problems", "statements", "counts", "set_sha256", "manifest_sha256"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.critique_set/1"]}, "action": {"type": "string", "enum": ["check"]},
        "outcome": {"type": "string", "enum": ["matches", "differs"]}, "problems": {"type": "array", "items": {"type": "string"}},
        "statements": {"type": ["integer", "null"]}, "set_sha256": {"type": ["string", "null"]}, "manifest_sha256": {"type": "string"}, )json") +
                         kCountsOut + "}}")
                            .c_str());
    c.outcomes = {"matches", "differs"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "validity", "critique-set", "check", "--set", "{outdir}", "--templates", "{outdir}/templates.json", "--json"}, 3,
                   "a set folder without its files is studio.io.critique_set"},
                  {{"studio", "validity", "critique-set", "check", "--json"}, 2, "check without --set and --templates is studio.usage.params"}};
    return c;
}

}  // namespace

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
}

}  // namespace mg::studio
