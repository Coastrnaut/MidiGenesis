// MG-183 read-only MGL tools: mgl.validate (parse + semantic validation) and mgl.format (canonical text or JSON); MG-619 adds
// mgl.lint (plan lint before compile, findings with fix hints). They take
// MGL source text as an argument and never read or write files.
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

namespace mg::mcp {

namespace {

constexpr int kMaxSourceChars = 262144;
constexpr int kMaxDiagnostics = 100;

Json sourceInputSchema(bool withForm) {
    auto j = Json::parse(withForm ?
        R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{
            "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MGL plan as text or canonical JSON"},
            "form":{"type":"string","enum":["text","json"],"maxLength":4,"description":"output form, default text"}}})" :
        R"({"type":"object","additionalProperties":false,"required":["source"],"properties":{
            "source":{"type":"string","minLength":1,"maxLength":262144,"description":"MGL plan as text or canonical JSON"}}})");
    return j.value();
}

const char* kDiagnosticsSchema = R"({"type":"array","maxItems":101,"items":{"type":"object","additionalProperties":false,
    "required":["severity","code","message","path","line","column"],"properties":{
    "severity":{"type":"string","enum":["error","warning","note"]},"code":{"type":"string"},"message":{"type":"string"},
    "path":{"type":"string"},"line":{"type":"integer","minimum":0},"column":{"type":"integer","minimum":0}}}})";

Json validateOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,"required":["ok","diagnostics"],"properties":{
        "ok":{"type":"boolean","description":"true when the plan has no error diagnostics"}}})").value();
    s["properties"]["diagnostics"] = Json::parse(kDiagnosticsSchema).value();
    return s;
}

Json formatOutputSchema() {
    Json s = Json::parse(R"({"type":"object","additionalProperties":false,"required":["ok","diagnostics"],"properties":{
        "ok":{"type":"boolean"},"text":{"type":"string","description":"canonical form, present when ok"}}})").value();
    s["properties"]["diagnostics"] = Json::parse(kDiagnosticsSchema).value();
    return s;
}

Json diagnosticsJson(std::vector<mgl::Diagnostic> ds) {
    mgl::boundDiagnostics(ds, kMaxDiagnostics);
    JsonArray a;
    for (const auto& d : ds) {
        Json e = Json::object();
        e["severity"] = Json(mgl::severityName(d.severity));
        e["code"] = Json(d.code);
        e["message"] = Json(d.message);
        e["path"] = Json(d.path);
        e["line"] = Json(d.location.line);
        e["column"] = Json(d.location.column);
        a.push_back(std::move(e));
    }
    return Json(std::move(a));
}

ToolOutcome runValidate(const Json& args, ToolContext&) {
    const std::string source = args["source"].asString();
    auto parsed = mgl::parseAny(source);
    std::vector<mgl::Diagnostic> ds = parsed.diagnostics;
    if (parsed.ok()) {
        auto sem = mgl::validateSemantics(*parsed.document);
        ds.insert(ds.end(), sem.diagnostics.begin(), sem.diagnostics.end());
    }
    ToolOutcome o;
    o.structured = Json::object();
    o.structured["ok"] = Json(!mgl::hasErrors(ds));
    o.structured["diagnostics"] = diagnosticsJson(std::move(ds));
    return o;
}

