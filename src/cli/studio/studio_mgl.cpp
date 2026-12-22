// `studio mgl grammar|diagnostics|fuzz|roundtrip|validate|repair` (MG-751, R6-173; paper reasons C05-R1, C01-R2,
// C03-R3): every MGL instrument an experiment uses, through the studio envelope. All read-only, no song needed, offline.
// grammar and diagnostics serve the MG-724/MG-735 bundle (the generators the committed docs/mgl/grammar files are made
// from); fuzz runs the MG-726 grammar campaign or the MG-166 byte fuzzer (the legacy `midigenesis mgl fuzz` function);
// roundtrip runs the MG-734 five-property check on one file; validate returns the checkPlan diagnostics, with the MG-750
// fixes only under --fixes; repair runs one offline repair turn: the first error reduced to the information level, the
// frozen mechanical repairer (mgl/repair_turn.h) as the scripted reply of the R6-032 mock provider, the reply checked and
// scored. Any provider other than mock is refused (exit 7) before a provider exists. Exit classes 0, 2, 3, 4, 5, 7 only;
// verdicts are result.outcome. Contract: specs/751-mg-751-agent-facing-mgl-studio-commands-and-grammar-bun/contracts/.
#include <algorithm>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/counterexamples.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/grammar_fuzz.h"
#include "midigenesis/mgl/repair_turn.h"
#include "midigenesis/mgl/robustness.h"
#include "midigenesis/mgl/roundtrip_check.h"
#include "midigenesis/mgl/semantic.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxMglBytes = 1024u * 1024u;
constexpr std::uint64_t kMaxCases = 5000;

std::string str(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }
bool flag(const Json& p, const char* key) { return p[key].isBool() && p[key].asBool(); }

// Whole number 0..max from a string or integer param; nullopt when malformed.
std::optional<std::uint64_t> whole(const Json& v, std::uint64_t max) {
    std::string s;
    if (v.isString()) s = v.asString();
    else if (v.isNumber()) s = v.dump();
    else return std::nullopt;
    if (s.empty() || s.size() > 20) return std::nullopt;
    std::uint64_t n = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        const std::uint64_t d = static_cast<std::uint64_t>(c - '0');
        if (n > (max - d) / 10) return std::nullopt;
        n = n * 10 + d;
    }
    return n;
}

Result<std::string> readMgl(Invocation& inv) {
    const std::string path = str(inv.params, "mgl");
    if (path.empty()) return Result<std::string>::fail("studio.usage.mgl_file", "give the plan file with --mgl FILE");
    auto t = readText(path, kMaxMglBytes + 1);
    if (!t.ok()) return Result<std::string>::fail("studio.io.mgl", "cannot read the plan file: " + t.error().message);
    if (t->size() > kMaxMglBytes) return Result<std::string>::fail("studio.io.mgl", "the plan file is larger than 1 MiB");
    return t;
}

Json diagnosticsJson(const std::vector<mgl::Diagnostic>& ds, bool withFixes) {
    Json a = Json::array();
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = mgl::severityName(d.severity);
        e["code"] = d.code;
        e["message"] = d.message;
        e["path"] = d.path;
        e["line"] = Json(d.location.line);
        e["column"] = Json(d.location.column);
        if (!d.hint.empty()) e["hint"] = d.hint;
        if (withFixes && !d.fixes.empty()) e["fixes"] = mgl::fixesToJson(d);
        a.push(e);
    }
    return a;
}

std::size_t errorCount(const std::vector<mgl::Diagnostic>& ds) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [](const mgl::Diagnostic& d) { return d.severity == mgl::Severity::Error; }));
}

// ---------------- grammar ----------------
Result<Json> cmdGrammar(Invocation& inv) {
    std::string format = str(inv.params, "format");
    if (format.empty()) format = "json";
    if (format != "json" && format != "ebnf")
        return Result<Json>::fail("studio.usage.mgl_format", "--format must be ebnf or json (got '" + format + "')");
    const std::string text = format == "ebnf" ? mgl::mglGrammarEbnf() : mgl::mglGrammarJsonText();
    Json j = Json::object();
    j["format"] = format;
    j["path"] = format == "ebnf" ? "docs/mgl/grammar/mgl-1.ebnf" : "docs/mgl/grammar/mgl-1.grammar.json";
    j["sha256"] = sha256Hex(text);
    j["text"] = text;
    return j;
}

