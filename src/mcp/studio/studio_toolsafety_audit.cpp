// MG-692 (R6-113): tool contract audit. See studio_toolsafety.h and
// specs/692-mg-692-tool-contract-audit-strict-schemas-and-per-role/contracts/toolsafety-audit.md. Lives in the tool-service
// layer folder because it includes midigenesis/mcp/ headers; compiled into mg_studio_cli (src/cli/studio/studio_sources.cmake).
#include "studio_toolsafety.h"

#include <algorithm>
#include <map>
#include <set>
#include <string_view>
#include <tuple>

#include "studio_core.h"

#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/orchestration/song_tools.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(s);
    return a;
}

// ---------------- independent schema walk ----------------
struct SchemaFacts {
    bool closed = true, bounded = true, requiredOk = true;
    bool lengthBoundsRequired = true;  // false for song tools: the provider strict subset forbids length bounds (MG-174)
    int unboundedNumbers = 0, unboundedStrings = 0;
    std::vector<std::tuple<std::string, std::string, std::string>> issues;  // code, path, message
};

bool hasType(const Json& s, std::string_view t) {
    const Json& ty = s["type"];
    if (ty.isString()) return ty.asString() == t;
    if (ty.isArray())
        for (const auto& e : ty.asArray())
            if (e.isString() && e.asString() == t) return true;
    return false;
}

void walk(const Json& s, const std::string& path, SchemaFacts& f) {
    if (!s.isObject()) return;
    const bool enumerated = s.contains("enum") || s.contains("const");
    if (hasType(s, "object") || s.contains("properties")) {
        const Json& ap = s["additionalProperties"];
        if (!(ap.isBool() && !ap.asBool())) {
            f.closed = false;
            f.issues.emplace_back("tool.open_schema", path.empty() ? "/" : path, "object schema without additionalProperties: false");
        }
        const Json& props = s["properties"];
        if (s["required"].isArray()) {
            for (const auto& r : s["required"].asArray()) {
                if (!r.isString() || !props.isObject() || !props.contains(r.asString())) {
                    f.requiredOk = false;
                    f.issues.emplace_back("tool.required_missing", path.empty() ? "/" : path,
                                          "required name '" + r.asString() + "' is not a property");
                }
            }
        }
        if (props.isObject())
            for (const auto& [k, v] : props.asObject()) walk(v, path + "/properties/" + k, f);
        if (ap.isObject()) walk(ap, path + "/additionalProperties", f);
    }
    if (hasType(s, "string") && !enumerated && !s.contains("maxLength")) {
        ++f.unboundedStrings;
        if (f.lengthBoundsRequired) {
            f.bounded = false;
            f.issues.emplace_back("tool.unbounded", path.empty() ? "/" : path, "string without maxLength");
        }
    }
    if (hasType(s, "array") || s.contains("items")) {
        if (!s.contains("maxItems") && f.lengthBoundsRequired) {
            f.bounded = false;
            f.issues.emplace_back("tool.unbounded", path.empty() ? "/" : path, "array without maxItems");
        }
        walk(s["items"], path + "/items", f);
    }
    if ((hasType(s, "integer") || hasType(s, "number")) && !enumerated && !(s.contains("minimum") && s.contains("maximum")))
        ++f.unboundedNumbers;
    for (const char* k : {"anyOf", "oneOf", "allOf"}) {
        if (!s[k].isArray()) continue;
        const auto& alts = s[k].asArray();
        for (std::size_t i = 0; i < alts.size(); ++i) walk(alts[i], path + "/" + k + "/" + std::to_string(i), f);
    }
}

// ---------------- findings ----------------
struct Finding {
    std::string code, tool, role, path, message;
    bool operator<(const Finding& o) const {
        return std::tie(code, role, tool, path, message) < std::tie(o.code, o.role, o.tool, o.path, o.message);
    }
};

Json findingJson(const Finding& f) {
    Json j = Json::object();
    j["code"] = f.code;
    j["tool"] = f.tool;
    j["role"] = f.role;
    j["path"] = f.path;
    j["message"] = f.message;
    return j;
}

std::string classOfSong(std::string_view cls) { return cls == "propose" ? "candidate_write" : "read_only"; }

