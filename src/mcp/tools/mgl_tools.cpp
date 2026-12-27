// MG-183 read-only MGL tools: mgl.validate (MG-831: the same validation as `midigenesis mgl validate`) and mgl.format (canonical text or JSON); MG-619 adds
// mgl.lint (plan lint before compile, findings with fix hints); MG-638 adds mgl.registers (whole-mix register layout
// proposal with measured collisions; propose only); MG-670 adds plan.replay (re-realise a recorded plan with its seed and
// hash the SMF per track); MG-751 adds mgl.grammar (the committed grammar bundle and diagnostic registry entries). They take
// MGL source text (or a diagnostic code) as an argument and never read or write files.
#include "midigenesis/generators/math.h"
#include <set>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "tool_support.h"
#include "performance_policy_schema.h"
#include "midigenesis/core/plan_size.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_import.h"
#include "midigenesis/mgl/chart_identity.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/chart_format.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/register_plan.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/warning_place.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/chart_refresh.h"
#include "midigenesis/workspace/service.h"

namespace mg::mcp {

namespace {

constexpr int kMaxSourceChars = 262144;  // mgl.lint: the schema bound (characters)
// MG-1709: mgl.validate and mgl.format refuse a plan over core::kMaxPlanBytes themselves, with the message the CLI prints;
// their schema bound is the bounded-string ceiling (the MCP message limit), so the generic schema check never answers first.
constexpr int kMaxPlanSchemaChars = 1048576;
constexpr int kMaxDiagnostics = 100;

Json sourceInputSchema(bool withForm, int maxLength) {
    const std::string bound = std::to_string(maxLength);
    const std::string source = R"("source":{"type":"string","minLength":1,"maxLength":)" + bound +
                               R"(,"description":"MGL plan as text or canonical JSON"})";
    const std::string form = R"(,"form":{"type":"string","enum":["text","json"],"maxLength":4,"description":"output form, default text"})";
    return Json::parse(R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{)" + source +
                       (withForm ? form : std::string()) + "}}")
        .value();
}

// MG-1709: the shared plan size refusal (code and message as on the command line), or nullopt.
std::optional<ToolOutcome> planSizeRefused(const std::string& source) {
    if (const auto refusal = core::planSizeRefusal(source.size())) return support::fail(core::kPlanTooLargeCode, *refusal);
    return std::nullopt;
}

const char* kDiagnosticsSchema = R"({"type":"array","maxItems":101,"items":{"type":"object","additionalProperties":false,
    "required":["severity","code","message","path","line","column"],"properties":{
    "severity":{"type":"string","enum":["error","warning","note"]},"code":{"type":"string"},"message":{"type":"string"},
    "path":{"type":"string"},"line":{"type":"integer","minimum":0},"column":{"type":"integer","minimum":0},
    "hint":{"type":"string","description":"fix suggestion, present when the checker has one"},
    "fixes":{"type":"array","maxItems":1,"description":"MG-750 machine-applicable fixes, offered only (never applied); present when one exists",
      "items":{"type":"object","additionalProperties":false,"required":["rationale","edits"],"properties":{
        "rationale":{"type":"string"},
        "edits":{"type":"array","minItems":1,"items":{"type":"object","additionalProperties":false,"properties":{
          "start":{"type":"integer","minimum":0},"end":{"type":"integer","minimum":0},"replacement":{"type":"string"},
          "pointer":{"type":"string"},"value":{"type":"string"}}}}}}}}}})";

// MG-4024: with the optional object "place" (bar and tick, or the reason why there is none).
Json diagnosticsSchema() {
    Json s = Json::parse(kDiagnosticsSchema).value();
    s["items"]["properties"]["place"] = Json::parse(mgl::placeSchema()).value();
    return s;
}

Json validateOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,"required":["ok","diagnostics"],"properties":{
        "ok":{"type":"boolean","description":"true when the plan has no error diagnostics"}}})").value();
    s["properties"]["flags"] = Json::parse(mgl::songFlagsSchema()).value();  // MG-1982
    s["properties"]["diagnostics"] = diagnosticsSchema();
    return s;
}

Json formatOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,"required":["ok","diagnostics"],"properties":{
        "ok":{"type":"boolean"},"text":{"type":"string","description":"canonical form, present when ok"}}})").value();
    s["properties"]["diagnostics"] = diagnosticsSchema();
    return s;
}

Json diagnosticsJson(std::vector<mgl::Diagnostic> ds) {
    mgl::boundDiagnostics(ds, kMaxDiagnostics);
    if (std::any_of(ds.begin(), ds.end(), [](const mgl::Diagnostic& d) { return d.place && d.place->complete(); })) mgl::placeClosingLine(ds);
    JsonArray a;
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = Json(mgl::severityName(d.severity));
        e["code"] = Json(d.code);
        e["message"] = Json(d.message);
        e["path"] = Json(d.path);
        e["line"] = Json(d.location.line);
        e["column"] = Json(d.location.column);
        if (!d.hint.empty()) e["hint"] = Json(d.hint);  // MG-831 (RP-178 F4-06): the CLI's fix hint
        if (!d.fixes.empty()) e["fixes"] = mgl::fixesToJson(d);  // MG-750: additive, the shared serialiser
        if (d.place && d.place->complete()) e["place"] = mgl::placeJson(*d.place);      // MG-4024: the plan checks fill it
        a.push_back(std::move(e));
    }
    return Json(std::move(a));
}

ToolOutcome runValidate(const Json& args, ToolContext&) {
    if (auto refused = planSizeRefused(args["source"].asString())) return *refused;
    // MG-831 (RP-178 F4-01): the one validation of `midigenesis mgl validate` and the studio check (load text or JSON, then
    // the generator-free compile stages); ok is false exactly when the CLI exits non-zero.
    auto check = mgl::checkPlan(args["source"].asString());
    ToolOutcome o;
    o.structured = Json::object();
    o.structured["ok"] = Json(check.ok());
    if (!check.flags.empty()) o.structured["flags"] = mgl::songFlagsJson(check.flags);  // MG-1982: accepted, but counted apart
    o.structured["diagnostics"] = diagnosticsJson(std::move(check.diagnostics));
    return o;
}

// MG-619: lint output. Findings follow the core LintFinding contract (specs/619-mg-619-mgl-plan-lint/contracts/lint.md).
Json lintOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,
        "required":["ok","parseOk","errors","warnings","findings","rulesSkipped"],"properties":{
        "ok":{"type":"boolean","description":"true when the plan parsed and lint found no errors"},
        "parseOk":{"type":"boolean"},
        "errors":{"type":"integer","minimum":0},"warnings":{"type":"integer","minimum":0},
        "findings":{"type":"array","maxItems":101,"items":{"type":"object","additionalProperties":false,
            "required":["rule","severity","line","column","path","message","hint","track","section","theme"],"properties":{
            "rule":{"type":"string"},"severity":{"type":"string","enum":["error","warning","note"]},
            "line":{"type":"integer","minimum":0},"column":{"type":"integer","minimum":0},"path":{"type":"string"},
            "message":{"type":"string"},"hint":{"type":"string"},"track":{"type":"string"},"section":{"type":"string"},
            "theme":{"type":"string"},
            "cause":{"type":"string","description":"only with rule lint.engine.precondition: why the engine cannot play this cell"}}}},
        "rulesSkipped":{"type":"array","maxItems":16,"items":{"type":"object","additionalProperties":false,
            "required":["rule","reason"],"properties":{"rule":{"type":"string"},"reason":{"type":"string"}}}}}})").value();
    s["properties"]["flags"] = Json::parse(mgl::songFlagsSchema()).value();
    s["properties"]["findings"]["items"]["properties"]["place"] = Json::parse(mgl::placeSchema()).value();  // MG-4024
    return s;
}