// ---------------- diagnostics ----------------
Json registryEntry(const Json& codes, const std::string& code) {
    for (const auto& e : codes.asArray())
        if (e["code"].asString() == code) {
            Json out = e;
            const auto& fixed = mgl::fixedCodes();
            out["fixable"] = Json(std::find(fixed.begin(), fixed.end(), code) != fixed.end());
            return out;
        }
    return Json();
}

Result<Json> cmdDiagnostics(Invocation& inv) {
    const bool list = flag(inv.params, "list");
    const std::string code = str(inv.params, "explain");
    if (list == !code.empty())
        return Result<Json>::fail("studio.usage.mgl_code", "give --list or --explain CODE: studio mgl diagnostics --list|--explain CODE");
    const Json reg = mgl::diagnosticRegistryJson();
    const Json& codes = reg["codes"];
    Json j = Json::object();
    j["registry_schema"] = mgl::kDiagnosticRegistrySchema;
    if (list) {
        Json a = Json::array();
        for (const auto& e : codes.asArray()) {
            Json r = Json::object();
            r["code"] = e["code"];
            r["stage"] = e["stage"];
            r["severity"] = e["severity"];
            a.push(r);
        }
        j["count"] = Json(static_cast<std::uint64_t>(a.size()));
        j["codes"] = a;
        return j;
    }
    Json entry = registryEntry(codes, code);
    if (entry.isNull()) {
        std::vector<std::string> names;
        for (const auto& e : codes.asArray()) names.push_back(e["code"].asString());
        const auto near = mgl::nearestName(code, names);
        return Result<Json>::fail("studio.usage.mgl_code", "'" + code + "' is not a registered diagnostic code" +
                                                               (near ? "; did you mean " + *near + "?" : std::string()));
    }
    j["entry"] = entry;
    return j;
}

// ---------------- fuzz ----------------
Result<Json> cmdFuzz(Invocation& inv) {
    const std::string mode = str(inv.params, "mode");
    if (mode != "grammar" && mode != "uniform" && mode != "bytes")
        return Result<Json>::fail("studio.usage.mgl_fuzz", "--mode must be grammar, uniform or bytes");
    std::uint64_t seed = mode == "bytes" ? 1 : mgl::kGrammarFuzzDefaultSeed;
    if (inv.params.contains("seed")) {
        auto s = whole(inv.params["seed"], UINT64_MAX);
        if (!s) return Result<Json>::fail("studio.usage.mgl_fuzz", "--seed must be a whole number 0..18446744073709551615");
        seed = *s;
    } else if (inv.seed) {
        seed = *inv.seed;  // the CLI --seed, parsed once by the studio runner
    }
    std::uint64_t cases = 200;
    if (inv.params.contains("cases")) {
        auto c = whole(inv.params["cases"], UINT64_MAX);
        if (!c || *c < 1 || *c > kMaxCases) return Result<Json>::fail("studio.usage.mgl_fuzz", "--cases must be 1..5000");
        cases = *c;
    }
    Json j = Json::object();
    j["mode"] = mode;
    j["seed"] = Json(seed);
    j["cases_requested"] = Json(cases);
    std::size_t findings = 0;
    if (mode == "bytes") {
        auto text = readMgl(inv);
        if (!text.ok()) return Result<Json>(text.error());
        mgl::FuzzOptions o;
        o.seed = seed;
        o.iterations = static_cast<std::size_t>(cases);
        const auto r = mgl::fuzzInputs({text.value()}, o);
        j["cases"] = Json(static_cast<std::uint64_t>(r.cases));
        j["parsed"] = Json(static_cast<std::uint64_t>(r.parsed));
        j["compiled"] = Json(static_cast<std::uint64_t>(r.compiled));
        j["refused"] = Json(static_cast<std::uint64_t>(r.refused));
        Json fl = Json::array();
        for (const auto& f : r.findings) {
            Json e = Json::object();
            e["kind"] = f.kind;
            e["stage"] = f.stage;
            e["index"] = Json(static_cast<std::uint64_t>(f.index));
            fl.push(e);
        }
        findings = r.findings.size();
        j["findings"] = Json(static_cast<std::uint64_t>(findings));
        j["finding_list"] = fl;
    } else {
        mgl::GrammarFuzzOptions o;
        o.seed = seed;
        o.mode = mode == "grammar" ? "coverage" : "uniform";
        o.k = 1;
        o.maxCases = static_cast<std::size_t>(cases);
        o.stability = false;
        const auto r = mgl::runGrammarFuzz(o);
        std::size_t valid = 0, invalid = 0;
        for (const auto& c : r.cases) (c.mode == "valid" ? valid : invalid)++;
        j["cases"] = Json(static_cast<std::uint64_t>(r.cases.size()));
        j["valid"] = Json(static_cast<std::uint64_t>(valid));
        j["invalid"] = Json(static_cast<std::uint64_t>(invalid));
        j["production_coverage"] = Json(r.productionCoverage());
        j["alternative_coverage"] = Json(r.alternativeCoverage());
        Json fl = Json::array();
        for (const auto& f : r.findings) {
            Json e = Json::object();
            e["kind"] = f.kind;
            e["stage"] = f.stage;
            e["index"] = Json(static_cast<std::uint64_t>(f.caseIndex));
            fl.push(e);
        }
        findings = r.findings.size();
        j["findings"] = Json(static_cast<std::uint64_t>(findings));
        j["finding_list"] = fl;
        j["report_sha256"] = sha256Hex(r.reportJson().dump());
    }
    j["outcome"] = findings == 0 ? "clean" : "findings";
    return j;
}