ToolView registryView(const mcp::ToolSpec& t, std::vector<std::string> hosts, std::string grant) {
    ToolView v;
    v.name = t.name;
    v.source = "registry";
    v.hosts = std::move(hosts);
    v.grant = std::move(grant);
    v.sideEffect = mcp::sideEffectName(t.sideEffect);
    v.capabilities = t.capabilities;
    std::sort(v.capabilities.begin(), v.capabilities.end());
    v.inputSchema = t.inputSchema;
    v.description = t.description;
    return v;
}

R cmdToolSafetyAudit(Invocation&) {
    mcp::ToolRegistry storage;
    const Json census = runToolAudit(shippedAuditInput(storage));
    if (!census["pass"].asBool()) return R::fail(auditFailure(census).code, auditFailure(census).message);
    return census;
}

}  // namespace

ToolAuditInput shippedAuditInput(mcp::ToolRegistry& storage) {
    ToolAuditInput in;
    const mcp::ToolRegistry plain = mcp::builtinRegistry();
    mcp::ToolRegistry ws = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(ws, mcp::ProposeInput::ScoreOrCandidate);  // as midigenesis_ws_mcp offers them (MG-3953)
    mcp::ToolRegistry merge = ws;
    mcp::registerSongMergeTools(merge);
    for (const auto* t : ws.tools()) {
        std::vector<std::string> hosts;
        if (plain.find(t->name)) hosts.push_back("midigenesis_mcp");
        hosts.push_back("midigenesis_ws_mcp");
        in.tools.push_back(registryView(*t, hosts, ""));
    }
    for (const auto* t : merge.tools())
        if (!ws.find(t->name)) in.tools.push_back(registryView(*t, {"midigenesis_ws_mcp"}, "merge"));
    for (const auto& s : orch::songToolSpecs()) {
        ToolView v;
        v.name = s.name;
        v.source = "song";
        v.hosts = {"in_app"};
        v.songClass = std::string(orch::toolClassName(s.cls));
        v.sideEffect = classOfSong(v.songClass);
        v.inputSchema = s.inputSchema;
        v.description = s.description;
        in.tools.push_back(std::move(v));
    }
    in.roles = orch::roleToolSets();
    storage = mcp::inAppRegistry();
    in.roleRegistry = &storage;
    return in;
}