ToolOutcome runLint(const Json& args, ToolContext&) {
    const std::string source = args["source"].asString();
    auto parsed = mgl::parseAny(source);
    ToolOutcome o;
    o.structured = Json::object();
    if (!parsed.ok()) {  // nothing to lint: report the parse diagnostics as findings
        std::vector<mgl::Diagnostic> ds = parsed.diagnostics;
        mgl::boundDiagnostics(ds, kMaxDiagnostics);
        mgl::PlanPlaces(nullptr, source).apply(ds);  // MG-4024: the bar is not known, the plan has errors
        JsonArray fs;
        std::int64_t errors = 0, warnings = 0;
        for (const auto& d : ds) {
            Json e = Json::object();
            e["rule"] = Json(d.code);
            e["severity"] = Json(mgl::severityName(d.severity));
            e["line"] = Json(d.location.line);
            e["column"] = Json(d.location.column);
            e["path"] = Json(d.path);
            e["message"] = Json(d.message);
            e["hint"] = Json(d.hint);
            e["track"] = Json(std::string());
            e["section"] = Json(std::string());
            e["theme"] = Json(std::string());
            if (d.place && d.place->complete()) e["place"] = mgl::placeJson(*d.place);
            errors += d.severity == mgl::Severity::Error;
            warnings += d.severity == mgl::Severity::Warning;
            fs.push_back(std::move(e));
        }
        o.structured["ok"] = Json(false);
        o.structured["parseOk"] = Json(false);
        o.structured["errors"] = Json(errors);
        o.structured["warnings"] = Json(warnings);
        o.structured["findings"] = Json(std::move(fs));
        o.structured["rulesSkipped"] = Json(JsonArray{});
        return o;
    }
    mgl::LintOptions lintOptions;
    lintOptions.engineCells = true;  // MG-3793: every refusing engine cell, with track, section and the engine's limits
    auto report = mgl::lintPlan(*parsed.document, lintOptions);
    mgl::PlanPlaces(&*parsed.document, source).apply(report.findings);  // MG-4024
    const Json j = mgl::lintReportJson(report);
    // MG-4121 (re-check of MG-1710): the one plan check of mgl.validate (loading, the generator-free stages and, when they
    // pass within the limits, the MG-1258 engine stage) runs once on the same source, and each of its errors becomes an
    // error finding with validate's code, line and hint, after lint's own findings and once per code, line and column.
    // So a plan that mgl.validate refuses never lints ok. It replaces the separate engine run here (one strict compile).
    const auto check = mgl::checkPlan(source);
    const std::vector<mgl::SongFlag>& flags = check.flags;  // MG-1982: of the song that stage compiled
    // MG-3793: the engine-stage errors stay as MG-1258 defined them (the first refusing cell, now from the plan check);
    // the lint's lint.engine.precondition findings add every refusing cell with its track, section and the engine's limits.
    std::vector<const mgl::Diagnostic*> added;
    for (const auto& d : check.diagnostics) {
        if (d.severity != mgl::Severity::Error) continue;
        bool known = false;
        for (const auto& f : report.findings)
            known = known || (f.rule == d.code && f.location.line == d.location.line && f.location.column == d.location.column);
        for (const auto* a : added)
            known = known || (a->code == d.code && a->location.line == d.location.line && a->location.column == d.location.column);
        if (!known) added.push_back(&d);
    }
    Json findings = j["findings"];
    for (const auto* d : added) {
        // The list keeps its schema bound (kMaxLintFindings and lint's own "rest dropped" note); `errors` counts them all.
        if (findings.asArray().size() >= mgl::kMaxLintFindings + 1) break;
        Json e = Json::object();
        e["rule"] = Json(d->code);
        e["severity"] = Json(mgl::severityName(d->severity));
        e["line"] = Json(d->location.line);
        e["column"] = Json(d->location.column);
        e["path"] = Json(d->path);
        e["message"] = Json(d->message);
        e["hint"] = Json(d->hint);
        e["track"] = Json(std::string());
        e["section"] = Json(std::string());
        e["theme"] = Json(std::string());
        if (d->place && d->place->complete()) e["place"] = mgl::placeJson(*d->place);
        findings.push(std::move(e));
    }
    const auto checkErrors = static_cast<std::int64_t>(added.size());
    o.structured["ok"] = Json(j["ok"].asBool(false) && checkErrors == 0);
    o.structured["parseOk"] = Json(true);
    o.structured["errors"] = Json(j["errors"].asInt() + checkErrors);
    o.structured["warnings"] = j["warnings"];
    o.structured["findings"] = findings;
    o.structured["rulesSkipped"] = j["rulesSkipped"];
    if (!flags.empty()) o.structured["flags"] = mgl::songFlagsJson(flags);
    std::string text;
    for (const auto& f : report.findings) text += mgl::formatLintFinding(f) + "\n";
    for (const auto* d : added) text += "error " + d->code + ": " + d->message + "\n";
    for (const auto& f : flags) text += "flag " + f.code + ": " + f.message + "\n";
    text += "lint errors=" + std::to_string(report.errors() + added.size()) + " warnings=" + std::to_string(report.warnings());
    o.text = text;
    return o;
}

// MG-638: whole-mix register planner. The result proposes REGISTER bands as new plan text; nothing is applied.
Json registersInputSchema() {
    return Json::parse(R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{
        "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MGL plan as text or canonical JSON"},
        "seeds":{"type":"array","minItems":1,"maxItems":3,"items":{"type":"integer","minimum":0,"maximum":2147483647},
                 "description":"compile seeds used to measure collisions, default [1,2,3]"}}})").value();
}

Json registersOutputSchema() {
    return Json::parse(R"JSON({"type":"object","additionalProperties":false,
        "required":["ok","parseOk","errorCode","changed","chosen","seeds","before","after","tracks","candidates","overlapsBefore",
                    "overlapsAfter","proposedText","diagnostics","notes"],"properties":{
        "ok":{"type":"boolean"},"parseOk":{"type":"boolean"},"errorCode":{"type":"string"},
        "changed":{"type":"boolean","description":"true when a layout with strictly lower mean collisions is proposed"},
        "chosen":{"type":"string","description":"current, lanes, lanes_missing, octaves, lanes_octaves or lanes_under"},
        "seeds":{"type":"array","maxItems":3,"items":{"type":"integer"}},
        "before":{"type":"object","additionalProperties":false,"required":["rates","mean"],"properties":{
            "rates":{"type":"array","maxItems":3,"items":{"type":"number"}},"mean":{"type":"number"}}},
        "after":{"type":"object","additionalProperties":false,"required":["rates","mean"],"properties":{
            "rates":{"type":"array","maxItems":3,"items":{"type":"number"}},"mean":{"type":"number"}}},
        "tracks":{"type":"array","maxItems":256,"items":{"type":"object","additionalProperties":false,
            "required":["name","role","lane","current","observed","suggested","changed","fixed","fixedReason","sustained","reason"],
            "properties":{"name":{"type":"string"},"role":{"type":"string"},"lane":{"type":"string"},"current":{"type":"string"},
                "observed":{"type":"string"},"suggested":{"type":"string"},"changed":{"type":"boolean"},"fixed":{"type":"boolean"},
                "fixedReason":{"type":"string"},"sustained":{"type":"boolean"},"reason":{"type":"string"}}}},
        "candidates":{"type":"array","maxItems":5,"items":{"type":"object","additionalProperties":false,
            "required":["name","compiled","identicalToCurrent","mean","failure"],"properties":{"name":{"type":"string"},
                "compiled":{"type":"boolean"},"identicalToCurrent":{"type":"boolean"},"mean":{"type":"number"},"failure":{"type":"string"}}}},
        "overlapsBefore":{"type":"array","maxItems":64,"items":{"type":"object","additionalProperties":false,
            "required":["a","b","bandA","bandB","overlap","sections","collidingNotes","hint"],"properties":{
            "a":{"type":"string"},"b":{"type":"string"},"bandA":{"type":"string"},"bandB":{"type":"string"},
            "overlap":{"type":"integer","minimum":0},"sections":{"type":"array","maxItems":256,"items":{"type":"string"}},
            "collidingNotes":{"type":"integer","minimum":0},"hint":{"type":"string"}}}},
        "overlapsAfter":{"type":"array","maxItems":64,"items":{"type":"object","additionalProperties":false,
            "required":["a","b","bandA","bandB","overlap","sections","collidingNotes","hint"],"properties":{
            "a":{"type":"string"},"b":{"type":"string"},"bandA":{"type":"string"},"bandB":{"type":"string"},
            "overlap":{"type":"integer","minimum":0},"sections":{"type":"array","maxItems":256,"items":{"type":"string"}},
            "collidingNotes":{"type":"integer","minimum":0},"hint":{"type":"string"}}}},
        "sectionsBefore":{"type":"array","maxItems":16384,"items":{"type":"object","additionalProperties":false,
            "required":["section","pitchedNotes","collidingNotes","rate","pairs"],"properties":{
            "section":{"type":"string"},"pitchedNotes":{"type":"integer","minimum":0},"collidingNotes":{"type":"integer","minimum":0},
            "rate":{"type":"number"},"pairs":{"type":"array","maxItems":64,"items":{"type":"object","additionalProperties":false,
                "required":["a","b","notes"],"properties":{"a":{"type":"string"},"b":{"type":"string"},"notes":{"type":"integer","minimum":1}}}}}}},
        "sectionsAfter":{"type":"array","maxItems":16384,"items":{"type":"object","additionalProperties":false,
            "required":["section","pitchedNotes","collidingNotes","rate","pairs"],"properties":{
            "section":{"type":"string"},"pitchedNotes":{"type":"integer","minimum":0},"collidingNotes":{"type":"integer","minimum":0},
            "rate":{"type":"number"},"pairs":{"type":"array","maxItems":64,"items":{"type":"object","additionalProperties":false,
                "required":["a","b","notes"],"properties":{"a":{"type":"string"},"b":{"type":"string"},"notes":{"type":"integer","minimum":1}}}}}}},
        "outsideSectionsBefore":{"type":"integer","minimum":0},"outsideSectionsAfter":{"type":"integer","minimum":0},
        "proposedText":{"type":"string","description":"the plan with the proposed REGISTERs (the input's canonical text when unchanged)"},
        "diagnostics":{"type":"array","maxItems":101,"items":{"type":"object","additionalProperties":false,
            "required":["severity","code","message","path","line","column"],"properties":{
            "severity":{"type":"string","enum":["error","warning","note"]},"code":{"type":"string"},"message":{"type":"string"},
            "path":{"type":"string"},"line":{"type":"integer","minimum":0},"column":{"type":"integer","minimum":0}}}},
        "notes":{"type":"array","maxItems":16,"items":{"type":"string"}}}})JSON").value();
}

ToolOutcome runRegisters(const Json& args, ToolContext&) {
    mgl::RegisterPlanOptions opt;
    if (args["seeds"].isArray()) {
        opt.seeds.clear();
        for (const auto& s : args["seeds"].asArray()) opt.seeds.push_back(static_cast<std::uint64_t>(s.asInt()));
    }
    const std::string source = args["source"].asString();
    const auto plan = mgl::planRegistersFromSource(source, opt);
    ToolOutcome o;
    o.structured = mgl::registerPlanJson(plan);
    o.structured["parseOk"] = Json(plan.errorCode != "registers.parse");
    o.text = mgl::formatRegisterPlan(plan, "plan");
    return o;
}

ToolOutcome runFormat(const Json& args, ToolContext&) {
    const std::string source = args["source"].asString();
    if (auto refused = planSizeRefused(source)) return *refused;
    const bool json = args["form"].asString("text") == "json";
    auto r = mgl::formatSource(source, json ? mgl::OutputForm::Json : mgl::OutputForm::Text);
    ToolOutcome o;
    o.structured = Json::object();
    o.structured["ok"] = Json(r.ok());
    if (r.ok()) o.structured["text"] = Json(*r.text);
    if (!r.diagnostics.empty()) {  // MG-4024
        const auto parsed = mgl::parseAny(source);
        mgl::PlanPlaces(parsed.ok() ? &*parsed.document : nullptr, source).apply(r.diagnostics);
    }
    o.structured["diagnostics"] = diagnosticsJson(r.diagnostics);
    if (r.ok()) o.text = *r.text;
    return o;
}

