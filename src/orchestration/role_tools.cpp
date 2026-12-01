// Per-role MCP tool sets (MG-361). See include/midigenesis/orchestration/role_tools.h and
// docs/round3/research/mg-361-role-context.md. The sets are a documented starting point; their benefit is a
// hypothesis until MG-375 compares plan-only with tool-use runs.
#include "midigenesis/orchestration/role_tools.h"

#include <set>

#include "midigenesis/orchestration/role.h"

namespace mg::orch {

namespace {
using C = ToolClass;
RoleToolEntry R(std::string t, std::vector<std::string> opt = {}) { return {std::move(t), C::Read, std::move(opt)}; }
RoleToolEntry A(std::string t, std::vector<std::string> opt = {}) { return {std::move(t), C::Analyze, std::move(opt)}; }
RoleToolEntry P() { return {"song.propose", C::Propose, {"reason"}}; }
RoleToolEntry readScore() { return R("song.read", {"include_score"}); }

std::vector<RoleToolSet> buildSets() {
    return {
        {"lead_composer",
         {R("song.info"), readScore(), R("song.history"), A("arrangement.templates"), A("arrangement.sections", {"template", "spec"}),
          A("harmony.progression", {"bars", "style"}), A("mgl.validate"), A("guide.read"), P()}},
        {"music_theorist",
         {readScore(), A("harmony.substitute"), A("harmony.voicing"), A("harmony.cadence"), A("harmony.modulation"), A("guide.read"), P()}},
        {"melody_specialist",
         {readScore(), A("melody.motif", {"bars", "length"}), A("melody.phrase", {"bars_each"}), A("melody.vary"), A("melody.constrained", {"bars"}),
          A("generator.melody", {"bars"}), P()}},
        {"harmony_specialist",
         {readScore(), A("harmony.progression", {"bars", "style", "cadence"}), A("harmony.substitute"), A("harmony.voicing"),
          A("harmony.cadence"), A("harmony.modulation"), A("generator.chords", {"bars"}), P()}},
        {"rhythm_specialist",
         {readScore(), A("rhythm.drums", {"bars", "style"}), A("rhythm.fill", {"bars"}), A("rhythm.groove", {"template"}), A("rhythm.accent"),
          A("rhythm.polyrhythm"), P()}},
        {"bass_specialist",
         {readScore(), A("generator.bass", {"bars", "chords", "strategy"}), A("harmony.voicing"), A("rhythm.groove", {"template"}), P()}},
        {"percussion_specialist",
         {readScore(), A("rhythm.drums", {"bars", "style", "energy"}), A("rhythm.fill", {"bars"}), A("generator.drums", {"bars"}),
          A("rhythm.polyrhythm"), P()}},
        {"counterpoint_specialist", {readScore(), A("melody.counterpoint"), A("harmony.voicing"), P()}},
        {"orchestrator",
         {readScore(), A("arrangement.templates"), A("arrangement.sections", {"template"}), A("generator.arpeggio", {"bars", "chords"}),
          A("harmony.voicing"), P()}},
        {"expression_specialist", {readScore(), A("rhythm.accent"), A("rhythm.groove", {"template", "amount"}), P()}},
        {"transition_specialist",
         {readScore(), A("arrangement.transition", {"bars", "kind"}), A("rhythm.fill", {"bars"}), A("harmony.modulation"), P()}},
        {"form_specialist",
         {R("song.read"), A("arrangement.sections", {"template", "spec"}), A("arrangement.templates"), A("mgl.validate"), A("mgl.format"), P()}},
        {"genre_specialist", {R("song.read"), A("arrangement.templates"), A("engines.search", {"query", "role"}), A("generator.describe"), P()}},
        {"independent_critic", {R("song.read"), R("song.history"), A("metrics.catalog", {"family"}), A("guide.read")}},
        {"revision_specialist", {}},  // never consults a provider
        {"harmonic_analyst", {R("song.read"), A("metrics.catalog", {"family"}), A("harmony.voicing"), A("guide.read")}},
        {"rhythmic_analyst", {R("song.read"), A("metrics.catalog", {"family"}), A("rhythm.accent")}},
        {"mix_texture_reviewer", {R("song.read"), A("metrics.catalog", {"family"}), A("arrangement.templates")}},
        {"reviewer", {}},     // never consults a provider
        {"coordinator", {}},  // never consults a provider
    };
}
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

std::vector<std::string> roleToolSetProblems(const std::vector<RoleToolSet>& sets) {
    std::vector<std::string> out;
    std::set<std::string> seen;
    for (const auto& s : sets) {
        const RoleProfile* p = findRoleProfile(s.role);
        if (!p) {
            out.push_back("unknown role '" + s.role + "'");
            continue;
        }
        if (!seen.insert(s.role).second) out.push_back("role '" + s.role + "' is listed twice");
        if (s.tools.size() > kMaxRoleTools) out.push_back("role '" + s.role + "' lists more than 12 tools");
        if (!p->mayUseProvider && !s.tools.empty()) out.push_back("role '" + s.role + "' never consults a provider and must have no tools");
        std::set<std::string> names;
        for (const auto& e : s.tools) {
            if (!names.insert(e.tool).second) out.push_back("role '" + s.role + "' lists '" + e.tool + "' twice");
            if (e.cls == C::Propose && !p->proposesChanges)
                out.push_back("role '" + s.role + "' does not propose changes but lists the propose tool '" + e.tool + "'");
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
        Json tools = Json::array();
        for (const auto& e : s.tools) {
            Json t = Json::object();
            t["tool"] = Json(e.tool);
            t["class"] = Json(toolClassName(e.cls));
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