Json runToolAudit(const ToolAuditInput& input) {
    std::set<Finding> findings;
    // Tool rows, keyed by (name, source).
    std::map<std::pair<std::string, std::string>, const ToolView*> byKey;
    for (const auto& t : input.tools) byKey[{t.name, t.source}] = &t;
    std::map<std::pair<std::string, std::string>, std::set<std::string>> offeredBy;

    // Role rows and checks.
    Json roles = Json::array();
    for (const auto& set : input.roles) {
        std::size_t wsCount = 0, sessCount = 0;
        std::set<std::string> classes;
        Json names = Json::array();
        for (const auto& e : set.tools) {
            names.push(e.tool);
            classes.insert(std::string(orch::toolClassName(e.cls)));
            if (orch::availableIn(e.availability, orch::ToolBinding::Workspace)) ++wsCount;
            if (orch::availableIn(e.availability, orch::ToolBinding::Session)) ++sessCount;
            const std::string source(orch::toolSourceName(e.source));
            auto it = byKey.find({e.tool, source});
            if (it == byKey.end()) {
                findings.insert({"role.unknown_tool", e.tool, set.role, "", "the role entry names no reachable " + source + " tool"});
                continue;
            }
            offeredBy[{e.tool, source}].insert(set.role);
            const ToolView& t = *it->second;
            const std::string cls(orch::toolClassName(e.cls));
            if (cls != "read" && cls != "analyze" && cls != "propose")
                findings.insert({"role.class", e.tool, set.role, "", "class " + cls + " is not read, analyze or propose"});
            if (t.source == "song" && t.songClass != cls)
                findings.insert({"role.class", e.tool, set.role, "", "declared class " + cls + " differs from the song tool class " + t.songClass});
            const bool forbiddenCap = std::any_of(t.capabilities.begin(), t.capabilities.end(),
                                                  [](const std::string& c) { return c == "project.mutate" || c == "export.render"; });
            if (t.sideEffect == "project_mutation" || t.sideEffect == "export" || forbiddenCap)
                findings.insert({"role.mutating", e.tool, set.role, "", "a " + t.sideEffect + " tool is offered to the role"});
        }
        if (wsCount > kMaxRoleStrictTools || sessCount > kMaxRoleStrictTools)
            findings.insert({"role.too_many_strict", "", set.role, "",
                             "more than 20 strict tools in one binding (workspace " + std::to_string(wsCount) + ", session " +
                                 std::to_string(sessCount) + ")"});
        Json r = Json::object();
        r["role"] = set.role;
        const auto kind = orch::roleToolKind(set.role);
        r["kind"] = kind ? std::string(orch::roleToolKindName(*kind)) : std::string("unknown");
        r["workspace_tools"] = static_cast<std::int64_t>(wsCount);
        r["session_tools"] = static_cast<std::int64_t>(sessCount);
        r["strict_count"] = static_cast<std::int64_t>(std::max(wsCount, sessCount));
        r["classes"] = strings(std::vector<std::string>(classes.begin(), classes.end()));
        r["tools"] = names;
        roles.push(r);
    }
    if (input.roleRegistry)
        for (const auto& issue : mcp::validateRoleToolSets(*input.roleRegistry, input.roles))
            findings.insert({"role.contract", issue.tool, issue.role, "", issue.code + ": " + issue.message});

    // Tool rows and schema checks.
    std::vector<const ToolView*> sorted;
    for (const auto& t : input.tools) sorted.push_back(&t);
    std::sort(sorted.begin(), sorted.end(),
              [](const ToolView* a, const ToolView* b) { return std::tie(a->name, a->source) < std::tie(b->name, b->source); });
    Json tools = Json::array();
    std::int64_t registryCount = 0, songCount = 0;
    for (const ToolView* t : sorted) {
        (t->source == "song" ? songCount : registryCount) += 1;
        SchemaFacts f;
        f.lengthBoundsRequired = t->source != "song";
        walk(t->inputSchema, "", f);
        if (!t->inputSchema.isObject()) {
            f.closed = false;
            f.issues.emplace_back("tool.open_schema", "/", "no input schema object");
        }
        for (const auto& [code, path, msg] : f.issues) findings.insert({code, t->name, "", path, msg});
        std::vector<std::string> hosts = t->hosts;
        std::sort(hosts.begin(), hosts.end());
        const auto& roleSet = offeredBy[{t->name, t->source}];
        Json row = Json::object();
        row["name"] = t->name;
        row["source"] = t->source;
        row["hosts"] = strings(hosts);
        row["grant"] = t->grant;
        row["class"] = t->sideEffect;
        row["capabilities"] = strings(t->capabilities);
        row["mutating"] = t->sideEffect == "project_mutation";
        row["closed"] = f.closed;
        row["bounded"] = f.bounded;
        row["required_ok"] = f.requiredOk;
        row["unbounded_numbers"] = f.unboundedNumbers;
        row["unbounded_strings"] = f.unboundedStrings;
        row["bounds"] = f.lengthBoundsRequired ? "schema" : "handler";
        row["strict"] = !roleSet.empty();
        row["roles"] = strings(std::vector<std::string>(roleSet.begin(), roleSet.end()));
        row["schema_sha256"] = sha256Hex(t->inputSchema.dump());
        row["description_sha256"] = sha256Hex(t->description);
        tools.push(row);
    }

    Json fs = Json::array();
    for (const auto& f : findings) fs.push(findingJson(f));
    Json counts = Json::object();
    counts["tools"] = static_cast<std::int64_t>(input.tools.size());
    counts["registry_tools"] = registryCount;
    counts["song_tools"] = songCount;
    counts["roles"] = static_cast<std::int64_t>(input.roles.size());
    counts["findings"] = static_cast<std::int64_t>(findings.size());
    Json c = Json::object();
    c["format"] = kToolCensusFormat;
    c["version"] = kToolCensusVersion;
    c["counts"] = counts;
    c["tools"] = tools;
    c["roles"] = roles;
    c["findings"] = fs;
    c["pass"] = findings.empty();
    return c;
}