// MG-670: plan.replay, the replay of `studio reproduce` over source text (contract
// specs/670-mg-670-plan-replay-and-reproduce-for-mgl-songs/contracts/replay.md).
Json replayInputSchema() {
    return Json::parse(R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{
        "source":{"type":"string","minLength":1,"maxLength":262144,"description":"the recorded MGL plan as text or canonical JSON"},
        "seed":{"type":"integer","minimum":0,"maximum":9007199254740991,"description":"the seed it was realised with, default 1"},
        "expect_sha256":{"type":"string","minLength":64,"maxLength":64,"pattern":"^[0-9a-fA-F]{64}$","description":"the recorded SMF sha256"}}})").value();
}

Json replayOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,
        "required":["ok","plan_sha256","seed","smf_sha256","tracks","outcome","diagnostics"],"properties":{
        "ok":{"type":"boolean","description":"true when the plan compiled"},"plan_sha256":{"type":"string"},
        "seed":{"type":"integer","minimum":0},"smf_sha256":{"type":"string","description":"empty when the plan did not compile"},
        "tracks":{"type":"array","maxItems":1024,"items":{"type":"object","additionalProperties":false,
            "required":["index","name","sha256","bytes"],"properties":{"index":{"type":"integer","minimum":0},"name":{"type":"string"},
            "sha256":{"type":"string"},"bytes":{"type":"integer","minimum":0}}}},
        "outcome":{"type":"string","enum":["reproduced","not_reproduced","not_compared"]}}})").value();
    s["properties"]["diagnostics"] = Json::parse(kDiagnosticsSchema).value();
    return s;
}

ToolOutcome runReplay(const Json& args, ToolContext&) {
    const std::uint64_t seed = args.contains("seed") ? static_cast<std::uint64_t>(args["seed"].asInt()) : 1u;
    const mgl::Replay r = mgl::replayPlan(args["source"].asString(), seed);
    ToolOutcome o;
    o.structured = Json::object();
    o.structured["ok"] = Json(r.ok());
    o.structured["plan_sha256"] = Json(r.planSha256);
    o.structured["seed"] = Json(seed);
    o.structured["smf_sha256"] = Json(r.smfSha256);
    JsonArray tracks;
    for (const auto& t : r.tracks) {
        Json e = Json::object();
        e["index"] = Json(static_cast<std::uint64_t>(t.index));
        e["name"] = Json(t.name);
        e["sha256"] = Json(t.sha256);
        e["bytes"] = Json(static_cast<std::uint64_t>(t.bytes));
        tracks.push_back(std::move(e));
    }
    o.structured["tracks"] = Json(std::move(tracks));
    std::string outcome = "not_compared";
    if (args.contains("expect_sha256")) {
        std::string h = args["expect_sha256"].asString();
        for (char& c : h)
            if (c >= 'A' && c <= 'F') c = static_cast<char>(c - 'A' + 'a');
        outcome = r.ok() && h == r.smfSha256 ? "reproduced" : "not_reproduced";
    }
    o.structured["outcome"] = Json(outcome);
    o.structured["diagnostics"] = diagnosticsJson(r.diagnostics);
    return o;
}

// MG-751: mgl.grammar, the MG-724 grammar bundle (no code) or the MG-735 registry entry of one code with `fixable`
// (contract specs/751-mg-751-agent-facing-mgl-studio-commands-and-grammar-bun/contracts/mgl-studio-cli.md).
ToolOutcome runGrammar(const Json& args, ToolContext&) {
    ToolOutcome o;
    o.structured = Json::object();
    if (!args.contains("code")) {
        o.structured["grammar"] = Json::parse(mgl::mglGrammarJsonText()).value();
        return o;
    }
    const std::string code = args["code"].asString();
    const Json reg = mgl::diagnosticRegistryJson();
    std::vector<std::string> names;
    for (const auto& e : reg["codes"].asArray()) {
        names.push_back(e["code"].asString());
        if (names.back() != code) continue;
        Json entry = e;
        const auto& fixed = mgl::fixedCodes();
        entry["fixable"] = Json(std::find(fixed.begin(), fixed.end(), code) != fixed.end());
        o.structured["entry"] = entry;
        return o;
    }
    const auto near = mgl::nearestName(code, names);
    return errorOutcome("mgl.grammar.unknown_code: '" + code + "' is not a registered diagnostic code" +
                            (near ? "; did you mean " + *near + "?" : std::string()),
                        "/code");
}

// MG-3593 (design v2 F1): chart.check returns chart::checkJson, the same object as `studio chart check`.
Json chartCheckOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["schema","rules","timing","dialect","accepted","counts","range","findings","findings_total","summary"],"properties":{
        "schema":{"type":"string","enum":["mg.chart.check/1"]},
        "rules":{"type":"string","description":"check rules version (codes and severities)"},
        "timing":{"type":"string","description":"expansion timing rules version"},
        "dialect":{"type":"string","enum":["industrial","funk"]},
        "dialect_version":{"type":"integer","enum":[2,3],"description":"present for a version-2 or version-3 chart (CHART 2 or CHART 3 line)"},
        "accepted":{"type":"boolean","description":"true when there is no error finding"},
        "counts":{"type":"object","additionalProperties":false,"required":["error","warning","note"],"properties":{
            "error":{"type":"integer","minimum":0},"warning":{"type":"integer","minimum":0},"note":{"type":"integer","minimum":0}}},
        "range":{"type":"string","enum":["assessed","partial","unassessed"],"description":"lane range check; unassessed without a lane manifest"},
        "lane_manifest":{"type":"object","additionalProperties":false,"properties":{"version":{"type":"string"},"kit_revision":{"type":"string"}}},
        "findings":{"type":"array","maxItems":500,"items":{"type":"object","additionalProperties":false,
            "required":["code","severity","phase","line","col","end_col","message","excerpt"],"properties":{
            "code":{"type":"string"},"severity":{"type":"string","enum":["error","warning","note"]},
            "phase":{"type":"string","enum":["read","expand","check"]},
            "line":{"type":"integer","minimum":0,"description":"from 1; 0 at song level"},
            "col":{"type":"integer","minimum":0},"end_col":{"type":"integer","minimum":0},
            "message":{"type":"string"},"excerpt":{"type":"string"}}}},
        "findings_total":{"type":"integer","minimum":0},
        "summary":{"type":"object","additionalProperties":false,"required":["patterns","sections","bars","lanes_used","finished"],"properties":{
            "patterns":{"type":"integer","minimum":0},"sections":{"type":"integer","minimum":0},"bars":{"type":"integer","minimum":0},
            "lanes_used":{"type":"array","items":{"type":"string"}},"finished":{"type":"boolean"},
            "sections_with_chords":{"type":"integer","minimum":0,"description":"version 2: sections with a CHORDS line"},
            "chord_fit_observed":{"type":"integer","minimum":0,"description":"version 2: section and bass-lane chord-fit notes"}}}}})js").value();
}

ToolOutcome runChartCheck(const Json& args, ToolContext&) {
    const auto dialect = chart::dialectFromName(args["dialect"].asString());
    if (!dialect) return errorOutcome("chart.check.dialect: the dialect is industrial or funk", "/dialect");
    chart::CheckOptions opt;
    std::optional<chart::LaneManifest> manifest;
    if (args.contains("lanes")) {  // the lane hook: references follow MG-3591's id:<n> rule (support::laneRefSchema)
        Json m = Json::object();
        m["lanes"] = args["lanes"];
        m["kit_revision"] = args["kit_revision"].asString();
        if (args.contains("version")) m["version"] = args["version"];  // the same manifest gives the same result as studio
        auto parsed = chart::laneManifestFromJson(m);
        if (!parsed.ok()) return errorOutcome(parsed.error().code + ": " + parsed.error().message, "/lanes");
        manifest = std::move(parsed).take();
        opt.lanes = &*manifest;
    }
    ToolOutcome o;
    o.structured = chart::checkJson(chart::checkChart(args["source"].asString(), *dialect, opt));
    return o;
}