// ---------------- roundtrip ----------------
Result<Json> cmdRoundtrip(Invocation& inv) {
    auto text = readMgl(inv);
    if (!text.ok()) return Result<Json>(text.error());
    mgl::RoundtripOptions o;
    o.shrink = false;
    const auto r = mgl::checkDocument(text.value(), o);
    if (!r.loaded) return Result<Json>::fail("studio.parse.mgl", "the plan does not load, so no round-trip property can be checked");
    Json props = Json::array();
    bool fails = false;
    for (int i = 0; i < mgl::kRoundtripProperties; ++i) {
        Json p = Json::object();
        p["id"] = "P" + std::to_string(i + 1);
        const std::string& out = r.outcome[static_cast<std::size_t>(i)];
        p["outcome"] = out == "held" ? "held" : out == "failed" ? "failed" : "skipped";
        p["reason"] = r.reason[static_cast<std::size_t>(i)];
        fails = fails || out == "failed";
        props.push(p);
    }
    Json j = Json::object();
    j["properties"] = props;
    j["outcome"] = fails ? "fails" : "holds";
    return j;
}

// ---------------- validate ----------------
Result<Json> cmdValidate(Invocation& inv) {
    auto text = readMgl(inv);
    if (!text.ok()) return Result<Json>(text.error());
    const auto c = mgl::checkPlan(text.value());
    Json j = Json::object();
    j["ok"] = Json(c.ok());
    j["errors"] = Json(static_cast<std::uint64_t>(errorCount(c.diagnostics)));
    j["diagnostics"] = diagnosticsJson(c.diagnostics, flag(inv.params, "fixes"));
    if (!c.document) {
        inv.errorResult = j;
        return Result<Json>::fail("studio.parse.mgl", "the plan does not parse (see result.diagnostics)");
    }
    if (!c.ok()) {
        inv.errorResult = j;
        return Result<Json>::fail("studio.validation.mgl", "the plan is not valid (see result.diagnostics)");
    }
    return j;
}

