// Per-role MCP tool sets (MG-361; v2 by MG-611). See include/midigenesis/orchestration/role_tools.h,
// specs/361-mg-361-role-context/contracts/role-context.md and tests/resources/generated/engineering/rounds/round4/role-toolsets.md (generated, with the rationale per role).
// The sets are a documented starting point. MG-375 measured only that real models call read/analyze tools when asked to
// check their draft (Claude 520, Qwen 391 tool calls; all windows merged) and the tool turns' token cost (MG-2220).
// No musical benefit of tool use was measured, so none is claimed for these sets.
#include "midigenesis/orchestration/role_tools.h"

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/song_tools.h"

namespace mg::orch {

namespace {
using C = ToolClass;
using Av = ToolAvailability;
// Registry tools (validated against the in-app MCP registry).
RoleToolEntry A(std::string t, std::vector<std::string> opt = {}) { return {std::move(t), C::Analyze, std::move(opt), ToolSource::Registry, Av::Both}; }
// Registry song-workspace tools exist only in the workspace binding (they need an MCP song workspace).
RoleToolEntry wsRead() { return {"song.read", C::Read, {"include_score"}, ToolSource::Registry, Av::WorkspaceOnly}; }
RoleToolEntry wsHistory() { return {"song.history", C::Read, {}, ToolSource::Registry, Av::WorkspaceOnly}; }
RoleToolEntry wsPropose() { return {"song.propose", C::Propose, {"reason"}, ToolSource::Registry, Av::WorkspaceOnly}; }
// MG-3601: song-bound registry chart tools. Their project_id names the song workspace the bridge binds and fills
// in (mcp/role_tools.h), so they exist only in the workspace binding and the model never chooses a project.
RoleToolEntry wsBound(std::string t) { return {std::move(t), C::Analyze, {}, ToolSource::Registry, Av::WorkspaceOnly}; }
RoleToolEntry wsChartPatch() { return {"chart.patch", C::Propose, {"scope.placement", "scope.iteration"}, ToolSource::Registry, Av::WorkspaceOnly}; }
// Core song tools: class and availability from the spec.
RoleToolEntry S(const char* name) {
    const SongToolSpec* s = findSongTool(name);
    return {name, s ? s->cls : C::Read, {}, ToolSource::Song, s ? s->availability : Av::Both};
}
RoleToolEntry check() { return S(kDraftCheckTool); }
RoleToolEntry proposeChange() { return S(kSessionProposeTool); }

std::vector<RoleToolSet> buildSets() {
    return {
        // ---- planning: song shape and plan, arrangement/MGL tools, plan or patch proposals ----
        // MG-3601 (owner decision 99, design v2): the six chart tools replace arrangement.templates,
        // harmony.progression and mgl.validate (chart.check takes its place); no benefit is claimed until measured (E5).
        {"lead_composer",
         {S("song.summary"), S("song.sections"), S("song.plan"), S("song.metrics"), A("arrangement.sections", {"template", "spec"}),
          A("guide.read"), A("chart.check"), S("chart.read"), S("lane.info"), wsBound("chart.format_preview"), wsBound("chart.from_score"),
          wsChartPatch(), check(), proposeChange(), wsRead(), wsPropose()}},
        // ---- generation: domain reads, the domain's generation tools (material only), measurement, check, propose ----
        {"music_theorist",
         {S("song.summary"), S("song.harmony"), S("song.plan"), S("song.metrics"), A("harmony.substitute"), A("harmony.voicing"),
          A("harmony.cadence"), A("harmony.modulation"), A("guide.read"), check(), proposeChange(), wsRead(), wsPropose()}},
        {"melody_specialist",
         {S("song.summary"), S("song.notes"), S("song.harmony"), S("song.motifs"), S("song.plan"), A("melody.motif", {"bars", "length"}),
          A("melody.phrase", {"bars_each"}), A("melody.vary"), A("melody.constrained", {"bars"}), A("generator.melody", {"bars"}),
          S("song.metrics"), check(), proposeChange(), wsRead(), wsPropose()}},
        {"harmony_specialist",
         {S("song.summary"), S("song.harmony"), S("song.plan"), A("harmony.progression", {"bars", "style", "cadence"}), A("harmony.substitute"),
          A("harmony.voicing"), A("harmony.cadence"), A("harmony.modulation"), A("generator.chords", {"bars"}), S("song.metrics"), check(),
          proposeChange(), wsRead(), wsPropose()}},
        {"rhythm_specialist",
         {S("song.summary"), S("song.notes"), S("song.sections"), S("song.plan"), A("rhythm.drums", {"bars", "style"}), A("rhythm.fill", {"bars"}),
          A("rhythm.groove", {"template"}), A("rhythm.accent"), A("rhythm.polyrhythm"), S("song.metrics"), check(), proposeChange(), wsRead(),
          wsPropose()}},
        {"bass_specialist",
         {S("song.summary"), S("song.notes"), S("song.harmony"), S("song.plan"), A("generator.bass", {"bars", "chords", "strategy"}),
          A("harmony.voicing"), A("rhythm.groove", {"template"}), S("song.metrics"), check(), proposeChange(), wsRead(), wsPropose()}},
        {"percussion_specialist",
         {S("song.summary"), S("song.notes"), S("song.sections"), S("song.plan"), A("rhythm.drums", {"bars", "style", "energy"}),
          A("rhythm.fill", {"bars"}), A("generator.drums", {"bars"}), A("rhythm.polyrhythm"), S("song.metrics"), check(), proposeChange(), wsRead(),
          wsPropose()}},
        {"counterpoint_specialist",
         {S("song.summary"), S("song.notes"), S("song.harmony"), S("song.plan"), A("melody.counterpoint"), A("harmony.voicing"), S("song.metrics"),
          check(), proposeChange(), wsRead(), wsPropose()}},
        {"orchestrator",
         {S("song.summary"), S("song.sections"), S("song.plan"), A("arrangement.templates"), A("arrangement.sections", {"template"}),
          A("generator.arpeggio", {"bars", "chords"}), A("harmony.voicing"), S("song.metrics"), check(), proposeChange(), wsRead(), wsPropose()}},
        {"expression_specialist",
         {S("song.summary"), S("song.notes"), S("song.plan"), A("rhythm.accent"), A("rhythm.groove", {"template", "amount"}), S("song.metrics"),
          check(), proposeChange(), wsRead(), wsPropose()}},
        {"transition_specialist",
         {S("song.summary"), S("song.sections"), S("song.notes"), S("song.plan"), A("arrangement.transition", {"bars", "kind"}),
          A("rhythm.fill", {"bars"}), A("harmony.modulation"), S("song.metrics"), check(), proposeChange(), wsRead(), wsPropose()}},
        // ---- planning (form and genre) ----
        {"form_specialist",
         {S("song.summary"), S("song.sections"), S("song.plan"), A("arrangement.sections", {"template", "spec"}), A("arrangement.templates"),
          A("mgl.validate"), A("mgl.format"), check(), proposeChange(), wsRead(), wsPropose()}},
        {"genre_specialist",
         {S("song.summary"), S("song.plan"), S("song.metrics"), A("arrangement.templates"), A("engines.search", {"query", "role"}),
          A("generator.describe"), check(), proposeChange(), wsRead(), wsPropose()}},
        // ---- analysis: reads and measurement, never propose ----
        {"independent_critic",
         {S("song.summary"), S("song.sections"), S("song.notes"), S("song.harmony"), S("song.motifs"), S("song.metrics"),
          A("metrics.catalog", {"family"}), A("guide.read"), check(), wsHistory(),
          // MG-2172: the critique-support check (song-bound, on the song this task works on) and the MGL grammar; no
          // benefit is claimed for either until it is measured (MG-375 rule).
          {"evaluate.critique_support", C::Read, {}, ToolSource::Registry, Av::WorkspaceOnly}, A("mgl.grammar", {"code"})}},
        {"revision_specialist", {}},  // never consults a provider
        {"harmonic_analyst",
         {S("song.summary"), S("song.harmony"), S("song.notes"), S("song.metrics"), A("metrics.catalog", {"family"}), A("guide.read"), check()}},
        {"rhythmic_analyst",
         {S("song.summary"), S("song.notes"), S("song.sections"), S("song.metrics"), A("metrics.catalog", {"family"}), A("rhythm.accent"), check()}},
        {"mix_texture_reviewer",
         {S("song.summary"), S("song.sections"), S("song.notes"), S("song.metrics"), A("metrics.catalog", {"family"}), A("arrangement.templates"),
          check()}},
        {"reviewer", {}},     // never consults a provider
        {"coordinator", {}},  // never consults a provider
    };
}

struct KindRow {
    const char* role;
    RoleToolKind kind;
};
constexpr KindRow kKinds[] = {
    {"lead_composer", RoleToolKind::Planning},          {"music_theorist", RoleToolKind::Generation},
    {"melody_specialist", RoleToolKind::Generation},    {"harmony_specialist", RoleToolKind::Generation},
    {"rhythm_specialist", RoleToolKind::Generation},    {"bass_specialist", RoleToolKind::Generation},
    {"percussion_specialist", RoleToolKind::Generation}, {"counterpoint_specialist", RoleToolKind::Generation},
    {"orchestrator", RoleToolKind::Generation},         {"expression_specialist", RoleToolKind::Generation},
    {"transition_specialist", RoleToolKind::Generation}, {"form_specialist", RoleToolKind::Planning},
    {"genre_specialist", RoleToolKind::Planning},       {"independent_critic", RoleToolKind::Analysis},
    {"revision_specialist", RoleToolKind::Offline},     {"harmonic_analyst", RoleToolKind::Analysis},
    {"rhythmic_analyst", RoleToolKind::Analysis},       {"mix_texture_reviewer", RoleToolKind::Analysis},
    {"reviewer", RoleToolKind::Offline},                {"coordinator", RoleToolKind::Offline},
};
}  // namespace

std::string_view toolClassName(ToolClass c) {
    switch (c) {
        case C::Read: return "read";
        case C::Analyze: return "analyze";
        case C::Propose: return "propose";
    }
    return "read";
}

std::optional<ToolClass> toolClassFromName(std::string_view name) {
    for (auto c : {C::Read, C::Analyze, C::Propose})
        if (toolClassName(c) == name) return c;
    return std::nullopt;
}

std::string_view contentScopeName(ContentScope s) { return s == ContentScope::StatisticsOnly ? "statistics_only" : "literal_notes"; }

std::optional<ContentScope> contentScopeFromName(std::string_view name) {
    if (name == "literal_notes" || name == "literal-notes") return ContentScope::LiteralNotes;
    if (name == "statistics_only" || name == "statistics-only") return ContentScope::StatisticsOnly;
    return std::nullopt;
}

bool isNoteEventTool(std::string_view tool) {
    for (const char* t : kNoteEventTools)
        if (tool == t) return true;
    return false;
}

bool isWithheldTool(std::string_view tool) {
    for (const char* t : kFullScoreTools)
        if (tool == t) return true;
    for (const char* t : kChartTextTools)
        if (tool == t) return true;
    return isNoteEventTool(tool);
}

std::optional<RoleToolEntry> entryUnderScope(const RoleToolEntry& e, ContentScope scope) {
    if (scope == ContentScope::LiteralNotes) return e;
    if (isWithheldTool(e.tool)) return std::nullopt;
    RoleToolEntry out = e;
    for (const auto& [tool, param] : kNoteEventParams)
        if (out.tool == tool) out.optional.erase(std::remove(out.optional.begin(), out.optional.end(), std::string(param)), out.optional.end());
    return out;
}

std::string_view roleToolKindName(RoleToolKind k) {
    switch (k) {
        case RoleToolKind::Planning: return "planning";
        case RoleToolKind::Generation: return "generation";
        case RoleToolKind::Analysis: return "analysis";
        case RoleToolKind::Offline: return "offline";
    }
    return "offline";
}

std::optional<RoleToolKind> roleToolKind(std::string_view role) {
    for (const auto& r : kKinds)
        if (role == r.role) return r.kind;
    return std::nullopt;
}

std::string_view toolSourceName(ToolSource s) { return s == ToolSource::Song ? "song" : "registry"; }

std::string_view toolAvailabilityName(ToolAvailability a) {
    switch (a) {
        case Av::Both: return "both";
        case Av::WorkspaceOnly: return "workspace";
        case Av::SessionOnly: return "session";
    }
    return "both";
}

bool availableIn(ToolAvailability a, ToolBinding b) {
    if (a == Av::Both) return true;
    return (a == Av::WorkspaceOnly) == (b == ToolBinding::Workspace);
}

const std::vector<RoleToolSet>& roleToolSets() {
    static const std::vector<RoleToolSet> sets = buildSets();
    return sets;
}

const RoleToolSet* roleToolSet(std::string_view role) {
    for (const auto& s : roleToolSets())
        if (s.role == role) return &s;
    return nullptr;
}

std::vector<std::string> roleToolNames(std::string_view role) {
    std::vector<std::string> out;
    if (const auto* s = roleToolSet(role))
        for (const auto& e : s->tools) out.push_back(e.tool);
    return out;
}

std::vector<std::string> everyRoleToolName() {
    std::set<std::string> names;
    for (const auto& s : roleToolSets())
        for (const auto& e : s.tools) names.insert(e.tool);
    return {names.begin(), names.end()};
}

std::vector<RoleToolEntry> roleToolEntries(std::string_view role, ToolBinding binding) {
    std::vector<RoleToolEntry> out;
    if (const auto* s = roleToolSet(role))
        for (const auto& e : s->tools)
            if (availableIn(e.availability, binding)) out.push_back(e);
    return out;
}

std::vector<std::string> roleToolSetProblems(const std::vector<RoleToolSet>& sets) {
    std::vector<std::string> out;
    std::set<std::string> seen;
    for (const auto& s : sets) {
        const RoleProfile* p = findRoleProfile(s.role);
        const auto kind = roleToolKind(s.role);
        if (!p || !kind) {
            out.push_back("unknown role '" + s.role + "'");
            continue;
        }
        if (!seen.insert(s.role).second) out.push_back("role '" + s.role + "' is listed twice");
        if (s.tools.size() > kMaxRoleTools) out.push_back("role '" + s.role + "' lists more than 16 tools");
        if (!p->mayUseProvider && !s.tools.empty()) out.push_back("role '" + s.role + "' never consults a provider and must have no tools");
        const bool proposer = *kind == RoleToolKind::Planning || *kind == RoleToolKind::Generation;
        if (proposer && !p->proposesChanges) out.push_back("role '" + s.role + "' is a " + std::string(roleToolKindName(*kind)) + " role but does not propose changes");
        std::set<std::string> names;
        bool hasCheck = false, hasSessionRead = false, hasSessionPropose = false;
        for (const auto& e : s.tools) {
            if (!names.insert(e.tool).second) out.push_back("role '" + s.role + "' lists '" + e.tool + "' twice");
            if (e.cls == C::Propose && (!p->proposesChanges || !proposer))
                out.push_back("role '" + s.role + "' does not propose changes but lists the propose tool '" + e.tool + "'");
            if (e.source == ToolSource::Song) {
                const SongToolSpec* spec = findSongTool(e.tool);
                if (!spec) out.push_back("role '" + s.role + "' lists the unknown song tool '" + e.tool + "'");
                else if (spec->cls != e.cls || spec->availability != e.availability)
                    out.push_back("role '" + s.role + "' declares '" + e.tool + "' with another class or availability than the song tool");
                if (!e.optional.empty()) out.push_back("role '" + s.role + "' lists optional parameters for the strict song tool '" + e.tool + "'");
            }
            hasCheck = hasCheck || e.tool == kDraftCheckTool;
            if (availableIn(e.availability, ToolBinding::Session)) {
                hasSessionRead = hasSessionRead || (e.cls == C::Read && e.tool != kDraftCheckTool);
                hasSessionPropose = hasSessionPropose || e.cls == C::Propose;
            }
        }
        if (p->mayUseProvider) {
            if (!hasCheck) out.push_back("role '" + s.role + "' has no draft check (" + std::string(kDraftCheckTool) + ")");
            if (!hasSessionRead) out.push_back("role '" + s.role + "' has no tool that reads the current song");
            if (proposer && !hasSessionPropose) out.push_back("role '" + s.role + "' cannot propose in a composer session");
        }
    }
    for (const auto& p : builtinRoleProfiles())
        if (!seen.count(p.id)) out.push_back("role '" + p.id + "' has no tool set");
    return out;
}

Json roleToolSetsToJson() {
    Json j = Json::object();
    j["schema"] = Json(kRoleToolsSchema);
    j["version"] = Json(kRoleToolSetVersion);
    Json roles = Json::array();
    for (const auto& s : roleToolSets()) {
        Json r = Json::object();
        r["role"] = Json(s.role);
        r["kind"] = Json(roleToolKindName(roleToolKind(s.role).value_or(RoleToolKind::Offline)));
        Json tools = Json::array();
        for (const auto& e : s.tools) {
            Json t = Json::object();
            t["tool"] = Json(e.tool);
            t["class"] = Json(toolClassName(e.cls));
            t["source"] = Json(toolSourceName(e.source));
            t["availability"] = Json(toolAvailabilityName(e.availability));
            Json opt = Json::array();
            for (const auto& o : e.optional) opt.push(Json(o));
            t["optional"] = opt;
            tools.push(t);
        }
        r["tools"] = tools;
        roles.push(r);
    }
    j["roles"] = roles;
    return j;
}

}  // namespace mg::orch
