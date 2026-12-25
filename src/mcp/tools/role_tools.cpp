// In-app role tools (MG-361). See include/midigenesis/mcp/role_tools.h and
// specs/361-mg-361-role-context/contracts/role-context.md.
#include "midigenesis/mcp/role_tools.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::mcp {

namespace {
// Candidate-write tools whose result is a candidate on a new draft branch of the bound song workspace (MG-331).
// MG-3601: chart.patch stages one kept candidate (MG-3590) of the bound song for the person to apply.
const std::set<std::string, std::less<>>& proposeAllowList() {
    static const std::set<std::string, std::less<>> s = {"song.propose", "chart.patch"};
    return s;
}
// Fields a model must never choose: the bridge binds identity, workspace and target.
const std::vector<std::string>& identityFields() {
    static const std::vector<std::string> f = {"session_id", "project_id", "path", "file", "actor", "author", "user"};
    return f;
}
// Keywords outside the strict subset that only bound values; the registry still enforces them in the handler.
const std::vector<std::string>& droppedKeywords() {
    static const std::vector<std::string> k = {"minimum", "maximum", "exclusiveMinimum", "exclusiveMaximum", "multipleOf",
                                               "minLength", "maxLength", "maxItems", "default"};
    return k;
}

bool requiresField(const Json& schema, std::string_view field) {
    for (const auto& r : schema["required"].asArray())
        if (r.asString() == field) return true;
    return false;
}

Json projectNode(const Json& node) {
    if (node.isArray()) {
        Json out = Json::array();
        for (const auto& x : node.asArray()) out.push(projectNode(x));
        return out;
    }
    if (!node.isObject()) return node;
    Json out = Json::object();
    const bool objectLike = node["type"].isString() ? node["type"].asString() == "object" : node.contains("properties");
    for (const auto& [k, v] : node.asObject()) {
        if (std::find(droppedKeywords().begin(), droppedKeywords().end(), k) != droppedKeywords().end()) continue;
        if (k == "minItems" && v.asInt() > 1) continue;
        if (objectLike && (k == "properties" || k == "additionalProperties" || k == "required")) continue;
        if (k == "items" || k == "anyOf" || k == "allOf" || k == "$defs" || k == "definitions") {
            if (k == "$defs" || k == "definitions") {
                Json defs = Json::object();
                for (const auto& [dk, dv] : v.asObject()) defs[dk] = projectNode(dv);
                out[k] = defs;
            } else {
                out[k] = projectNode(v);
            }
            continue;
        }
        out[k] = v;
    }
    if (objectLike) {
        // Nested objects keep only their required properties (nested optional ones take the tool's defaults).
        Json props = Json::object();
        Json req = Json::array();
        for (const auto& r : node["required"].asArray()) {
            const std::string name = r.asString();
            if (node["properties"].contains(name)) {
                props[name] = projectNode(node["properties"][name]);
                req.push(Json(name));
            }
        }
        out["properties"] = props;
        out["required"] = req;
        out["additionalProperties"] = Json(false);
    }
    return out;
}

bool validProviderName(std::string_view n) {
    if (n.empty() || n.size() > 64) return false;
    return std::all_of(n.begin(), n.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

orch::ToolClass classOf(ToolAdmission a) {
    switch (a) {
        case ToolAdmission::Read: return orch::ToolClass::Read;
        case ToolAdmission::Analyze: return orch::ToolClass::Analyze;
        default: return orch::ToolClass::Propose;
    }
}

struct BindingCount {
    int strict = 0, optional = 0, unions = 0;
};

void validateOne(const ToolRegistry& registry, const orch::RoleToolSet& set, std::vector<RoleToolIssue>& issues) {
    auto add = [&](const std::string& tool, const char* code, std::string message) {
        issues.push_back({set.role, tool, code, std::move(message)});
    };
    BindingCount wsCount, ssCount;  // MG-611: limits per binding (workspace, session)
    auto count = [&](const orch::RoleToolEntry& e, const ai::ProviderSchemaReport& rep) {
        for (auto [binding, c] : {std::pair{orch::ToolBinding::Workspace, &wsCount}, std::pair{orch::ToolBinding::Session, &ssCount}})
            if (orch::availableIn(e.availability, binding)) {
                ++c->strict;
                c->optional += rep.optionalParameters;
                c->unions += rep.unionParameters;
            }
    };
    std::set<std::string> names;
    for (const auto& e : set.tools) {
        if (e.source == orch::ToolSource::Song) {  // MG-611: core song tools (strict by construction, re-checked here)
            const orch::SongToolSpec* song = orch::findSongTool(e.tool);
            if (!song) {
                add(e.tool, "unknown", "no song tool '" + e.tool + "'");
                continue;
            }
            if (registry.find(e.tool)) add(e.tool, "name", "song tool '" + e.tool + "' shadows a registry tool");
            const std::string pname = providerToolName(e.tool);
            if (!validProviderName(pname)) add(e.tool, "name", "provider name '" + pname + "' is invalid");
            if (!names.insert(pname).second) add(e.tool, "name", "provider name '" + pname + "' is used twice");
            const auto rep = ai::checkProviderSchema(song->inputSchema);
            if (!rep.ok) add(e.tool, "schema", rep.problems.empty() ? std::string("unsupported schema") : rep.problems.front());
            for (const auto& f : identityFields())
                if (song->inputSchema["properties"].contains(f)) add(e.tool, "identity", "'" + e.tool + "' would let the model choose '" + f + "'");
            count(e, rep);
            continue;
        }
        const ToolSpec* spec = registry.find(e.tool);
        if (!spec) {
            add(e.tool, "unknown", "no tool '" + e.tool + "' in the in-app registry");
            continue;
        }
        const ToolAdmission a = classifyTool(*spec);
        if (a == ToolAdmission::Inadmissible) {
            add(e.tool, "inadmissible", "'" + e.tool + "' is not a read, analyze or propose tool for in-app roles");
            continue;
        }
        if (classOf(a) != e.cls)
            add(e.tool, "class", "'" + e.tool + "' is " + std::string(toolAdmissionName(a)) + ", the table says " +
                                     std::string(orch::toolClassName(e.cls)));
        const std::string pname = providerToolName(e.tool);
        if (!validProviderName(pname)) add(e.tool, "name", "provider name '" + pname + "' is invalid");
        if (!names.insert(pname).second) add(e.tool, "name", "provider name '" + pname + "' is used twice");
        auto projected = roleProjection(*spec, e.optional);
        if (!projected.ok()) {
            add(e.tool, "optional", projected.error().message);
            continue;
        }
        const auto rep = ai::checkProviderSchema(projected.value());
        if (!rep.ok) add(e.tool, "schema", rep.problems.empty() ? std::string("unsupported schema") : rep.problems.front());
        for (const auto& f : identityFields())
            if (projected.value()["properties"].contains(f)) add(e.tool, "identity", "'" + e.tool + "' would let the model choose '" + f + "'");
        count(e, rep);
    }
    for (const auto* c : {&wsCount, &ssCount}) {
        if (c->strict > ai::kMaxStrictTools) add("", "limits", "more than 20 strict tools");
        if (c->optional > ai::kMaxOptionalParameters) add("", "limits", std::to_string(c->optional) + " optional parameters exceed 24");
        if (c->unions > ai::kMaxUnionParameters) add("", "limits", std::to_string(c->unions) + " union-typed parameters exceed 16");
    }
}

// MG-1227: what song.read and song.history return under the statistics-only scope (see role_tools.h).
Json withoutNoteHints(const std::string& tool, const Json& result) {
    auto keep = [](const Json& from, std::initializer_list<const char*> keys) {
        Json out = Json::object();
        for (const char* k : keys)
            if (from.contains(k)) out[k] = from[k];
        return out;
    };
    if (tool == "song.read") return keep(result, {"branch", "revision", "plan_state", "summary"});
    Json rows = Json::array();
    for (const auto& r : result["history"]["revisions"].asArray()) rows.push(keep(r, {"id", "sequence", "author", "planState", "createdAt"}));
    Json out = Json::object();
    out["history"] = Json::object();
    out["history"]["revisions"] = rows;
    return out;
}

// MG-3601 (MG-3551): the chart text and names a song-bound tool returns, as a request may carry them. Multi-line
// chart text (text, a diff) through orch::plainChartText line by line; names, messages and fragments as one plain line.
std::string plainDiff(const std::string& diff) {
    std::vector<std::string> out;
    for (const auto& line : text::split(diff, '\n')) {
        if (line.rfind("@@", 0) == 0 || line.empty()) {
            out.push_back(line);
            continue;
        }
        if (line.rfind("---", 0) == 0 || line.rfind("+++", 0) == 0) {
            out.push_back(orch::plainChartName(line));
            continue;
        }
        const std::string body = orch::plainChartText(line.substr(1));
        if (body.empty() && !text::trim(line.substr(1)).empty()) continue;  // a comment line goes
        out.push_back(line.substr(0, 1) + body);
    }
    return text::join(out, "\n");
}
Json plainChartJson(const Json& v, const std::string& key = std::string()) {
    if (v.isString()) {
        const std::string& s = v.asString();
        if (key == "text") return Json(orch::plainChartText(s));
        if (key == "diff") return Json(plainDiff(s));
        for (const char* k : {"excerpt", "message", "mismatch", "lane_name", "name", "effect", "old", "new", "section", "title"})
            if (key == k) return Json(orch::plainChartName(s));
        return v;
    }
    if (v.isArray()) {
        Json a = Json::array();
        for (const auto& x : v.asArray()) a.push(plainChartJson(x, key));
        return a;
    }
    if (v.isObject()) {
        Json o = Json::object();
        for (const auto& [k, x] : v.asObject()) o[k] = plainChartJson(x, k);
        return o;
    }
    return v;
}

// The strict definition of a registry entry (the caller sets the handler).
ai::ClientTool registryClientTool(const ToolSpec& spec, const orch::RoleToolEntry& e) {
    ai::ClientTool t;
    t.definition.name = providerToolName(e.tool);
    t.definition.description = spec.description;
    // MG-3601: the role is offered chart.format_preview without input (the bound song); the wording says so.
    if (spec.name == "chart.format_preview")
        t.definition.description =
            "Lists, as a diff only, how the kept MG Chart of the song this task works on would look in its canonical form: the "
            "funk builder's lenient readings as named variants and whitespace normalisations, each with its line and byte span. "
            "The formatted text is proved to expand to the same score; a change that would alter the music is a proposal and "
            "is never applied. Takes no input. Read only.";
    else if (spec.name == "evaluate.critique_support")  // MG-2172: the facts come from the song this task works on
        t.definition.description =
            "Splits critique text into atomic statements and labels each supported, contradicted (number outside its stated "
            "precision, wrong locator or direction), unsupported (unknown metric or no matching fact) or not_checkable (taste, "
            "advice, listening), against facts measured from the song this task works on (registered metric values, its "
            "sections and the independent critic's findings). Returns the statement map, counts, an outcome and the text with "
            "contradicted and unsupported statements marked. Support by measured facts is not a judgement of musical quality. "
            "Read only; changes nothing.";
    else if (spec.name == "song.history")  // MG-4283: what a role is sent stays as it was
        t.definition.description = "Newest-first versions of a branch with author, reason and revision token. Read only.";
    else if (isSongBoundTool(spec.name))
        t.definition.description = text::replaceAll(spec.description, " (project_id from song.info)", "");
    if (spec.name == "chart.from_score")  // MG-4283: a role gets the chart text without its comments (plainChartJson)
        t.definition.description =
            text::replaceAll(t.definition.description, " Returns the person's stored chart text with its title and comments.", "");
    t.definition.inputSchema = roleProjection(spec, e.optional).value();
    t.definition.strict = true;
    return t;
}
}  // namespace

ToolRegistry inAppRegistry() {
    ToolRegistry r = builtinRegistry();
    registerSongWorkspaceTools(r);
    return r;
}

std::string_view toolAdmissionName(ToolAdmission a) {
    switch (a) {
        case ToolAdmission::Read: return "read";
        case ToolAdmission::Analyze: return "analyze";
        case ToolAdmission::Propose: return "propose";
        case ToolAdmission::Inadmissible: return "inadmissible";
    }
    return "inadmissible";
}

ToolAdmission classifyTool(const ToolSpec& spec) {
    if (containsForbiddenToken(spec.name)) return ToolAdmission::Inadmissible;
    // Tools of the stdio file workspace (projects opened from disk roots) are not for in-app tasks.
    for (const char* f : {"session_id", "project_id"}) {
        if (std::string_view(f) == "project_id" && isSongBoundTool(spec.name)) continue;  // MG-3601: the bridge binds it
        // MG-2172: an optional session field of a song-bound tool is never offered (strict projection keeps only listed
        // optional parameters), so the model cannot name a session.
        if (std::string_view(f) == "session_id" && isSongBoundTool(spec.name) && !requiresField(spec.inputSchema, f)) continue;
        if (requiresField(spec.inputSchema, f) || spec.inputSchema["properties"].contains(f)) return ToolAdmission::Inadmissible;
    }
    std::set<std::string> caps(spec.capabilities.begin(), spec.capabilities.end());
    switch (spec.sideEffect) {
        case SideEffect::ReadOnly: {
            if (caps.empty()) return ToolAdmission::Inadmissible;
            for (const auto& c : caps)
                if (c != "score.read" && c != "catalog.read" && c != "mgl.read") return ToolAdmission::Inadmissible;
            return caps.count("score.read") ? ToolAdmission::Read : ToolAdmission::Analyze;
        }
        case SideEffect::CandidateWrite:
            // chart.patch also reads the score it patches (MG-3601); no other capability is admitted.
            if (proposeAllowList().count(spec.name) && caps.count("candidate.write") &&
                std::all_of(caps.begin(), caps.end(), [](const std::string& c) { return c == "candidate.write" || c == "score.read"; }))
                return ToolAdmission::Propose;
            return ToolAdmission::Inadmissible;
        case SideEffect::ProjectMutation:
        case SideEffect::Export:
            return ToolAdmission::Inadmissible;
    }
    return ToolAdmission::Inadmissible;
}

std::string providerToolName(std::string_view mcpName) {
    std::string out(mcpName);
    std::replace(out.begin(), out.end(), '.', '_');
    return out;
}

Result<Json> strictProjection(const Json& inputSchema, const std::vector<std::string>& optional) {
    // Project like a nested object (required properties only), then add the listed optional parameters.
    std::set<std::string> required;
    for (const auto& r : inputSchema["required"].asArray()) required.insert(r.asString());
    for (const auto& o : optional) {
        if (!inputSchema["properties"].contains(o) || required.count(o))
            return Result<Json>::fail("mcp.roletools.optional", "'" + o + "' is not an optional parameter of this tool");
    }
    Json top = projectNode(inputSchema);
    for (const auto& o : optional) top["properties"][o] = projectNode(inputSchema["properties"][o]);
    return top;
}

bool isSongBoundTool(std::string_view name) {
    for (const char* t : kSongBoundTools)
        if (name == t) return true;
    return false;
}

Result<Json> roleProjection(const ToolSpec& spec, const std::vector<std::string>& optional) {
    Json schema = spec.inputSchema;
    if (isSongBoundTool(spec.name)) {  // the same schema without project_id, which the bridge fills in
        for (const auto& o : optional)
            if (o == "project_id") return Result<Json>::fail("mcp.roletools.optional", "'project_id' is bound by the bridge");
        if (schema["properties"].contains("project_id")) schema["properties"].mutObject().erase("project_id");
        Json req = Json::array();
        for (const auto& r : spec.inputSchema["required"].asArray())
            if (r.asString() != "project_id") req.push(r);
        schema["required"] = req;
    }
    // "parent.child": an optional property of a required object parameter (MG-3601: chart.patch's scope.placement).
    std::vector<std::string> top, nested;
    for (const auto& o : optional) (o.find('.') == std::string::npos ? top : nested).push_back(o);
    auto projected = strictProjection(schema, top);
    if (!projected.ok()) return projected;
    Json out = projected.value();
    for (const auto& n : nested) {
        const std::string parent = n.substr(0, n.find('.')), child = n.substr(n.find('.') + 1);
        const Json& p = schema["properties"][parent];
        bool childRequired = false;
        for (const auto& r : p["required"].asArray()) childRequired = childRequired || r.asString() == child;
        if (!requiresField(schema, parent) || !p["properties"].contains(child) || childRequired || child.find('.') != std::string::npos)
            return Result<Json>::fail("mcp.roletools.optional", "'" + n + "' is not an optional property of a required object parameter");
        out["properties"][parent]["properties"][child] = projectNode(p["properties"][child]);
    }
    return out;
}

std::vector<RoleToolIssue> validateRoleToolSets(const ToolRegistry& registry, const std::vector<orch::RoleToolSet>& sets) {
    std::vector<RoleToolIssue> issues;
    for (const auto& p : orch::roleToolSetProblems(sets)) issues.push_back({"", "", "core", p});
    for (const auto& s : sets) validateOne(registry, s, issues);
    return issues;
}

Result<BoundSongVersion> boundSongVersion(ws::WorkspaceService& song, std::string_view branch) {
    auto head = song.snapshot(branch);
    if (!head.ok()) {
        if (head.error().code == "ws.service.branch")
            return Result<BoundSongVersion>::fail("mcp.roletools.branch", "no branch named '" + std::string(branch.substr(0, 128)) + "'; no role tool was built");
        return head.error();
    }
    BoundSongVersion v;
    v.branch = head.value().branch.name;
    v.revision = head.value().revision.id.str();
    v.token = head.value().token.str();
    // MG-611: the song tools read the head version as a session snapshot (read only; propose_change is session-only).
    mgl::Project p;
    p.score = head.value().envelope.score;
    if (head.value().envelope.plan) p.plan = *head.value().envelope.plan;
    auto state = orch::CompositionState::create(std::move(p));
    if (state.ok()) v.snapshot = state.state->current();
    return v;
}

ai::ToolOutcome withReadNote(ai::ToolOutcome outcome, const BoundSongVersion& version) {
    if (!outcome.ok) return outcome;
    Json note = Json::object();
    note["branch"] = version.branch;
    note["revision"] = version.revision;
    auto parsed = Json::parse(outcome.content);
    Json out;
    if (parsed.ok() && parsed.value().isObject()) {
        out = parsed.value();
        out["read_from"] = note;
    } else {
        out = Json::object();
        out["read_from"] = note;
        out["result"] = outcome.content;
    }
    return {true, out.dump()};
}

// ---- MG-2464: lineage, missing operations, song binding ----

namespace {

// True when `token` is the token of a version of this song (any branch, newest 500 versions per branch).
bool versionOfThisSong(ws::WorkspaceService& song, const std::string& token) {
    auto branches = song.branches();
    if (!branches.ok()) return true;  // cannot tell: the registry's own checks decide
    for (const auto& b : branches.value()) {
        auto h = song.history(b.name, 500);
        if (!h.ok()) continue;
        for (const auto& r : h.value())
            if (r.token.str() == token) return true;
    }
    return false;
}

// The tracks the candidate at `revision` edits against its first parent. Without a revision (chart.patch keeps a
// candidate on main), the tracks are not computed: tracks [] with recorded = true.
ProposalLineage proposalLineage(ws::WorkspaceService& song, const std::string& tool, const std::string& revision, const std::string& proposal,
                                std::size_t callIndex) {
    ProposalLineage l;
    l.recorded = true;
    l.proposal = proposal;
    l.tool = tool;
    l.callIndex = static_cast<int>(callIndex);
    if (revision.empty()) return l;
    auto cand = song.snapshotAt(revision);
    if (!cand.ok() || cand.value().revision.parents.empty()) return l;
    auto diff = ws::diffVersions(song, cand.value().revision.parents.front().str(), revision);
    if (!diff.ok()) return l;
    std::map<StableId, LineageTrack> tracks;
    for (const auto& t : diff.value().tracks)
        tracks[t.track] = {t.track, t.name, t.kind == ws::DiffKind::Added ? "added" : t.kind == ws::DiffKind::Removed ? "removed" : "changed"};
    auto nameIn = [&](StableId id) {
        for (const auto& t : cand.value().envelope.score.tracks)
            if (t.id == id) return t.name;
        return std::string();
    };
    for (const auto& n : diff.value().notes)
        for (StableId id : {n.fromTrack, n.toTrack})
            if (id != 0 && !tracks.count(id)) tracks[id] = {id, nameIn(id), "changed"};
    for (auto& [id, t] : tracks) l.tracks.push_back(std::move(t));
    l.noop = l.tracks.empty() && diff.value().empty();
    return l;
}

std::string escapedToolName(std::string_view raw) {
    std::string out;
    for (unsigned char c : raw.substr(0, 64)) {
        if (std::isalnum(c) || c == '_' || c == '-') out += static_cast<char>(c);
        else {
            char buf[5];
            std::snprintf(buf, sizeof buf, "\\x%02X", c);
            out += buf;
        }
    }
    return out;
}

}  // namespace

Json lineageToJson(const ProposalLineage& l) {
    Json j = Json::object();
    j["recorded"] = l.recorded;
    Json tracks = Json::array();
    for (const auto& t : l.tracks) {
        Json x = Json::object();
        x["track"] = static_cast<std::int64_t>(t.track);
        x["name"] = t.name;
        x["change"] = t.change;
        tracks.push(std::move(x));
    }
    if (l.recorded) {
        j["proposal"] = l.proposal;
        j["call_index"] = l.callIndex;
        j["tool"] = l.tool;
        j["noop"] = l.noop;
    }
    j["tracks"] = tracks;
    return j;
}

ProposalLineage lineageFromJson(const Json& j) {
    ProposalLineage l;
    if (!j.isObject() || !j.contains("recorded") || !j["recorded"].isBool() || !j["recorded"].asBool()) return l;
    l.recorded = true;
    if (j.contains("proposal")) l.proposal = j["proposal"].asString();
    if (j.contains("call_index")) l.callIndex = static_cast<int>(j["call_index"].asInt());
    if (j.contains("tool")) l.tool = j["tool"].asString();
    if (j.contains("noop")) l.noop = j["noop"].asBool();
    if (j.contains("tracks") && j["tracks"].isArray())
        for (const auto& t : j["tracks"].asArray())
            l.tracks.push_back({static_cast<StableId>(t["track"].asInt()), t["name"].asString(), t["change"].asString()});
    return l;
}

std::vector<MissingOperation> missingOperations(const ToolRegistry& registry, std::string_view role, const ai::ToolLoopResult& loop) {
    std::vector<MissingOperation> out;
    const auto offered = orch::roleToolNames(role);
    for (const auto& e : loop.log) {
        if (e.executed || e.note.rfind("unknown tool", 0) != 0) continue;
        const std::string name = escapedToolName(e.tool);
        auto it = std::find_if(out.begin(), out.end(), [&](const MissingOperation& m) { return m.tool == name; });
        if (it != out.end()) {
            ++it->calls;
            continue;
        }
        if (out.size() >= kMaxMissingOperations) continue;
        MissingOperation m;
        m.role = std::string(role);
        m.tool = name;
        m.calls = 1;
        m.reason = "unknown";
        for (const ToolSpec* spec : registry.tools())
            if (providerToolName(spec->name) == e.tool) {
                const bool inSet = std::find(offered.begin(), offered.end(), spec->name) != offered.end();
                if (classifyTool(*spec) == ToolAdmission::Inadmissible) m.reason = "inadmissible";
                else if (!inSet) m.reason = "not_in_role_set";
                break;
            }
        out.push_back(std::move(m));
    }
    return out;
}

Json missingOperationsToJson(const std::vector<MissingOperation>& m) {
    Json a = Json::array();
    for (const auto& x : m) {
        Json j = Json::object();
        j["tool"] = x.tool;
        j["reason"] = x.reason;
        j["calls"] = x.calls;
        a.push(std::move(j));
    }
    return a;
}

std::vector<MissingOperation> missingOperationsFromJson(const Json& j) {
    std::vector<MissingOperation> out;
    if (!j.isArray()) return out;
    for (const auto& x : j.asArray()) out.push_back({std::string(), x["tool"].asString(), x["reason"].asString(), static_cast<int>(x["calls"].asInt())});
    return out;
}

Json roleToolRunJson(const RoleToolRun& run) {
    Json j = Json::object();
    Json proposals = Json::array();
    for (const auto& p : run.proposals) {
        Json x = Json::object();
        x["tool"] = p.tool;
        x["candidate_revision"] = p.candidateRevision;
        x["candidate_branch"] = p.candidateBranch;
        x["candidate_hash"] = p.candidateHash;
        x["base_revision"] = p.baseToken;
        x["lineage"] = lineageToJson(p.lineage);
        proposals.push(std::move(x));
    }
    j["proposals"] = proposals;
    j["missing_operations"] = missingOperationsToJson(run.missing);
    return j;
}

Result<std::vector<ai::ClientTool>> buildRoleClientTools(const ToolRegistry& registry, std::string_view role, ws::WorkspaceService& song,
                                                         RoleToolRun& run, orch::ContentScope scope, const RoleToolBinding& binding) {
    const orch::RoleToolSet* set = orch::roleToolSet(role);
    if (!set) return Result<std::vector<ai::ClientTool>>::fail("mcp.roletools.role", "unknown role '" + std::string(role) + "'");
    std::vector<RoleToolIssue> issues;
    validateOne(registry, *set, issues);
    if (!issues.empty())
        return Result<std::vector<ai::ClientTool>>::fail("mcp.roletools.invalid", issues.front().tool + ": " + issues.front().message);
    // MG-1955: one read of the bound head for both routes (main by default).
    auto boundResult = boundSongVersion(song, binding.branch);
    if (!boundResult.ok()) return boundResult.error();
    const BoundSongVersion bound = boundResult.value();
    const bool draft = bound.branch != "main";
    const std::string watched = draft ? bound.branch : std::string("main");
    run.mainToken = bound.token;
    run.boundBranch = bound.branch;
    run.readRevision = bound.revision;
    run.boundWorkspace = song.info().id.str();  // MG-2464
    const orch::SnapshotPtr snap = bound.snapshot;
    const std::string stopped = draft ? "mcp.roletools.draft_changed: the bound branch '" + bound.branch + "' changed during this run; no further tool calls"
                                      : std::string("mcp.roletools.main_changed: the main branch changed during this run; no further tool calls");
    const std::string changed = draft ? "mcp.roletools.draft_changed: the bound branch '" + bound.branch + "' changed during this run"
                                      : std::string("mcp.roletools.main_changed: the main branch changed during this run");
    const std::string readsFrom = draft ? "draft_branch" : "base";  // MG-1145 identity; MG-1955 draft binding
    auto guarded = [&song, &run, watched, stopped, changed](const std::string& name, const std::function<ai::ToolOutcome()>& call) -> ai::ToolOutcome {
        if (run.mainChanged) return {false, stopped};
        ai::ToolOutcome out = call();
        run.calls.push_back(name);
        auto after = song.snapshot(watched);
        if (!after.ok() || after.value().token.str() != run.mainToken) {
            run.mainChanged = true;
            return {false, changed};
        }
        return out;
    };
    std::vector<ai::ClientTool> tools;
    for (const auto& listed : orch::roleToolEntries(role, orch::ToolBinding::Workspace)) {
        const auto scoped = orch::entryUnderScope(listed, scope);  // MG-1227
        if (!scoped) continue;
        const orch::RoleToolEntry& e = *scoped;
        const std::string name = e.tool;
        if (e.source == orch::ToolSource::Song) {
            if (!snap) continue;  // the head cannot be read as a project: song tools are not offered
            orch::SongToolTarget target;
            target.snapshot = snap;
            target.role = std::string(role);
            target.scope = scope;
            const orch::SongToolSpec* songSpec = orch::findSongTool(name);
            ai::ClientTool t = orch::songClientTool(*songSpec, target);
            // MG-1145: core song tools have no registry version; their declared behaviour version is 1.
            t.identity = {"core_song_tool", name, 1, std::string(orch::toolClassName(songSpec->cls)), readsFrom};
            auto inner = t.handler;
            const bool note = draft && songSpec->cls != orch::ToolClass::Propose;  // MG-1955: name the revision read
            t.handler = [guarded, inner, name, note, bound](const Json& input) {
                auto out = guarded(name, [&] { return inner(input); });
                return note ? withReadNote(std::move(out), bound) : out;
            };
            tools.push_back(std::move(t));
            continue;
        }
        // MG-1955: tools that can read only main are not offered on a draft (song-bound tools; song.propose reads main's head).
        if (draft && (isSongBoundTool(name) || name == "song.propose")) continue;
        const ToolSpec* spec = registry.find(name);
        ai::ClientTool t = registryClientTool(*spec, e);
        // MG-1145: identity for the GEN census; score readers and proposals read the song's main head, the rest are
        // catalog/material tools with no song state.
        {
            const bool readsSong = std::find(spec->capabilities.begin(), spec->capabilities.end(), "score.read") != spec->capabilities.end() ||
                                   e.cls == orch::ToolClass::Propose;
            t.identity = {"registry", name, spec->version, std::string(orch::toolClassName(e.cls)), readsSong ? readsFrom : "stateless"};
        }
        const bool propose = e.cls == orch::ToolClass::Propose;
        // MG-1955: under a draft binding the branch-reading song tools read the bound branch (never the model's choice) and
        // their results name the revision read.
        const bool branchInput = draft && (name == "song.read" || name == "song.history");
        const bool note = draft && !propose &&
                          std::find(spec->capabilities.begin(), spec->capabilities.end(), "score.read") != spec->capabilities.end();
        t.handler = [&registry, &song, &run, name, propose, e, scope, watched, stopped, changed, branchInput, note, bound](const Json& offeredInput) -> ai::ToolOutcome {
            if (run.mainChanged) return {false, stopped};
            ToolContext ctx;  // fresh deadline per call; bound to the song workspace only
            ctx.songWorkspace = &song;
            ctx.aiRole = true;  // MG-3579: host controls are refused in the dispatch
            // MG-1227: only the offered optional parameters reach the registry (a withheld parameter is dropped even if a
            // loop without schema checks passed it through).
            Json input = offeredInput;
            if (isSongBoundTool(name)) {  // MG-3601: the bound song workspace, never the model's choice
                auto head = song.snapshot("main");
                if (!head.ok()) return {false, head.error().code + ": " + head.error().message};
                JsonObject copy = offeredInput.isObject() ? offeredInput.asObject() : JsonObject{};
                copy["project_id"] = Json(head.value().workspace.str());
                input = Json(std::move(copy));
            }
            if (offeredInput.isObject())
                for (const auto& [tool, param] : orch::kNoteEventParams)
                    if (name == tool && offeredInput.contains(param) &&
                        std::find(e.optional.begin(), e.optional.end(), std::string(param)) == e.optional.end()) {
                        JsonObject copy = offeredInput.asObject();  // a deep enough copy: the shared input is never changed
                        copy.erase(param);
                        input = Json(std::move(copy));
                    }
            if (branchInput) {
                JsonObject copy = input.isObject() ? input.asObject() : JsonObject{};
                copy["branch"] = Json(bound.branch);
                input = Json(std::move(copy));
            }
            // MG-2464: a proposal prepared against another song's version is refused before anything is staged.
            if (propose && input.isObject() && input.contains("base_revision") && input["base_revision"].isString() &&
                !versionOfThisSong(song, input["base_revision"].asString()))
                return {false, "mcp.roletools.song_mismatch: the base revision does not belong to the song this run is bound to; nothing was staged"};
            auto out = registry.call(name, input, ctx);  // validates the full registry schema
            if (!out) return {false, "unknown tool"};
            run.calls.push_back(name);
            auto after = song.snapshot(watched);
            if (!after.ok() || after.value().token.str() != run.mainToken) {
                run.mainChanged = true;
                return {false, changed};
            }
            if (propose && !out->isError && name == "chart.patch") {
                // A staged chart patch is one kept candidate on main (MG-3590); a refused patch is a result, not a proposal.
                const Json& s = out->structured;
                if (s["verdict"].asString() == "staged") {
                    run.proposals.push_back({name, std::string(), "main", s["candidate"].asString(), input["base_revision"].asString(), {}});
                    run.proposals.back().lineage = proposalLineage(song, name, std::string(), s["candidate"].asString(), run.calls.size() - 1);
                }
            } else if (propose && !out->isError) {
                const Json& s = out->structured;
                run.proposals.push_back({name, s["candidate_revision"].asString(), s["candidate_branch"].asString(), s["candidate_hash"].asString(),
                                         s["base_revision"].asString(), {}});
                run.proposals.back().lineage =
                    proposalLineage(song, name, s["candidate_revision"].asString(), s["candidate_revision"].asString(), run.calls.size() - 1);
            }
            if (isSongBoundTool(name) && name.rfind("chart.", 0) == 0)  // MG-3601: chart text and names as plain lines (MG-3551)
                return out->isError ? ai::ToolOutcome{false, orch::plainChartName(out->text.empty() ? out->structured.dump() : out->text)}
                                    : ai::ToolOutcome{true, plainChartJson(out->structured).dump()};
            if (scope == orch::ContentScope::StatisticsOnly && (name == "song.read" || name == "song.history")) {
                ai::ToolOutcome hinted = out->isError ? ai::ToolOutcome{false, "the song version could not be read"}
                                                      : ai::ToolOutcome{true, withoutNoteHints(name, out->structured).dump()};
                return note ? withReadNote(std::move(hinted), bound) : hinted;
            }
            ai::ToolOutcome plain{!out->isError, out->text.empty() ? out->structured.dump() : out->text};
            return note ? withReadNote(std::move(plain), bound) : plain;
        };
        if (scope == orch::ContentScope::StatisticsOnly && name == "song.history")
            t.definition.description = "Newest-first versions with author and time. This task shares statistics only: the typed reasons are left out. Read only.";
        if (scope == orch::ContentScope::StatisticsOnly && name == "song.read")
            t.definition.description = "The current version: revision id, plan state and a track summary (names and note counts). Read only.";
        tools.push_back(std::move(t));
    }
    return tools;
}

orch::RegistryToolResolver registryToolResolver(const ToolRegistry& registry) {
    return [&registry](const orch::RoleToolEntry& e) -> std::optional<ai::ClientTool> {
        if (e.source != orch::ToolSource::Registry) return std::nullopt;
        const ToolSpec* spec = registry.find(e.tool);
        if (!spec) return std::nullopt;
        const ToolAdmission a = classifyTool(*spec);
        // Session binding: material and catalog tools only (no song workspace, no propose through the registry).
        if (a != ToolAdmission::Analyze || e.cls != orch::ToolClass::Analyze) return std::nullopt;
        if (isSongBoundTool(e.tool) || !roleProjection(*spec, e.optional).ok()) return std::nullopt;  // bound tools need the workspace
        ai::ClientTool t = registryClientTool(*spec, e);
        const std::string name = e.tool;
        t.handler = [&registry, name](const Json& input) -> ai::ToolOutcome {
            ToolContext ctx;  // no song workspace, no session: the tool only computes from its arguments
            ctx.aiRole = true;  // MG-3579
            auto out = registry.call(name, input, ctx);
            if (!out) return {false, "unknown tool"};
            return {!out->isError, out->text.empty() ? out->structured.dump() : out->text};
        };
        return t;
    };
}

}  // namespace mg::mcp