// MG-3607: chart.identity_check returns chart::checkIdentity of two chart texts, the same object as
// `midigenesis chart check --identity` for the same chart files. MIDI inputs are CLI only: MCP tools read no files.
Json chartIdentityInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,"required":["parent","candidate","dialect","anchors"],"properties":{
        "parent":{"type":"string","minLength":1,"maxLength":262144,"description":"the parent MG Chart text"},
        "candidate":{"type":"string","minLength":1,"maxLength":262144,"description":"the edited MG Chart text"},
        "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"the chart dialect"},
        "anchors":{"type":"object","additionalProperties":false,"required":["schema","phrases"],
            "description":"the anchors object, as in an anchors file (schema mg.chart.identity-anchors/1)","properties":{
            "schema":{"type":"string","enum":["mg.chart.identity-anchors/1"],"maxLength":64},
            "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10},
            "lead":{"type":"string","minLength":1,"maxLength":128,"description":"the lead lane (lane code or exact track name)"},
            "riffs":{"type":"array","maxItems":256,"description":"backing riffs and their repeats; required with backing_repitch","items":{"type":"object","additionalProperties":false,"required":["id","lane","occurrences"],"properties":{
                "id":{"type":"string","minLength":1,"maxLength":128},
                "lane":{"type":"string","minLength":1,"maxLength":128},
                "occurrences":{"type":"array","minItems":1,"maxItems":512,"items":{"type":"object","additionalProperties":false,"required":["start","end"],"properties":{
                    "start":{"type":"integer","minimum":0,"maximum":2147483647},
                    "end":{"type":"integer","minimum":1,"maximum":2147483647}}}}}}},
            "onset_nudge":{"type":"boolean","description":"onsets outside hook and answer phrases may move up to 15.0 ms within their beat slot"},
            "backing_repitch":{"type":"boolean","description":"backing notes may move a half step when the new pitch is in the scale and a chord tone"},
            "harmony":{"type":"object","additionalProperties":false,"required":["scale","chords"],"properties":{
                "scale":{"type":"array","minItems":1,"maxItems":12,"items":{"type":"integer","minimum":0,"maximum":11},"description":"pitch classes, C = 0"},
                "chords":{"type":"array","maxItems":4096,"items":{"type":"object","additionalProperties":false,"required":["start","end","tones"],"properties":{
                    "name":{"type":"string","maxLength":64},
                    "start":{"type":"integer","minimum":0,"maximum":2147483647},
                    "end":{"type":"integer","minimum":1,"maximum":2147483647},
                    "tones":{"type":"array","minItems":1,"maxItems":12,"items":{"type":"integer","minimum":0,"maximum":11}}}}}}},
            "required":{"type":"array","maxItems":16,"description":"checks that decide the verdict (default all seven); an unknown name is judged unknown",
                "items":{"type":"string","minLength":1,"maxLength":64}},
            "phrases":{"type":"array","maxItems":256,"items":{"type":"object","additionalProperties":false,"required":["id","lane","start","end"],"properties":{
                "id":{"type":"string","minLength":1,"maxLength":128},
                "lane":{"type":"string","minLength":1,"maxLength":128,"description":"lane code or exact track name"},
                "start":{"type":"integer","minimum":0,"maximum":2147483647},
                "end":{"type":"integer","minimum":1,"maximum":2147483647,"description":"exclusive end tick"},
                "fields":{"type":"array","maxItems":2,"items":{"type":"string","enum":["pitch","velocity"],"maxLength":8}},
                "link":{"type":"string","minLength":1,"maxLength":128,"description":"a group of returns judged together"},
                "role":{"type":"string","enum":["hook","answer","quote","doubling"],"maxLength":8,"description":"keeps its exact interval sequence and doublings"},
                "doubles":{"type":"string","minLength":1,"maxLength":128,"description":"role doubling: the lane this layer doubles"},
                "anchors":{"type":"array","maxItems":64,"items":{"type":"object","additionalProperties":false,"required":["kind","tick"],"properties":{
                    "kind":{"type":"string","minLength":1,"maxLength":32,"description":"motif_head, entry, exit, unison, kick_bass or handoff; another kind is judged unknown"},
                    "lane":{"type":"string","minLength":1,"maxLength":128},
                    "tick":{"type":"integer","minimum":0,"maximum":2147483647},
                    "pitch":{"type":"integer","minimum":0,"maximum":127},
                    "with_lane":{"type":"string","minLength":1,"maxLength":128},
                    "with_tick":{"type":"integer","minimum":0,"maximum":2147483647},
                    "with_pitch":{"type":"integer","minimum":0,"maximum":127}}}}}}}}}}})js").value();
}

Json chartIdentityOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["schema","rules","timing","status","first_failure","checks","lanes","phrases","links","riffs","report_only","denominators","unknown","parent","candidate","anchors_sha256","text"],"properties":{
        "schema":{"type":"string","enum":["mg.chart.identity/1"]},
        "rules":{"type":"string","description":"identity rules version"},
        "timing":{"type":"string","description":"expansion timing rules version"},
        "status":{"type":"string","enum":["pass","fail","unknown"],"description":"unknown blocks the candidate like fail"},
        "first_failure":{"type":"object","description":"empty when nothing blocks; else check, lane, phrase, absolute tick, kind, before and after"},
        "checks":{"type":"array","items":{"type":"object"}},
        "lanes":{"type":"array","items":{"type":"object"}},
        "phrases":{"type":"array","items":{"type":"object"}},
        "links":{"type":"array","items":{"type":"object"}},
        "riffs":{"type":"array","items":{"type":"object"},"description":"backing riff checks (decision 127)"},
        "report_only":{"type":"object","description":"owner decision 128: hook, riff, timing and other non-blocking findings"},
        "denominators":{"type":"object","description":"the scored metric set on both sides"},
        "unknown":{"type":"array","items":{"type":"string"}},
        "parent":{"type":"object"},"candidate":{"type":"object"},
        "anchors_sha256":{"type":"string"},
        "text":{"type":"string","description":"the text summary the CLI prints"}}})js").value();
}

ToolOutcome runChartIdentity(const Json& args, ToolContext&) {
    const auto dialect = chart::dialectFromName(args["dialect"].asString());
    if (!dialect) return errorOutcome("chart.identity.dialect: the dialect is industrial or funk", "/dialect");
    auto anchors = chart::identityAnchorsFromJson(args["anchors"]);
    if (!anchors.ok()) return errorOutcome(anchors.error().code + ": " + anchors.error().message, "/anchors");
    if (anchors.value().dialect && *anchors.value().dialect != *dialect)
        return errorOutcome("chart.identity.dialect: the anchors' dialect differs from dialect", "/anchors/dialect");
    chart::IdentityInput in[2];
    const char* keys[2] = {"parent", "candidate"};
    for (int i = 0; i < 2; ++i) {
        const std::string text = args[keys[i]].asString();
        auto smf = chart::identityMidiOfChart(text, *dialect, &in[i].warnings);
        if (!smf.ok()) return errorOutcome(smf.error().code + ": " + smf.error().message, std::string("/") + keys[i]);
        in[i].kind = "chart";
        in[i].sourceSha256 = sha256Hex(text);
        in[i].smf = std::move(smf).take();
    }
    ToolOutcome o;
    o.structured = chart::checkIdentity(in[0], in[1], anchors.value(), dialect);
    return o;
}

Json chartCheckInputSchema() {
    Json s = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["source","dialect"],"properties":{
        "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MG Chart text"},
        "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"the chart dialect"},
        "kit_revision":{"type":"string","minLength":1,"maxLength":128,"description":"the kit the lane capabilities come from"},
        "version":{"type":"string","minLength":1,"maxLength":64,"description":"the lane manifest version, as in a studio manifest file"},
        "lanes":{"type":"array","maxItems":32,"description":"optional lane capabilities; without them the range is unassessed",
            "items":{"type":"object","additionalProperties":false,"required":["lane"],"properties":{
            "low":{"type":"integer","minimum":0,"maximum":127,"description":"lowest playable MIDI pitch"},
            "high":{"type":"integer","minimum":0,"maximum":127,"description":"highest playable MIDI pitch"},
            "articulations":{"type":"array","maxItems":6,"items":{"type":"string","enum":["main","mute","open","large","small","far"],"maxLength":5},
                "description":"the chart voices the kit plays on this lane"}}}}}})js").value();
    s["properties"]["lanes"]["items"]["properties"]["lane"] = support::laneRefSchema("the chart lane code or track name");
    return s;
}

// MG-3594 (design v2 F5): chart.format_preview returns chart::toJson of chart::previewFormat, the same object as
// `studio chart format`. Inline text with its dialect, or the opaque id of the bound song workspace, whose main head
// keeps a chart source and dialect (MG-3573); never a path. Read only: nothing is written.
ToolOutcome runChartFormatPreview(const Json& args, ToolContext& ctx) {
    const bool inline_ = args.contains("text"), project = args.contains("project_id");
    if (inline_ == project) return errorOutcome("chart.format.input: give exactly one of text (with dialect) or project_id", "");
    std::string text;
    std::optional<chart::Dialect> dialect;
    if (inline_) {
        if (!args.contains("dialect")) return errorOutcome("chart.format.input: text needs its dialect", "/dialect");
        dialect = chart::dialectFromName(args["dialect"].asString());
        if (!dialect) return errorOutcome("chart.format.input: the dialect is industrial or funk", "/dialect");
        text = args["text"].asString();
    } else {
        if (args.contains("dialect")) return errorOutcome("chart.format.input: a project gives its own dialect", "/dialect");
        if (!ctx.songWorkspace) return errorOutcome("mcp.song.unavailable: no song workspace is bound to this server", "/project_id");
        auto snap = ctx.songWorkspace->snapshot("main");
        if (!snap.ok()) return errorOutcome(snap.error().code + ": " + snap.error().message, "/project_id");
        if (snap.value().workspace.str() != args["project_id"].asString())
            return errorOutcome("chart.format.unknown_project: unknown project id; read it with song.info", "/project_id");
        const auto& score = snap.value().envelope.score;
        auto src = ws::chartproj::chartSourceOf(score);
        if (!src.ok()) return errorOutcome(src.error().code + ": " + src.error().message, "/project_id");
        const auto d = score.metadata.find(ws::chartproj::kDialectKey);
        if (d != score.metadata.end()) dialect = chart::dialectFromName(d->second);
        if (!dialect) return errorOutcome("chart.project.no_source: the version names no chart dialect", "/project_id");
        text = std::move(src).take();
    }
    auto preview = chart::previewFormat(text, *dialect);
    if (!preview.ok()) return errorOutcome(preview.error().code + ": " + preview.error().message, "");
    ToolOutcome o;
    o.structured = chart::toJson(preview.value());
    return o;
}

Json chartFormatInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,"properties":{
        "text":{"type":"string","minLength":0,"maxLength":262144,"description":"MG Chart text (give dialect with it)"},
        "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"the chart dialect of text"},
        "project_id":{"type":"string","minLength":1,"maxLength":128,"description":"the bound song workspace id (song.info); its main head keeps the chart source and dialect"}}})js").value();
}

Json chartFormatOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["schema","rules","dialect","verdict","source_sha256","formatted_sha256","changes","diff","diagnostics","refusals"],"properties":{
        "schema":{"type":"string","enum":["mg.chart.format/1"]},
        "rules":{"type":"string","description":"format rules version"},
        "dialect":{"type":"string","enum":["industrial","funk"]},
        "verdict":{"type":"string","enum":["identical","refused"],"description":"identical: the formatted text expands to the same score"},
        "source_sha256":{"type":"string"},"formatted_sha256":{"type":"string"},
        "changes":{"type":"array","items":{"type":"object","additionalProperties":false,
            "required":["line","col","end_col","kind","rule","old","new"],"properties":{
            "line":{"type":"integer","minimum":1},"col":{"type":"integer","minimum":1},"end_col":{"type":"integer","minimum":1},
            "kind":{"type":"string","enum":["normalisation","variant","kept","proposal"]},
            "rule":{"type":"string"},"old":{"type":"string"},"new":{"type":"string"},
            "reason":{"type":"string","enum":["mark_ignored_by_builder","expansion_changed"]},"effect":{"type":"string"}}}},
        "diff":{"type":"string","description":"unified diff source -> formatted; empty when equal"},
        "diagnostics":{"type":"array","items":{"type":"object","description":"chart.check findings of the source"}},
        "refusals":{"type":"array","items":{"type":"string"}}}})js").value();
}

