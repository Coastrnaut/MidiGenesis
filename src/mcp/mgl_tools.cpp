// MG-183 read-only MGL tools: mgl.validate (parse + semantic validation) and mgl.format (canonical text or JSON). They take
// MGL source text as an argument and never read or write files.
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/format.h"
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