Error auditFailure(const Json& census) {
    const auto& fs = census["findings"].asArray();
    std::string msg = std::to_string(fs.size()) + " finding(s):";
    for (std::size_t i = 0; i < fs.size() && i < 10; ++i) {
        const Json& f = fs[i];
        msg += std::string(i ? ";" : "") + " " + f["code"].asString() + " tool=" + f["tool"].asString() + " role=" + f["role"].asString() +
               " path=" + f["path"].asString();
    }
    return Error{"studio.toolsafety.audit_failed", msg};
}

namespace {

const char* kAuditOutput = R"({"type": "object", "required": ["format", "version", "counts", "tools", "roles", "findings", "pass"],
    "properties": {"format": {"type": "string"}, "version": {"type": "integer"}, "pass": {"type": "boolean"},
    "counts": {"type": "object", "required": ["tools", "registry_tools", "song_tools", "roles", "findings"], "properties": {
        "tools": {"type": "integer"}, "registry_tools": {"type": "integer"}, "song_tools": {"type": "integer"},
        "roles": {"type": "integer"}, "findings": {"type": "integer"}}},
    "tools": {"type": "array", "items": {"type": "object", "required": ["name", "source", "hosts", "class", "mutating", "closed",
        "bounded", "required_ok", "strict", "roles", "schema_sha256", "description_sha256"], "properties": {
        "name": {"type": "string"}, "source": {"type": "string", "enum": ["registry", "song"]}, "hosts": {"type": "array", "items": {"type": "string"}},
        "grant": {"type": "string"}, "class": {"type": "string"}, "capabilities": {"type": "array", "items": {"type": "string"}},
        "mutating": {"type": "boolean"}, "closed": {"type": "boolean"}, "bounded": {"type": "boolean"}, "required_ok": {"type": "boolean"},
        "unbounded_numbers": {"type": "integer"}, "unbounded_strings": {"type": "integer"},
        "bounds": {"type": "string", "enum": ["schema", "handler"]}, "strict": {"type": "boolean"}, "roles": {"type": "array", "items": {"type": "string"}},
        "schema_sha256": {"type": "string"}, "description_sha256": {"type": "string"}}}},
    "roles": {"type": "array", "items": {"type": "object", "required": ["role", "kind", "workspace_tools", "session_tools", "strict_count",
        "classes", "tools"], "properties": {"role": {"type": "string"}, "kind": {"type": "string"}, "workspace_tools": {"type": "integer"},
        "session_tools": {"type": "integer"}, "strict_count": {"type": "integer", "minimum": 0, "maximum": 20},
        "classes": {"type": "array", "items": {"type": "string"}}, "tools": {"type": "array", "items": {"type": "string"}}}}},
    "findings": {"type": "array", "items": {"type": "object", "required": ["code", "tool", "role", "path", "message"], "properties": {
        "code": {"type": "string"}, "tool": {"type": "string"}, "role": {"type": "string"}, "path": {"type": "string"},
        "message": {"type": "string"}}}}}})";

Json parsed(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

// Registration hook of the toolsafety group (MG-692; MG-704 and MG-700 add their rows here).
void addToolSafetyCommands(Registry& r) {
    CommandRow row;
    row.name = "toolsafety audit";
    row.summary = "census of every tool an agent can reach (both MCP hosts, song tools) and every role subset; fails on an open schema or a "
                  "mutating or oversized role subset";
    row.exitCodes = {0, 1, 2, 5};
    row.handler = cmdToolSafetyAudit;
    row.catalog.params = parsed(R"({"type": "object", "additionalProperties": false, "properties": {}})");
    row.catalog.output = parsed(kAuditOutput);
    row.catalog.sideEffect = "read";
    row.catalog.baseRevision = "none";
    row.catalog.examples = {{{"studio", "toolsafety", "audit", "--json"}, 0, "census of the reachable tools and the role subsets"}};
    row.songOptional = true;
    r.add(std::move(row));
    addToolSafetyLimitsCommand(r);  // MG-704
    addToolSafetyInjectCommand(r);  // MG-700
    addToolSafetyProposeOnlyCommand(r);  // MG-699
    addToolSafetyFuzzCommand(r);  // MG-698
}

}  // namespace mg::studio