// MG-3595 (design v2 F8 minimum): chart.from_score returns ws::chartproj::refreshJson of the bound song workspace's
// main head, the same object as `studio chart from-score`. Read only; the project is the bound workspace id only.
ToolOutcome runChartFromScore(const Json& args, ToolContext& ctx) {
    if (!args.contains("project_id") || !args["project_id"].isString()) return errorOutcome("chart.from_score.input: give project_id", "/project_id");
    if (!ctx.songWorkspace) return errorOutcome("mcp.song.unavailable: no song workspace is bound to this server", "/project_id");
    auto snap = ctx.songWorkspace->snapshot("main");
    if (!snap.ok()) return errorOutcome(snap.error().code + ": " + snap.error().message, "/project_id");
    if (snap.value().workspace.str() != args["project_id"].asString())
        return errorOutcome("chart.from_score.unknown_project: unknown project id; read it with song.info", "/project_id");
    auto r = ws::chartproj::refreshFromScore(snap.value().envelope.score, snap.value().revision.id.str());
    if (!r.ok()) return errorOutcome(r.error().code + ": " + r.error().message, "");
    ToolOutcome o;
    o.structured = ws::chartproj::refreshJson(r.value());
    return o;
}

Json chartFromScoreInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,"required":["project_id"],"properties":{
        "project_id":{"type":"string","minLength":1,"maxLength":128,"description":"the bound song workspace id (song.info); its main head is refreshed"}}})js").value();
}

Json chartFromScoreOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["schema","verdict","dialect","timing","writer","source_sha256","text","reproduces","refusals","diagnostics","locks","other_changes","counts"],"properties":{
        "schema":{"type":"string","enum":["mg.chart.refresh/1"]},
        "verdict":{"type":"string","enum":["unchanged","delta","refused"],"description":"unchanged: the score is the chart's expansion; delta: the chart plus an exact event delta; refused: see refusals and mismatch"},
        "revision":{"type":"string","description":"the version read (omitted when none)"},"dialect":{"type":"string"},"timing":{"type":"string"},"writer":{"type":"string"},
        "source_sha256":{"type":"string"},
        "text":{"type":"string","description":"the kept MG Chart source, byte for byte"},
        "delta":{"type":"object","description":"present only when verdict is delta; mg.chart.delta/1: source_sha256, timing, notes (kind insert, delete or replace; lane, lane_name, id, old, new; trace and fan_out for delete and replace) and controls (kind, lane, lane_name, at, old, new)"},
        "reproduces":{"type":"boolean","description":"the delta applied to the chart's expansion gives the current score"},
        "refusals":{"type":"array","items":{"type":"object","properties":{"code":{"type":"string"},"message":{"type":"string"}}}},
        "mismatch":{"type":"string","description":"the first difference a delta cannot carry (refused only)"},
        "diagnostics":{"type":"array","items":{"type":"object","description":"chart.check findings of the source"}},
        "locks":{"type":"object","description":"locked_lanes, locked_notes and changed lock flags (reported, never refused)"},
        "other_changes":{"type":"array","items":{"type":"string"}},
        "counts":{"type":"object","description":"base_notes, current_notes, traced, trace_collisions"}}})js").value();
}

// MG-3596 (design v2 F3): chart.patch stages one PAT or SECTION block patch of the bound song's kept MG Chart source
// (main branch) as a kept candidate with source ai_verb; never applies, never a path. The same object as `studio chart
// patch` (mg.chart.patch/1).
ToolOutcome runChartPatch(const Json& args, ToolContext& ctx) {
    if (!ctx.songWorkspace) return errorOutcome("mcp.song.unavailable: no song workspace is bound to this server", "/project_id");
    auto snap = ctx.songWorkspace->snapshot("main");
    if (!snap.ok()) return errorOutcome(snap.error().code + ": " + snap.error().message, "/project_id");
    if (snap.value().workspace.str() != args["project_id"].asString())
        return errorOutcome("chart.patch.unknown_project: unknown project id; read it with song.info", "/project_id");
    Json req = args;
    req.mutObject().erase("project_id");
    auto patch = orch::chartpatch::patchFromJson(req);
    if (!patch.ok()) return errorOutcome(patch.error().code + ": " + patch.error().message, "");
    auto flow = orch::CandidateFlow::open(*ctx.songWorkspace, "main");
    if (!flow.ok()) return errorOutcome(flow.error().code + ": " + flow.error().message, "");
    auto f = std::move(flow).take();
    ToolOutcome o;
    o.structured = orch::chartpatch::toJson(orch::chartpatch::stagePatch(*ctx.songWorkspace, f, patch.value(), orch::CandidateSource::AiVerb));
    return o;
}

Json chartPatchInputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["project_id","base_revision","source_sha256","block","old_block_sha256","new_block","scope","fields"],"properties":{
        "project_id":{"type":"string","minLength":1,"maxLength":128,"description":"the bound song workspace id (song.info); the patch is staged on its main branch"},
        "base_revision":{"type":"string","minLength":1,"maxLength":128,"description":"the head revision the patch was made on"},
        "source_sha256":{"type":"string","minLength":64,"maxLength":64,"description":"SHA-256 of the kept chart source"},
        "block":{"type":"object","additionalProperties":false,"required":["kind","name"],"properties":{
            "kind":{"type":"string","enum":["PAT","SECTION"],"maxLength":7},"name":{"type":"string","minLength":1,"maxLength":200}}},
        "old_block_sha256":{"type":"string","minLength":64,"maxLength":64,"description":"SHA-256 of the block as it is"},
        "new_block":{"type":"string","minLength":1,"maxLength":65536,"description":"the whole new block, its PAT or SECTION line included"},
        "scope":{"type":"object","additionalProperties":false,"required":["lanes","begin","end"],"properties":{
            "lanes":{"type":"array","minItems":1,"maxItems":64,"items":{"type":"integer","minimum":1,"maximum":2147483647},"description":"stable lane (track) ids"},
            "begin":{"type":"integer","minimum":0,"maximum":2147483646},"end":{"type":"integer","minimum":1,"maximum":2147483647,"description":"half-open tick range [begin, end)"},
            "placement":{"type":"string","minLength":1,"maxLength":64,"description":"a pattern use s<i>.l<j>.p<k>, with iteration"},
            "iteration":{"type":"integer","minimum":0,"maximum":100000,"description":"the pass of the placement, from 0"}}},
        "fields":{"type":"array","minItems":1,"maxItems":7,"items":{"type":"string","enum":["pitch","start","length","velocity","articulation","notes","controls"],"maxLength":12}}}})js").value();
}

Json chartPatchOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
        "required":["schema","verdict","refusals","candidate","block","scope","check","changes","preview"],"properties":{
        "schema":{"type":"string","enum":["mg.chart.patch/1"]},
        "verdict":{"type":"string","enum":["staged","refused"],"description":"staged: one kept candidate for the person to apply"},
        "refusals":{"type":"array","items":{"type":"object","additionalProperties":false,"required":["code","message"],"properties":{
            "code":{"type":"string"},"message":{"type":"string"}}}},
        "candidate":{"type":"string","description":"the kept candidate id; empty when refused"},
        "block":{"type":"array","items":{"type":"object"}},
        "scope":{"type":"object"},"check":{"type":"object"},"changes":{"type":"object"},"preview":{"type":"object"}}})js").value();
}

}  // namespace