// ---------------- repair ----------------
Result<Json> cmdRepair(Invocation& inv) {
    const std::string provider = str(inv.params, "provider");
    if (provider != "mock")
        return Result<Json>::fail("studio.provider.unavailable_in_cli",
                                  "mgl repair runs offline on the mock provider only (--provider mock); no provider was called");
    std::string infoName = str(inv.params, "info");
    if (infoName.empty()) infoName = "fix";
    const auto level = mgl::repairInfoFromName(infoName);
    if (!level) return Result<Json>::fail("studio.usage.mgl_info", "--info must be code, locator, hint or fix");
    auto text = readMgl(inv);
    if (!text.ok()) return Result<Json>(text.error());
    const auto before = mgl::checkPlan(text.value());
    const std::size_t errorsBefore = errorCount(before.diagnostics);
    Json j = Json::object();
    j["info"] = infoName;
    j["provider_class"] = "mock";
    j["cost_usd"] = Json(0.0);
    j["errors_before"] = Json(static_cast<std::uint64_t>(errorsBefore));
    if (errorsBefore == 0) {
        j["errors_after"] = Json(static_cast<std::uint64_t>(0));
        j["provider_calls"] = Json(0);
        j["outcome"] = mgl::scoreRepair(0, 0);
        return j;
    }
    const mgl::Diagnostic* first = nullptr;
    for (const auto& d : before.diagnostics)
        if (d.severity == mgl::Severity::Error) {
            first = &d;
            break;
        }
    const mgl::Diagnostic reduced = mgl::reduceDiagnostic(*first, *level);
    Json sent = mgl::reducedDiagnosticJson(reduced, *level);
    // MG-2708: only on request, so that the output without the option keeps its bytes.
    const bool withCounterexamples = flag(inv.params, "counterexamples");
    mgl::PlanCounterexamples counterexamples;
    if (withCounterexamples) {
        counterexamples = mgl::planCounterexamples(text.value());
        sent["counterexamples"] = mgl::counterexamplesJson(counterexamples);
    }
    // The frozen repairer's output is the mock provider's scripted reply (R6-032); nothing leaves the process.
    ai::StructuredResponse reply;
    reply.ok = true;
    reply.text = mgl::mechanicalRepair(text.value(), reduced, *level);
    reply.isMock = true;
    reply.providerName = "mock";
    ai::ScriptedModelProvider mock("mock", ai::offlineCapabilities(), {reply});
    ai::StructuredRequest req;
    req.system = "Repair the MGL plan. Reply with the whole corrected plan only.";
    req.turns.push_back({"user", "PLAN:\n" + text.value() + "\nDIAGNOSTIC:\n" + sent.dump(), {}, {}});
    const auto got = mock.send(req);
    const auto after = mgl::checkPlan(got.text);
    const std::size_t errorsAfter = errorCount(after.diagnostics);
    j["sent"] = sent;
    j["reply_sha256"] = sha256Hex(got.text);
    j["reply_changed"] = Json(got.text != text.value());
    j["errors_after"] = Json(static_cast<std::uint64_t>(errorsAfter));
    j["provider_calls"] = Json(mock.calls());
    j["outcome"] = mgl::scoreRepair(errorsBefore, errorsAfter);
    if (withCounterexamples) {
        j["counterexamples"] = mgl::counterexamplesJson(counterexamples);
        Json changed = Json::array();
        for (const std::string& name : mgl::changedKeptStatements(counterexamples, text.value(), got.text)) changed.push(Json(name));
        j["changed_kept"] = std::move(changed);
    }
    return j;
}

// ---------------- catalog ----------------
Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

constexpr const char* kMglParam = R"js("mgl": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)"})js";

CatalogInfo info(const std::string& params, const char* output, std::vector<std::string> outcomes, std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = schemaOf(("{\"type\": \"object\", \"additionalProperties\": false, \"properties\": {" + params + "}}").c_str());
    c.output = schemaOf(output);
    c.outcomes = std::move(outcomes);
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = std::move(examples);
    return c;
}