// MG-619: lint output. Findings follow the core LintFinding contract (specs/619-mg-619-mgl-plan-lint/contracts/lint.md).
Json lintOutputSchema() {
    return Json::parse(R"({"type":"object","additionalProperties":false,
        "required":["ok","parseOk","errors","warnings","findings","rulesSkipped"],"properties":{
        "ok":{"type":"boolean","description":"true when the plan parsed and lint found no errors"},
        "parseOk":{"type":"boolean"},
        "errors":{"type":"integer","minimum":0},"warnings":{"type":"integer","minimum":0},
        "findings":{"type":"array","maxItems":101,"items":{"type":"object","additionalProperties":false,
            "required":["rule","severity","line","column","path","message","hint","track","section","theme"],"properties":{
            "rule":{"type":"string"},"severity":{"type":"string","enum":["error","warning","note"]},
            "line":{"type":"integer","minimum":0},"column":{"type":"integer","minimum":0},"path":{"type":"string"},
            "message":{"type":"string"},"hint":{"type":"string"},"track":{"type":"string"},"section":{"type":"string"},
            "theme":{"type":"string"}}}},
        "rulesSkipped":{"type":"array","maxItems":16,"items":{"type":"object","additionalProperties":false,
            "required":["rule","reason"],"properties":{"rule":{"type":"string"},"reason":{"type":"string"}}}}}})").value();
}

ToolOutcome runLint(const Json& args, ToolContext&) {
    const std::string source = args["source"].asString();
    auto parsed = mgl::parseAny(source);
    ToolOutcome o;
    o.structured = Json::object();
    if (!parsed.ok()) {  // nothing to lint: report the parse diagnostics as findings
        std::vector<mgl::Diagnostic> ds = parsed.diagnostics;
        mgl::boundDiagnostics(ds, kMaxDiagnostics);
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
    const auto report = mgl::lintPlan(*parsed.document);
    const Json j = mgl::lintReportJson(report);
    o.structured["ok"] = j["ok"];
    o.structured["parseOk"] = Json(true);
    o.structured["errors"] = j["errors"];
    o.structured["warnings"] = j["warnings"];
    o.structured["findings"] = j["findings"];
    o.structured["rulesSkipped"] = j["rulesSkipped"];
    std::string text;
    for (const auto& f : report.findings) text += mgl::formatLintFinding(f) + "\n";
    text += "lint errors=" + std::to_string(report.errors()) + " warnings=" + std::to_string(report.warnings());
    o.text = text;
    return o;
}

ToolOutcome runFormat(const Json& args, ToolContext&) {
    const std::string source = args["source"].asString();
    const bool json = args["form"].asString("text") == "json";
    auto r = mgl::formatSource(source, json ? mgl::OutputForm::Json : mgl::OutputForm::Text);
    ToolOutcome o;
    o.structured = Json::object();
    o.structured["ok"] = Json(r.ok());
    if (r.ok()) o.structured["text"] = Json(*r.text);
    o.structured["diagnostics"] = diagnosticsJson(r.diagnostics);
    if (r.ok()) o.text = *r.text;
    return o;
}

}  // namespace

void registerMglTools(ToolRegistry& r) {
    static_assert(kMaxSourceChars == 262144, "keep in sync with the input schema");
    ToolSpec v;
    v.name = "mgl.validate";
    v.title = "Validate an MGL plan";
    v.description = "Parses MGL text or canonical JSON and runs semantic validation (names, references, engines, keys, chords, "
                    "ranges). Returns typed diagnostics; reads no files and changes nothing.";
    v.inputSchema = sourceInputSchema(false);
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
    l.inputSchema = sourceInputSchema(false);
    l.outputSchema = lintOutputSchema();
    l.capabilities = {"mgl.read"};
    l.sideEffect = SideEffect::ReadOnly;
    l.handler = runLint;
    addBuiltin(r, std::move(l));

    ToolSpec f;
    f.name = "mgl.format";
    f.title = "Format an MGL plan canonically";
    f.description = "Prints an MGL plan (text or JSON) in its canonical text or canonical JSON form. Comments are dropped and "
                    "reported; reads no files and changes nothing.";
    f.inputSchema = sourceInputSchema(true);
    f.outputSchema = formatOutputSchema();
    f.capabilities = {"mgl.read"};
    f.sideEffect = SideEffect::ReadOnly;
    f.handler = runFormat;
    addBuiltin(r, std::move(f));
}

}  // namespace mg::mcp