void registerMglTools(ToolRegistry& r) {
    static_assert(core::kMaxPlanBytes == 262144 && kMaxSourceChars == 262144, "keep in sync with the descriptions and the lint schema");
    ToolSpec v;
    v.name = "mgl.validate";
    v.title = "Validate an MGL plan";
    v.description = "Loads MGL text or canonical JSON and runs the same checks as `midigenesis mgl validate`: semantic validation "
                    "(names, references, engines, keys, chords, ranges) and the generator-free compile stages (timeline, "
                    "arrangement and channel budget, harmony, themes, compile warnings). ok is false exactly when the CLI "
                    "would exit non-zero. Returns typed diagnostics with fix hints, and flags for a valid plan whose song would be empty or nearly so; reads no files and changes nothing. "
                    "Plans over 262144 bytes (256 KiB) are refused with mgl.plan_too_large, as on the command line.";
    v.inputSchema = sourceInputSchema(false, kMaxPlanSchemaChars);
    v.outputSchema = validateOutputSchema();
    v.capabilities = {"mgl.read"};
    v.sideEffect = SideEffect::ReadOnly;
    v.handler = runValidate;
    addBuiltin(r, std::move(v));

    ToolSpec l;  // MG-619
    l.name = "mgl.lint";
    l.title = "Lint an MGL plan before compiling";
    l.description = "Checks an MGL plan (text or JSON) before compiling: role gate ranges and engine register minimums against "
                    "REGISTERs, one sustained harmony part per band per section, theme length against the harmony loop and the "
                    "section, bar sums and bar-line crossings, theme strong beats against the plan's chords, duplicate names and "
                    "the MIDI channel budget. Every finding has a rule id, severity, line and fix hint; reads no files and "
                    "changes nothing.";
    l.inputSchema = sourceInputSchema(false, kMaxSourceChars);
    l.outputSchema = lintOutputSchema();
    l.capabilities = {"mgl.read"};
    l.sideEffect = SideEffect::ReadOnly;
    l.handler = runLint;
    addBuiltin(r, std::move(l));

    ToolSpec g;  // MG-638
    g.name = "mgl.registers";
    g.title = "Plan whole-mix registers for an MGL plan";
    g.description = "Suggests a REGISTER band per pitched engine track from a whole-mix layout (bass low, harmony in the middle, "
                    "melody above, a high layer above the melody; one sustained harmony part per band), flags overlapping parts "
                    "that play together, and measures register collisions by compiling the plan and each candidate layout over "
                    "fixed seeds. A changed layout is proposed only when its mean collision rate is strictly lower. Returns the "
                    "proposed plan as text; reads no files and changes nothing.";
    g.inputSchema = registersInputSchema();
    g.outputSchema = registersOutputSchema();
    g.capabilities = {"mgl.read"};
    g.sideEffect = SideEffect::ReadOnly;
    g.handler = runRegisters;
    addBuiltin(r, std::move(g));

    ToolSpec f;
    f.name = "mgl.format";
    f.title = "Format an MGL plan canonically";
    f.description = "Prints an MGL plan (text or JSON) in its canonical text or canonical JSON form. Comments are dropped and "
                    "reported; reads no files and changes nothing. Plans over 262144 bytes (256 KiB) are refused with "
                    "mgl.plan_too_large, as on the command line.";
    f.inputSchema = sourceInputSchema(true, kMaxPlanSchemaChars);
    f.outputSchema = formatOutputSchema();
    f.capabilities = {"mgl.read"};
    f.sideEffect = SideEffect::ReadOnly;
    f.handler = runFormat;
    addBuiltin(r, std::move(f));

    ToolSpec p;  // MG-670
    p.name = "plan.replay";
    p.title = "Replay a recorded MGL plan";
    p.description = "Re-realises an MGL plan (text or JSON) with the seed it was recorded with, through the same compile and SMF "
                    "export as `midigenesis mgl compile --out`, and returns the SMF sha256 and one sha256 per SMF track. With "
                    "expect_sha256 the outcome is reproduced or not_reproduced, otherwise not_compared. Reads no files and changes "
                    "nothing.";
    p.inputSchema = replayInputSchema();
    p.outputSchema = replayOutputSchema();
    p.capabilities = {"mgl.read"};
    p.sideEffect = SideEffect::ReadOnly;
    p.handler = runReplay;
    addBuiltin(r, std::move(p));

    ToolSpec gr;  // MG-751
    gr.name = "mgl.grammar";
    gr.title = "MGL grammar and diagnostic codes";
    gr.description = "Without code returns the MGL 1 grammar as JSON (the committed docs/mgl/grammar/mgl-1.grammar.json). With a "
                     "diagnostic code returns that code's registry entry (stage, severity, template, hint, rule, example) and "
                     "whether a machine-applicable fix is offered for it. An unknown code is an error naming the nearest code. "
                     "Reads no files and changes nothing.";
    gr.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"properties":{
        "code":{"type":"string","minLength":1,"maxLength":128,"description":"a diagnostic code such as mgl.sem.unknown_engine"}}})js").value();
    gr.outputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"properties":{
        "grammar":{"type":"object","description":"the grammar JSON (mg.mgl.grammar schema)"},
        "entry":{"type":"object","description":"the registry entry of the code, with fixable"}}})js").value();
    gr.capabilities = {"mgl.read"};
    gr.sideEffect = SideEffect::ReadOnly;
    gr.handler = runGrammar;
    addBuiltin(r, std::move(gr));

    ToolSpec ch;  // MG-3593 (design v2 F1)
    ch.name = "chart.check";
    ch.title = "Check MG Chart text";
    ch.description = "Reads MG Chart text of one dialect (industrial or funk) and expands it with the builders' timing rules, then "
                     "returns every located problem with a stable code, severity (error, warning, note), phase (read, expand, "
                     "check), line and column span, plus counts, a short summary and accepted (no error). Lane range is "
                     "unassessed unless lane capabilities are given (lane code, track name or id:<n>). The same result as `studio chart check`; reads no files and "
                     "changes nothing.";
    ch.inputSchema = chartCheckInputSchema();
    ch.outputSchema = chartCheckOutputSchema();
    ch.capabilities = {"mgl.read"};
    ch.sideEffect = SideEffect::ReadOnly;
    ch.handler = runChartCheck;
    addBuiltin(r, std::move(ch));

    ToolSpec ident;  // MG-3607 (owner decision 108, rule 8C)
    ident.name = "chart.identity_check";
    ident.title = "Prove a chart edit keeps its parent's identity";
    ident.description = "Compares an edited MG Chart text with its parent through their exported MIDI and an anchors object "
                        "(mg.chart.identity-anchors/1): per lane and per phrase attack counts and one-to-one identity, onsets "
                        "and releases unchanged, the named anchors (motif heads, entries, exits, unisons, kick-bass, handoff) "
                        "kept, only authorised fields changed inside declared phrases and nothing outside them. Returns pass, "
                        "fail (naming the first changed protected event by lane, absolute tick, before and after) or unknown, "
                        "which blocks like fail. The same object as `midigenesis chart check --identity`; reads no files and "
                        "changes nothing.";
    ident.inputSchema = chartIdentityInputSchema();
    ident.outputSchema = chartIdentityOutputSchema();
    ident.capabilities = {"mgl.read"};
    ident.sideEffect = SideEffect::ReadOnly;
    ident.handler = runChartIdentity;
    addBuiltin(r, std::move(ident));

    ToolSpec fp;  // MG-3594 (design v2 F5)
    fp.name = "chart.format_preview";
    fp.title = "Preview the canonical form of MG Chart text";
    fp.description = "Lists, as a diff only, how MG Chart text of one dialect would look in its canonical form: the funk "
                     "builder's lenient readings as named variants (bracketed N chords, a mark after an M length, O in a drum "
                     "row kept) and whitespace normalisations, each with its line and byte span. The formatted text is proved to "
                     "expand to the same score; a change that would alter the music is a proposal and is never applied. Takes "
                     "text with its dialect, or project_id (the bound song workspace, song.info). The same result, byte for byte, as "
                     "`studio chart format` and the core for text up to the 262,144-byte input cap (longer text is refused here); "
                     "reads no files and changes nothing.";
    fp.inputSchema = chartFormatInputSchema();
    fp.outputSchema = chartFormatOutputSchema();
    fp.capabilities = {"mgl.read"};
    fp.sideEffect = SideEffect::ReadOnly;
    fp.handler = runChartFormatPreview;
    addBuiltin(r, std::move(fp));
    ToolSpec inspect;
    inspect.name = "chart.analyze";
    inspect.title = "Analyze MG Chart text";
    inspect.description = "Reports score observations, lead lanes, sections and a named weighted composite. "
                          "Optional references are supplied inline. No file access or edits. Unknown values are explicit.";
    inspect.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["source","dialect","weights"],
      "properties":{"source":{"type":"string","minLength":1,"maxLength":262144,"description":"MG Chart text"},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"chart dialect"},
      "weights":{"type":"string","minLength":1,"maxLength":128,"description":"explicit composite profile"},
      "lead_lane":{"type":"string","minLength":1,"maxLength":32,"description":"use this sounding pitched lane alone for melody metrics, e.g. EP"},
      "loop_bars":{"type":"integer","minimum":1,"maximum":4096,"description":"declared harmony loop in bars"},
      "original":{"type":"string","minLength":1,"maxLength":262144,"description":"original (O) MG Chart text, same dialect; adds the CHART v2 candidate beside v1"},
      "references":{"type":"array","maxItems":8,"description":"chosen comparison charts",
      "items":{"type":"object","additionalProperties":false,"required":["id","source","dialect","provenance"],"properties":{
      "id":{"type":"string","minLength":1,"maxLength":80},"source":{"type":"string","minLength":1,"maxLength":262144},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10},
      "provenance":{"type":"string","minLength":1,"maxLength":128,"description":"original or approved: with a reason"}}}}}})js").value();
    inspect.outputSchema = chart::analysisOutputSchema();
    inspect.capabilities = {"mgl.read"};
    inspect.sideEffect = SideEffect::ReadOnly;
    inspect.handler = [](const Json& args, ToolContext&) {
        const auto dialect = chart::dialectFromName(args["dialect"].asString());
        if (!dialect) return errorOutcome("chart.analysis.dialect: unknown dialect", "/dialect");
        auto result = chart::analyzeChart(args["source"].asString(), *dialect, args);
        if (!result.ok()) return errorOutcome(result.error().code + ": " + result.error().message, "/");
        ToolOutcome out;
        out.structured = std::move(result).take();
        return out;
    };
    addBuiltin(r, std::move(inspect));

    ToolSpec headroom;  // MG-3642
    headroom.name = "chart.headroom";
    headroom.title = "Per-title headroom under the current guards";
    headroom.description = "For one title (original O, the current chart, an optional parent and witness charts with their accept.py "
                           "verdicts, all inline) reports per weighted CHART v1 term the current value, the best value of one passing "
                           "witness and the points still needed for 90; the lanes, lane pairs and bars where the missing points sit; "
                           "twelve guards per witness with their numbers (RG7, HD1, pcset30, bass_line, legato, held_ratio, E1 slack, "
                           "silent_140, length_141, terms_equal_O, stamp, acceptance) and its first unresolved guard; conditional "
                           "ceilings; and passing_witness, no_passing_witness or no_witness (heuristic, never retires an id; no proven "
                           "bound). Triage only: F19 decides credit. The same result as `studio chart headroom`. Read only: no file "
                           "access, nothing is changed or rescored.";
    headroom.inputSchema = chart::headroomInputSchema();
    headroom.outputSchema = chart::headroomOutputSchema();
    headroom.capabilities = {"mgl.read"};
    headroom.sideEffect = SideEffect::ReadOnly;
    headroom.handler = [](const Json& args, ToolContext&) {
        auto result = chart::headroomReport(args);
        if (!result.ok()) return errorOutcome(result.error().code + ": " + result.error().message, "/");
        ToolOutcome out;
        out.structured = std::move(result).take();
        return out;
    };
    addBuiltin(r, std::move(headroom));

    ToolSpec writer;
    writer.name = "chart.write";
    writer.title = "Serialize notes as MG Chart source";
    writer.description = "Return a new chart (bars required) or a proposed replacement of one section lane "
                         "(source, source_sha256 and 1-based section required). Pass notes in generator.run format, "
                         "relative to the section at 480 PPQ. On an intact extraction, request transpose, transpose_degrees or pitch_range. No file or project is changed.";
    writer.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["dialect","lane","notes"],
      "properties":{"dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10},
      "lane":{"type":"string","minLength":1,"maxLength":32},"section":{"type":"integer","minimum":1},
      "bars":{"type":"integer","minimum":1,"maximum":200},"tempo":{"type":"integer","minimum":20,"maximum":400},
      "source":{"type":"string","minLength":1,"maxLength":262144},"source_sha256":{"type":"string","minLength":64,"maxLength":64},
      "scope_sha256":{"type":"string","minLength":64,"maxLength":64},
      "transpose":{"type":"integer","minimum":-48,"maximum":48,"description":"Semitone shift"},
      "transpose_degrees":{"type":"integer","minimum":-21,"maximum":21,"description":"Scale steps in the declared key"},
      "pitch_range":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":127},
        "description":"Low and high MIDI pitches for octave folding"},
      "note_indices":{"type":"array","minItems":1,"maxItems":4096,"items":{"type":"integer","minimum":1,"maximum":4096},
        "description":"1-based editable note positions in the extraction. Omit for all editable notes."},
      "boundary_policy":{"type":"string","enum":["preserve"],"maxLength":8},
      "generated":{"type":"array","minItems":1,"maxItems":64,"description":"MG-3692: which catalogue strategy produced which notes (1-based positions in notes); recorded in the edit trace as a generator directive with basis declared","items":{"type":"object","additionalProperties":false,
        "required":["strategy","notes"],"properties":{"strategy":{"type":"string","minLength":1,"maxLength":64},
        "notes":{"type":"array","minItems":1,"maxItems":4096,"items":{"type":"integer","minimum":1,"maximum":4096}}}}},
      "empty":{"type":"boolean","description":"MG-3673: true with notes [] on an intact preserve extraction of a CHART 3 source writes an explicit empty TAKE (removes every editable note; locked notes stay). Without it an empty notes list is refused."},
      "locked_notes":{"type":"array","maxItems":4096,"items":{"type":"object","additionalProperties":false,
        "required":["start","duration","pitch","velocity"],"properties":{
        "start":{"type":"integer"},"duration":{"type":"integer"},"pitch":{"type":"integer"},"velocity":{"type":"integer"}}}},
      "notes":{"type":"array","minItems":0,"maxItems":4096,"items":{"type":"object","additionalProperties":false,
      "required":["start","duration","pitch","velocity"],"properties":{"start":{"type":"integer","minimum":0},
      "duration":{"type":"integer","minimum":1},"pitch":{"type":"integer","minimum":0,"maximum":127},
      "velocity":{"type":"integer","minimum":1,"maximum":127},"bar":{"type":"integer","minimum":1},
      "tick_in_bar":{"type":"integer","minimum":0},"end":{"type":"integer","minimum":1}}}}}})js").value();
    writer.outputSchema = Json::parse(R"js({"type":"object","required":["source","source_sha256","lane","section","note_count"],
      "properties":{"source":{"type":"string"},"source_sha256":{"type":"string"},"base_sha256":{"type":"string"},
      "track":{"type":"string"},"midi_tracks":{"type":"integer"},
      "lane":{"type":"string"},"section":{"type":"integer"},"begin_tick":{"type":"integer"},"end_tick":{"type":"integer"},
      "replaced":{"type":"integer"},"note_count":{"type":"integer"},"line":{"type":"integer"}}})js").value();
    writer.capabilities = {"mgl.read"};
    for (const auto* key : {"removed", "added"})
        writer.outputSchema["properties"][key] = writer.inputSchema["properties"]["notes"];
    for (const auto* key : {"removed", "added"})
        writer.outputSchema["properties"][key]["minItems"] = 0;
    writer.outputSchema["properties"]["emptied"] = Json::parse(writer.outputSchema["properties"]["removed"].dump()).value();  // MG-3673
    writer.outputSchema["properties"]["emptied"]["items"]["properties"]["index"] = JsonObject{{"type", "integer"}, {"minimum", 1}};
    writer.outputSchema["properties"]["edit_trace"] = Json::parse(  // MG-3649
        R"({"type":"object","description":"mg.edit.trace/1: each directive's added, removed, changed, reverted and trimmed note occurrences with their scope index, MG-3595 trace key and events MIDI ids."})").value();
    writer.sideEffect = SideEffect::ReadOnly;
    writer.handler = [](const Json& args, ToolContext&) {
        auto result = chart::writeChartEdit(args);  // MG-4141: the no-op rule and register_overlaps, as the CLI
        if (!result) return errorOutcome(result.error().code + ": " + result.error().message, "/");
        ToolOutcome out;
        out.structured = std::move(result).take();
        return out;
    };
    ToolSpec morph = writer;
    morph.name = "chart.morph";
    morph.title = "Review changes to a supplied performance";
    morph.description = "Pass catalog=true alone for all strategies with compatibility. Otherwise use an intact chart.extract "
                        "request plus source and morph. Apply one existing-part performance strategy and/or explicit changes "
                        "by original 1-based index. Absolute overrides are applied last. No file or workspace writes.";
    morph.inputSchema.mutObject().erase("required");
    morph.outputSchema.mutObject().erase("required");
    morph.outputSchema["properties"].mutObject().erase("emptied");
    auto& props = morph.inputSchema["properties"];
    for (const auto* key : {"bars","tempo","transpose","transpose_degrees","pitch_range","note_indices","empty","generated"})
        props.mutObject().erase(key);  // MG-3692: a morph names its own strategy; it takes no `generated` declaration
    props["catalog"] = JsonObject{{"type","boolean"}};
    props["morph"] = Json::parse(R"js({"type":"object","additionalProperties":false,"properties":{
      "strategy":{"type":"string","maxLength":128},"seed":{"type":"integer","minimum":0,"maximum":2147483647},
      "indices":{"type":"array","minItems":1,"maxItems":4096,"items":{"type":"integer","minimum":1,"maximum":4096}},
      "changes":{"type":"array","minItems":1,"maxItems":4096,"items":{"type":"object","additionalProperties":false,
        "required":["index"],"properties":{"index":{"type":"integer","minimum":1,"maximum":4096},
        "start":{"type":"integer","minimum":0},"duration":{"type":"integer","minimum":1},
        "pitch":{"type":"integer","minimum":0,"maximum":127},"velocity":{"type":"integer","minimum":1,"maximum":127}}}}
    }})js").value();
    props["morph"]["properties"]["grid_tolerance_ticks"] = Json::parse(
        R"({"type":"integer","minimum":0,"maximum":30,"description":"Percussion velocity matching only. Never moves events."})").value();
    morph.outputSchema["properties"]["catalog"] = Json::parse(R"({"type":"array","items":{"type":"object"}})").value();
    morph.outputSchema["properties"]["event_changes"] = props["morph"]["properties"]["changes"];
    morph.outputSchema["properties"]["event_changes"]["minItems"] = 0;
    props["morph"]["properties"]["policy"]=performancePolicySchema(false);
    props["morph"]["properties"]["input_policy"]=performancePolicySchema(true);
    props["morph"]["properties"]["strength"]=Json::parse(R"({"type":"number","minimum":0,"maximum":1})").value();
    // MG-3645: op parameters for the strategy, checked against its catalogue contract (name, range, integer).
    {
        // A closed object (input schemas are closed): every parameter name of the catalogue; chart.morph checks the
        // name against the chosen op and the value against its range.
        std::set<std::string> names;
        for (const auto& st : gen::GeneratorRegistry::builtin().list(true))
            for (const auto& spec : st.params) names.insert(spec.name);
        JsonObject fields;
        for (const auto& n : names) fields.emplace(n, JsonObject{{"type","number"}});
        props["morph"]["properties"]["params"]=JsonObject{{"type","object"},{"additionalProperties",false},{"properties",std::move(fields)},
            {"description","Op parameters by catalogue name. A name the op does not have, an out-of-range value or a fraction of an integer parameter is refused."}};
    }
    morph.outputSchema["properties"]["input_policy"]=performancePolicySchema(true);
    morph.outputSchema["properties"]["policy_target_count"] = JsonObject{{"type","integer"}};
    morph.outputSchema["properties"]["policy"] = props["morph"]["properties"]["policy"];
    morph.outputSchema["properties"]["policy_editors"] = JsonObject{{"type","object"}};
    morph.outputSchema["properties"]["omissions"] = Json::parse(
        R"({"type":"array","maxItems":4096,"items":{"type":"object"}})").value();
    morph.handler = [](const Json& args, ToolContext&) {
        auto result = chart::morphChartEdit(args);  // MG-4141
        if (!result) return errorOutcome(result.error().code + ": " + result.error().message, "/");
        ToolOutcome out;
        out.structured = std::move(result).take();
        return out;
    };
    addBuiltin(r, std::move(morph));
    ToolSpec extract;
    extract.name = "chart.extract";
    extract.title = "Extract one performance from a chart";
    extract.description = "Read one section (a 1-based section number, or section_selector: a NAME, KIND[N] or KIND[last] such "
                          "as refrain[last]) and one lane code or exact track name. Return a 480 PPQ local "
                          "chart.write request. Add the original source to request before passing it to chart.write. "
                          "Crossing notes require boundary_policy preserve. No file or workspace access.";
    extract.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["dialect","source"],"properties":{
      "boundary_policy":{"type":"string","enum":["preserve"],"maxLength":8},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10},
      "lane":{"type":"string","minLength":1,"maxLength":32},"track":{"type":"string","minLength":1,"maxLength":128,"description":"Exact track name or id:<n> from this chart"},
      "source":{"type":"string","minLength":1,"maxLength":262144},"source_sha256":{"type":"string","minLength":64,"maxLength":64},
      "section":{"type":"integer","minimum":1,"maximum":262144},
      "section_selector":{"type":"string","minLength":1,"maxLength":64,"description":"NAME, KIND[N] or KIND[last]; instead of section"}}})js").value();
    extract.outputSchema = Json::parse(R"js({"type":"object","required":["request","track","begin_tick","end_tick"],
      "properties":{"section_name":{"type":"string"},"track":{"type":"string"},"ppq":{"type":"integer"},
      "track_id":{"type":"integer"},
      "begin_tick":{"type":"integer"},"end_tick":{"type":"integer"},"has_take":{"type":"boolean"}}})js").value();
    extract.outputSchema["properties"]["request"] = writer.inputSchema;
    extract.outputSchema["properties"]["request"]["properties"].mutObject().erase("generated");  // MG-3692: write input only
    extract.outputSchema["properties"]["context"] = Json::parse(R"js({"type":"object","properties":{
      "scale":{"type":"string"},"key_declared":{"type":"boolean"},"tonic_pc":{"type":"integer"},"channel":{"type":"integer"},
      "metres":{"type":"array","items":{"type":"object"}},"tempos":{"type":"array","items":{"type":"object"}},
      "rests":{"type":"array","items":{"type":"object"}},"entering_controls":{"type":"array","items":{"type":"object"}},
      "controls":{"type":"array","items":{"type":"object"}}}})js").value();
    extract.capabilities = {"mgl.read"};
    extract.sideEffect = SideEffect::ReadOnly;
    extract.handler = [](const Json& args, ToolContext&) {
        auto result = chart::extractChart(args);
        if (!result) return errorOutcome(result.error().code + ": " + result.error().message, "/");
        ToolOutcome out;
        out.structured = std::move(result).take();
        return out;
    };
    addBuiltin(r, std::move(extract));
    addBuiltin(r, std::move(writer));

    // MG-3634 (F25): the inline twin of `midigenesis midi-export FILE.mgchart --dialect D --out F.mid [--credit TEXT]`.
    // The client supplies the chart text; the MIDI bytes come back inline. No path, no file, no workspace.
    ToolSpec ex;
    ex.name = "chart.export_midi";
    ex.title = "Export MG Chart text as MIDI";
    ex.description = "Builds the Standard MIDI File of supplied MG Chart text with the same rules and refusals as `midigenesis "
                     "midi-export FILE.mgchart --dialect D --out F.mid [--credit TEXT]`, and returns the bytes inline as base64 "
                     "with both SHA-256 digests and the build warnings. Reads no files and writes nothing.";
    ex.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["source","dialect"],"properties":{
      "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MG Chart text"},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"chart dialect"},
      "credit":{"type":"string","minLength":1,"maxLength":256,"description":"credit text written to the MIDI file; default MG Chart"}}})js").value();
    ex.outputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["format","mime_type","bytes","source_sha256","midi_sha256","base64","warnings"],"properties":{
      "format":{"type":"string"},"mime_type":{"type":"string"},"bytes":{"type":"integer"},
      "source_sha256":{"type":"string"},"midi_sha256":{"type":"string"},"base64":{"type":"string"},
      "warnings":{"type":"array","maxItems":256,"items":{"type":"string"}}}})js").value();
    ex.capabilities = {"mgl.read"};
    ex.sideEffect = SideEffect::ReadOnly;
    ex.handler = [](const Json& args, ToolContext&) {
        const auto dialect = chart::dialectFromName(args["dialect"].asString());
        if (!dialect) return support::fail("chart.export.dialect", "unknown dialect", "/dialect");
        const std::string text = args["source"].asString();
        chart::ExpandOptions options;
        options.credit = args.contains("credit") ? args["credit"].asString() : std::string("MG Chart");
        auto result = chart::compileChart(text, *dialect, options);
        if (!result) return support::fail("chart.export.invalid", result.error().message, "/source");
        Json warnings = Json::array();
        for (const auto& problem : result.value().doc.problems) {
            if (problem.severity == chart::Severity::Error) return support::fail("chart.export.invalid", problem.text(), "/source");
            const bool filled = problem.code == "chart.count.bar_steps";  // MG-4253: named with its code, as midi-export does
            if (warnings.size() < 256) warnings.push(Json(support::clip((filled ? problem.code + ": " : std::string()) + problem.text())));
        }
        const auto& smf = result.value().smf;
        if (smf.empty()) return support::fail("chart.export.empty", "chart contains no sounding notes", "/source");
        if (smf.size() > kMaxExportBytes)
            return support::fail("chart.export.too_large", "the Standard MIDI File exceeds " + std::to_string(kMaxExportBytes) +
                        " bytes; use midigenesis midi-export");
        ToolOutcome out;
        out.structured = JsonObject{{"format", "smf"}, {"mime_type", "audio/midi"},
                                    {"bytes", static_cast<std::int64_t>(smf.size())}, {"source_sha256", sha256Hex(text)},
                                    {"midi_sha256", sha256Hex(smf)}, {"base64", base64Encode(smf)}, {"warnings", warnings}};
        return out;
    };
    addBuiltin(r, std::move(ex));

    // MG-3714: the inline twin of `midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect D]`. The client supplies
    // the MIDI bytes as base64; the chart text and the report come back inline. No path, no file, no workspace.
    ToolSpec im;
    im.name = "chart.import_midi";
    im.title = "Import a MIDI song as MG Chart text";
    im.description = "Turns a whole Standard MIDI File (format 0 or 1, any PPQ) into one CHART 3 MG Chart with the same rules, "
                     "report and refusal codes as `midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect D]`: every note, "
                     "part (channel, program, drum flag), tempo, time signature and key signature is kept and checked by a round "
                     "trip; controllers, bends, text and other content are left out and counted in the report. Reads no files and "
                     "writes nothing; charts over 1 MiB are refused here (use the command).";
    im.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["midi_base64"],"properties":{
      "midi_base64":{"type":"string","minLength":4,"maxLength":1048576,"description":"the MIDI file, base64 (at most 1048576 characters, a 768 KiB file)"},
      "dialect":{"type":"string","enum":["industrial","funk"],"maxLength":10,"description":"chart dialect; default funk"}}})js").value();
    im.outputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["chart","chart_sha256","report"],"properties":{
      "chart":{"type":"string"},"chart_sha256":{"type":"string"},"report":{"type":"object"}}})js").value();
    im.capabilities = {"mgl.read"};
    im.sideEffect = SideEffect::ReadOnly;
    im.handler = [](const Json& args, ToolContext&) {
        const std::string text = args["midi_base64"].asString();
        std::vector<std::uint8_t> bytes;
        {
            std::uint32_t acc = 0;
            int bits = 0;
            std::size_t pad = 0;
            for (char c : text) {
                int v = -1;
                if (c >= 'A' && c <= 'Z') v = c - 'A';
                else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
                else if (c >= '0' && c <= '9') v = c - '0' + 52;
                else if (c == '+') v = 62;
                else if (c == '/') v = 63;
                else if (c == '=') {
                    ++pad;
                    continue;
                }
                if (v < 0 || pad) return support::fail("chart.import.base64", "midi_base64 is not base64", "/midi_base64");
                acc = (acc << 6) | static_cast<std::uint32_t>(v);
                bits += 6;
                if (bits >= 8) {
                    bits -= 8;
                    bytes.push_back(static_cast<std::uint8_t>((acc >> bits) & 0xFF));
                }
            }
            if (pad > 2 || (text.size() % 4) != 0) return support::fail("chart.import.base64", "midi_base64 is not base64", "/midi_base64");
        }
        chart::ImportOptions options;
        if (args.contains("dialect")) {
            const auto d = chart::dialectFromName(args["dialect"].asString());
            if (!d) return support::fail("chart.import.dialect", "unknown dialect", "/dialect");
            options.dialect = *d;
        }
        options.maxChartBytes = 1024u * 1024u;
        auto result = chart::importMidi(bytes, options);
        if (!result.ok()) return support::fail(result.refusalCode, result.refusalMessage, "/midi_base64");
        ToolOutcome out;
        out.structured = JsonObject{{"chart", result.chart}, {"chart_sha256", sha256Hex(result.chart)}, {"report", result.report}};
        return out;
    };
    addBuiltin(r, std::move(im));

    ToolSpec fs;  // MG-3595 (design v2 F8 minimum)
    fs.name = "chart.from_score";
    fs.title = "MG Chart of the current score";
    fs.description = "Gives the MG Chart view of the bound song's current score (project_id from song.info). An unedited "
                     "chart song returns its saved chart text byte for byte. After edits to notes or controllers it returns the "
                     "same text plus an exact event delta (insert, delete, replace), bound to the source SHA-256 and the "
                     "expansion's note ids, with each touched note's trace (source event, placement, repeat, derived parent) "
                     "and fan-out; the delta is proved to reproduce the score. Other edits (tempo, metre, sections, lanes, key, "
                     "chords) are refused with the first mismatch named; nothing is flattened. The same result as `studio chart "
                     "from-score`; reads no files and changes nothing. Returns the person's stored chart text with its title and "
                     "comments.";
    fs.inputSchema = chartFromScoreInputSchema();
    fs.outputSchema = chartFromScoreOutputSchema();
    fs.capabilities = {"mgl.read"};
    fs.sideEffect = SideEffect::ReadOnly;
    fs.handler = runChartFromScore;
    addBuiltin(r, std::move(fs));

    ToolSpec cp;  // MG-3596 (design v2 F3)
    cp.name = "chart.patch";
    cp.title = "Stage a patch of one MG Chart block";
    cp.description = "Stages a patch of one PAT or SECTION block of the bound song's kept MG Chart source as a kept candidate on "
                     "main for the person to apply. The patch names its base revision, the source and old block SHA-256, the "
                     "lanes and tick range it may change (optionally one pass of a pattern use) and the note fields it may "
                     "change. Refused, with nothing kept, for a moved base, a changed block, new chart.check errors, any effect "
                     "outside the scope or of a field not listed, a no-op or a lock. Never applies. The same result as `studio "
                     "chart patch`.";
    cp.inputSchema = chartPatchInputSchema();
    cp.outputSchema = chartPatchOutputSchema();
    cp.capabilities = {"candidate.write", "score.read"};
    cp.sideEffect = SideEffect::CandidateWrite;
    cp.handler = runChartPatch;
    addBuiltin(r, std::move(cp));
}

}  // namespace mg::mcp