void addRow(Registry& r, const char* name, const char* summary, std::vector<int> exits, Handler h, CatalogInfo c) {
    CommandRow row{name, summary, nullptr, false, std::move(exits), std::move(h)};
    row.catalog = std::move(c);
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace

void addMglCommands(Registry& r) {
    addRow(r, "mgl grammar", "the MGL grammar bundle: EBNF or grammar JSON, byte-identical to docs/mgl/grammar (no song needed)", {0, 1, 2},
           cmdGrammar,
           info(R"js("format": {"type": "string", "minLength": 1, "maxLength": 16, "description": "grammar form: ebnf or json (default json)"})js",
                R"js({"type": "object", "required": ["format", "path", "sha256", "text"], "properties": {
                    "format": {"type": "string", "enum": ["ebnf", "json"]}, "path": {"type": "string"},
                    "sha256": {"type": "string"}, "text": {"type": "string"}}})js",
                {}, {{{"studio", "mgl", "grammar", "--format", "ebnf", "--json"}, 0, "the EBNF text of MGL 1 and its sha256"},
                     {{"studio", "mgl", "grammar", "--format", "yaml", "--json"}, 2, "an unknown format is refused with studio.usage.mgl_format"}}));
    addRow(r, "mgl diagnostics", "the MGL diagnostic registry: --list every code, or --explain CODE (entry and whether a fix exists)",
           {0, 1, 2}, cmdDiagnostics,
           info(R"js("list": {"type": "boolean", "description": "every registered code in registry order"},
                     "explain": {"type": "string", "minLength": 1, "maxLength": 128, "description": "one code's registry entry"})js",
                R"js({"type": "object", "required": ["registry_schema"], "properties": {
                    "registry_schema": {"type": "string"}, "count": {"type": "integer", "minimum": 0},
                    "codes": {"type": "array", "items": {"type": "object", "required": ["code", "stage", "severity"], "properties": {
                        "code": {"type": "string"}, "stage": {"type": "string"}, "severity": {"type": "string"}}}},
                    "entry": {"type": "object", "required": ["code", "fixable"], "properties": {
                        "code": {"type": "string"}, "fixable": {"type": "boolean"}}}}})js",
                {}, {{{"studio", "mgl", "diagnostics", "--explain", "mgl.sem.unknown_engine", "--json"}, 0,
                      "the registry entry of mgl.sem.unknown_engine, fixable true"},
                     {{"studio", "mgl", "diagnostics", "--explain", "mgl.sem.unknown_engin", "--json"}, 2,
                      "an unregistered code is refused with studio.usage.mgl_code naming the nearest code"}}));
    addRow(r, "mgl fuzz", "MGL fuzzing: grammar-coverage or uniform sentence campaign, or the byte mutation fuzzer on --mgl (legacy mgl fuzz)",
           {0, 1, 2, 3}, cmdFuzz,
           info(std::string(R"js("mode": {"type": "string", "minLength": 1, "maxLength": 16, "description": "grammar, uniform or bytes"},
                     "seed": {"type": "string", "minLength": 1, "maxLength": 20, "description": "whole number seed"},
                     "cases": {"type": "string", "minLength": 1, "maxLength": 4, "description": "1..5000, default 200"}, )js") + kMglParam,
                R"js({"type": "object", "required": ["mode", "seed", "cases_requested", "cases", "findings", "finding_list", "outcome"], "properties": {
                    "mode": {"type": "string"}, "seed": {"type": "integer"}, "cases_requested": {"type": "integer"},
                    "cases": {"type": "integer"}, "findings": {"type": "integer"}, "finding_list": {"type": "array", "items": {"type": "object", "required": ["kind", "stage", "index"], "properties": {
                        "kind": {"type": "string"}, "stage": {"type": "string"}, "index": {"type": "integer", "minimum": 0}}}},
                    "outcome": {"type": "string", "enum": ["clean", "findings"]}}})js",
                {"clean", "findings"},
                {{{"studio", "mgl", "fuzz", "--mode", "bytes", "--mgl", "{song}", "--seed", "7", "--cases", "20", "--json"}, 0,
                  "20 byte mutants of the song through every stage, the same counts as midigenesis mgl fuzz --seed 7 --iterations 20"},
                 {{"studio", "mgl", "fuzz", "--mode", "grammar", "--cases", "0", "--json"}, 2, "a case count outside 1..5000 is refused"}}));
    addRow(r, "mgl roundtrip", "the five formatter round-trip properties (P1..P5) on --mgl FILE; a failing property is an outcome",
           {0, 1, 2, 3, 4}, cmdRoundtrip,
           info(kMglParam,
                R"js({"type": "object", "required": ["properties", "outcome"], "properties": {
                    "properties": {"type": "array", "items": {"type": "object", "required": ["id", "outcome", "reason"], "properties": {
                        "id": {"type": "string"}, "outcome": {"type": "string", "enum": ["held", "failed", "skipped"]},
                        "reason": {"type": "string"}}}},
                    "outcome": {"type": "string", "enum": ["holds", "fails"]}}})js",
                {"holds", "fails"},
                {{{"studio", "mgl", "roundtrip", "--mgl", "{song}", "--json"}, 0, "P1..P5 on the song"}}));
    addRow(r, "mgl validate", "validation diagnostics of --mgl FILE (the checkPlan of mgl validate and MCP); --fixes adds the offered fixes",
           {0, 1, 2, 3, 4, 5}, cmdValidate,
           info(std::string(kMglParam) + R"js(, "fixes": {"type": "boolean", "description": "add the MG-750 machine-applicable fixes"})js",
                R"js({"type": "object", "required": ["ok", "errors", "diagnostics"], "properties": {
                    "ok": {"type": "boolean"}, "errors": {"type": "integer"}, "diagnostics": {"type": "array", "items": {"type": "object", "required": ["severity", "code", "message", "path", "line", "column"],
                        "properties": {"severity": {"type": "string"}, "code": {"type": "string"}, "message": {"type": "string"},
                        "path": {"type": "string"}, "line": {"type": "integer"}, "column": {"type": "integer"}, "hint": {"type": "string"},
                        "fixes": {"type": "array", "items": {"type": "object", "required": ["rationale", "edits"], "properties": {
                            "rationale": {"type": "string"}, "edits": {"type": "array", "items": {"type": "object"}}}}}}}}}})js",
                {}, {{{"studio", "mgl", "validate", "--mgl", "{song}", "--fixes", "--json"}, 0, "a valid plan: no diagnostics of error severity"}}));
    addRow(r, "mgl repair", "one offline repair turn on --mgl FILE at --info code|locator|hint|fix through the mock provider (--provider mock only)",
           {0, 1, 2, 3, 7}, cmdRepair,
           info(std::string(kMglParam) + R"js(, "provider": {"type": "string", "minLength": 1, "maxLength": 64, "description": "mock only; anything else exits 7"},
                     "info": {"type": "string", "minLength": 1, "maxLength": 16, "description": "information level: code, locator, hint or fix (default fix)"},
                     "counterexamples": {"type": "boolean", "description": "also send every problem as a typed counterexample, hard or soft, and the statements to keep"})js",
                R"js({"type": "object", "required": ["info", "provider_class", "cost_usd", "errors_before", "errors_after", "outcome"], "properties": {
                    "info": {"type": "string"}, "provider_class": {"type": "string", "enum": ["mock"]}, "cost_usd": {"type": "number"},
                    "errors_before": {"type": "integer"}, "errors_after": {"type": "integer"}, "sent": {"type": "object"},
                    "counterexamples": {"type": "object"}, "changed_kept": {"type": "array", "items": {"type": "string"}},
                    "outcome": {"type": "string", "enum": ["repaired", "improved", "unchanged", "worse", "not_applicable"]}}})js",
                {"repaired", "improved", "unchanged", "worse", "not_applicable"},
                {{{"studio", "mgl", "repair", "--mgl", "{song}", "--provider", "mock", "--info", "fix", "--json"}, 0,
                  "a valid song: not_applicable, no repair turn"},
                 {{"studio", "mgl", "repair", "--mgl", "{song}", "--provider", "claude", "--json"}, 7,
                  "any provider other than mock is refused before a provider exists"}}));
}

}  // namespace mg::studio
