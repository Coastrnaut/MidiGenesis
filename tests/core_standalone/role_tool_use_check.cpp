// MG-611 Qt-free check: role tool sets v2 (kinds, admissibility, limits per binding), the song tools, the tool-use
// prompt guidance, and the tool path of askProvider and the coordinator: tool-capable provider + tools on -> bounded
// tool loop; tools off, no tool use or too little budget -> the single request; budget refusal mid-loop sends nothing
// further; cancellation stops the loop; a propose call becomes a staged session proposal (nothing applied); locked
// material is refused; analysis roles cannot propose. Scripted mock providers only - no real or paid provider request.
// `role_tool_use_check --json` prints the table JSON for `mg_repo_check role-toolsets-doc` (core.role_toolsets_doc). Links mg_mcp (registry resolver).
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Tool check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mgl::Project project(bool lockBass = false) {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    if (lockBass)
        for (auto& t : p.score.tracks)
            if (t.name == "BASS") t.locked = true;
    return p;
}

Json parse(const std::string& s) { return Json::parse(s).value(); }
ai::StructuredResponse toolUse(std::vector<ai::ToolCall> calls) {
    ai::StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {10, 5, 0, 0, true};
    return r;
}
ai::StructuredResponse endTurn(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {20, 7, 0, 0, true};
    return r;
}
const std::string kPatch = R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})";
Json proposeInput(const std::string& reason = "warmer bass program") {
    Json j = Json::object();
    j["kind"] = Json("transaction");
    j["change"] = Json(kPatch);
    j["reason"] = Json(reason);
    return j;
}
Json checkInput() {
    Json j = Json::object();
    j["kind"] = Json("transaction");
    j["draft"] = Json(kPatch);
    j["family"] = Json("pitch");
    return j;
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = "You are the harmony specialist. Answer with one JSON object.";
    r.turns = {{"user", "Improve the harmony.", {}, {}}};
    r.maxTokens = 400;
    return r;
}
ai::ProviderCapabilities noTools() {
    auto c = ai::localCompatibleCapabilities(false);
    c.toolUse = false;
    return c;
}
std::set<std::string> toolNamesOf(const ai::StructuredRequest& r) {
    std::set<std::string> s;
    for (const auto& t : r.tools) s.insert(t.name);
    return s;
}

// MG-4554: keeps every request it is sent.
class RecordingProvider : public ai::ScriptedModelProvider {
public:
    using ScriptedModelProvider::ScriptedModelProvider;
    std::vector<ai::StructuredRequest> seen;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        return ScriptedModelProvider::send(req);
    }
};
ai::StructuredResponse withOutput(ai::StructuredResponse r, std::int64_t outputTokens, bool reported = true) {
    r.usage.outputTokens = outputTokens;
    r.usage.reported = reported;
    return r;
}

// Sets a flag on its first send (the person cancels while the first turn is in flight).
class CancellingProvider : public ai::ScriptedModelProvider {
public:
    CancellingProvider(std::shared_ptr<std::atomic<bool>> flag, std::vector<ai::StructuredResponse> script)
        : ScriptedModelProvider("qwen-mock", ai::localCompatibleCapabilities(false), std::move(script)), flag_(std::move(flag)) {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        flag_->store(true);
        return ScriptedModelProvider::send(req);
    }

private:
    std::shared_ptr<std::atomic<bool>> flag_;
};
}  // namespace

MG_TEST_MAIN_ARGS(role_tool_use_check, int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--json") == 0) {
        std::printf("%s\n", roleToolSetsToJson().dump().c_str());
        return 0;
    }
    const auto registry = mcp::inAppRegistry();

    // ---- table v2: kinds, rules, admissibility, limits per binding ----
    static_assert(kRoleToolSetVersion == 2);
    static_assert(kMaxRoleTools == 16);
    check(roleToolSetProblems(roleToolSets()).empty(), "core rules hold");
    const auto issues = mcp::validateRoleToolSets(registry);
    for (const auto& i : issues) std::printf("issue %s %s %s: %s\n", i.role.c_str(), i.tool.c_str(), i.code.c_str(), i.message.c_str());
    check(issues.empty(), "every set validates against the in-app registry");
    int withTools = 0;
    for (const auto& p : builtinRoleProfiles()) {
        const auto kind = roleToolKind(p.id);
        check(kind.has_value(), "every role has a kind");
        const auto* set = roleToolSet(p.id);
        check(set != nullptr, "every role has a set");
        if (!kind || !set) continue;
        check((*kind == RoleToolKind::Offline) == !p.mayUseProvider, "offline kind iff no provider");
        if (!p.mayUseProvider) {
            check(set->tools.empty(), "offline roles have no tools");
            continue;
        }
        ++withTools;
        check(!set->tools.empty() && set->tools.size() <= kMaxRoleTools, "1..16 tools");
        bool propose = false, draft = false, read = false;
        for (const auto& e : roleToolEntries(p.id, ToolBinding::Session)) {
            propose = propose || e.cls == ToolClass::Propose;
            draft = draft || e.tool == kDraftCheckTool;
            read = read || (e.cls == ToolClass::Read && e.tool != kDraftCheckTool);
        }
        check(draft && read, "draft check and a read tool in the session binding");
        const bool proposer = *kind == RoleToolKind::Planning || *kind == RoleToolKind::Generation;
        check(propose == proposer, "propose exactly for planning and generation roles");
        check(roleToolEntries(p.id, ToolBinding::Session).size() <= 20 && roleToolEntries(p.id, ToolBinding::Workspace).size() <= 20,
              "at most 20 strict tools per binding");
    }
    check(withTools == 17, "17 provider roles have tools");
    for (const char* r : {"melody_specialist", "harmony_specialist", "rhythm_specialist", "bass_specialist", "percussion_specialist"}) {
        int material = 0;
        for (const auto& e : roleToolEntries(r, ToolBinding::Session)) material += e.cls == ToolClass::Analyze ? 1 : 0;
        check(material >= 2, "generation roles have generation tools");
    }
    for (const char* r : {"independent_critic", "harmonic_analyst", "rhythmic_analyst", "mix_texture_reviewer"}) {
        const auto names = roleToolNames(r);
        check(std::find(names.begin(), names.end(), "song.metrics") != names.end(), "analysis roles measure");
    }
    // Rules catch drift.
    {
        auto broken = roleToolSets();
        for (auto& s : broken)
            if (s.role == "independent_critic") s.tools.push_back({kSessionProposeTool, ToolClass::Propose, {}, ToolSource::Song, ToolAvailability::SessionOnly});
            else if (s.role == "harmony_specialist") s.tools.erase(s.tools.begin() + 10);  // the draft check
            else if (s.role == "melody_specialist") s.tools.push_back({"song.nope", ToolClass::Read, {}, ToolSource::Song, ToolAvailability::Both});
        check(roleToolSetProblems(broken).size() >= 3, "rules report propose, missing check and unknown song tool");
        std::vector<RoleToolSet> bad = {{"bass_specialist", {{"export.midi", ToolClass::Analyze, {}, ToolSource::Registry, ToolAvailability::Both}}}};
        bool inadmissible = false;
        for (const auto& i : mcp::validateRoleToolSets(registry, bad)) inadmissible = inadmissible || i.code == "inadmissible";
        check(inadmissible, "export tools stay inadmissible");
    }
    {
        const auto resolve = mcp::registryToolResolver(registry);
        check(!resolve({"export.midi", ToolClass::Analyze, {}, ToolSource::Registry, ToolAvailability::Both}), "resolver refuses export");
        check(!resolve({"song.propose", ToolClass::Propose, {}, ToolSource::Registry, ToolAvailability::WorkspaceOnly}), "resolver refuses propose");
        check(!resolve({"song.read", ToolClass::Read, {}, ToolSource::Registry, ToolAvailability::WorkspaceOnly}), "resolver refuses song workspace tools");
        auto motif = resolve({"melody.motif", ToolClass::Analyze, {"bars", "length"}, ToolSource::Registry, ToolAvailability::Both});
        check(motif && motif->definition.name == "melody_motif" && motif->definition.strict, "resolver builds material tools");
    }

    auto created = CompositionState::create(project());
    check(created.ok(), "state");
    if (!created.ok()) return 1;
    auto& state = *created.state;
    const auto snap = state.current();
    auto policy = std::make_shared<RoleToolPolicy>();
    policy->registryTool = mcp::registryToolResolver(registry);

    // ---- song tools ----
    {
        SongToolTarget t{snap, "harmony_specialist", std::nullopt, nullptr};
        check(runSongTool("song.summary", parse("{}"), t).ok, "summary");
        auto notes = runSongTool("song.notes", parse(R"({"track":"MEL","from_bar":1,"to_bar":2})"), t);
        check(notes.ok && notes.content.find("\"pitch\"") != std::string::npos, "notes");
        check(!runSongTool("song.notes", parse(R"({"track":"NOPE","from_bar":1,"to_bar":2})"), t).ok, "unknown track is an error");
        check(!runSongTool("song.harmony", parse(R"({"from_bar":3,"to_bar":1})"), t).ok, "bad range is an error");
        check(runSongTool("song.metrics", parse(R"({"family":"playing"})"), t).content.find("\"shortened\"") != std::string::npos, "how the parts are played");
        check(runSongTool("song.plan", parse("{}"), t).content.find("TRACK") != std::string::npos, "plan text");
        {
            auto copy = std::make_shared<Snapshot>(*snap);
            const std::string raw = "imported\nname";
            for (auto& lane : copy->project.score.tracks)
                if (lane.name == "MEL") lane.name = raw;
            for (auto& lane : copy->project.plan.tracks)
                if (lane.name == "MEL") lane.name = raw;
            SongToolTarget renamed{copy, "harmony_specialist", std::nullopt, nullptr};
            auto wire = runSongTool("song.plan", Json::object(), renamed);
            const auto text = parse(wire.content)["plan"].asString();
            check(wire.ok && text.find("TRACK mg_track_1 ") != std::string::npos && text.find("imported") == std::string::npos,
                  "plan track name is an identifier, never an injected line");
            const auto draft = parseDraftChange(*copy, "harmony_specialist", "plan", text);
            check(draft.ok() && draft.value().plan &&
                      std::any_of(draft.value().plan->tracks.begin(), draft.value().plan->tracks.end(),
                                  [&](const auto& lane) { return lane.name == raw; }), "returned plan names resolve back to their source");
            const auto byAlias = runSongTool("song.notes", parse(R"({"track":"mg_track_1","from_bar":1,"to_bar":2})"), renamed);
            check(byAlias.ok && byAlias.content.find("\"pitch\"") != std::string::npos, "notes resolve the plan alias");
            auto& other = copy->project.plan.tracks.emplace_back();
            other.name = "mg_track_1";
            other.follow.emplace();
            other.follow->kind = mgl::FollowKind::Track;
            other.follow->target = raw;
            auto collision = runSongTool("song.plan", Json::object(), renamed);
            const auto mapped = parse(collision.content)["plan"].asString();
            check(collision.ok && mapped.find("TRACK mg_track_2 ") != std::string::npos &&
                      mapped.find("FOLLOW TRACK mg_track_2") != std::string::npos &&
                      mapped.find("imported") == std::string::npos, "follow references use the same collision-free alias");
        }
        check(!runSongTool("song.metrics", parse(R"({"family":"no_such_family"})"), t).ok, "unknown family lists the families");
        auto c = runSongTool(kDraftCheckTool, checkInput(), t);
        check(c.ok && c.content.find("\"accepted\":true") != std::string::npos, "valid draft accepted");
        Json bad = checkInput();
        bad["draft"] = Json(R"({"ops":[{"op":"adjust_track","track":"NOPE","program":3}]})");
        check(runSongTool(kDraftCheckTool, bad, t).content.find("\"accepted\":false") != std::string::npos, "invalid draft reported");
        check(!runSongTool(kSessionProposeTool, proposeInput(), t).ok, "propose without a sink refuses");
        Json answer = Json::object();
        answer["kind"] = Json("answer");
        answer["draft"] = Json(R"({"bar":9,"track":"GHOST"})");
        answer["family"] = Json("");
        const auto ac = runSongTool(kDraftCheckTool, answer, t);
        check(ac.content.find("outside") != std::string::npos && ac.content.find("GHOST") != std::string::npos, "answer references checked");
    }

    // ---- prompt guidance ----
    {
        RoleToolSession s("harmony_specialist", snap, policy);
        const auto tools = s.clientTools(std::nullopt);
        std::vector<std::string> names;
        for (const auto& t : tools) names.push_back(t.definition.name);
        check(names.size() == roleToolEntries("harmony_specialist", ToolBinding::Session).size(), "every session entry offered");
        const std::string g = roleToolGuidance("harmony_specialist", names);
        bool all = true;
        for (const auto& n : names) all = all && g.find(n) != std::string::npos;
        check(all, "guidance names every offered tool");
        check(g.find("song_check_draft") != std::string::npos && g.find("fix every issue") != std::string::npos, "check-draft instruction");
        check(g.find("song_propose_change") != std::string::npos && g.find("Inspect") != std::string::npos, "propose and inspect steps");
        auto req = request();
        req.system += g;
        check(!promptMinimizationViolation(req, ProviderBudget{}).has_value(), "guidance passes minimization");
        const std::string a = roleToolGuidance("independent_critic", roleToolNames("independent_critic"));
        check(a.find("Measure before you claim") != std::string::npos && a.find("song_propose_change") == std::string::npos, "analysis guidance");
    }

    // ---- askProvider: tool path ----
    {
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {toolUse({{"c1", "song_summary", parse("{}")}, {"c2", "song_check_draft", checkInput()}}),
                                            toolUse({{"c3", "song_propose_change", proposeInput()}}), endTurn(R"({"done":true})")});
        ProviderBudget b;
        b.maxCalls = 4;
        Provenance prov;
        prov.role = "harmony_specialist";
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        check(ans.ok, "tool loop answer");
        check(prov.toolLoop && prov.calls == 3 && prov.toolCalls == 3, "three calls, three tool calls");
        check(prov.source == ProvenanceSource::Mock && prov.label().find("protocol test") != std::string::npos, "mock labelled");
        check(provenanceToJson(prov)["tool_calls"].asInt() == 3, "provenance records tool calls");
        check(toolNamesOf(provider.lastRequest()).count("song_propose_change") == 1, "propose tool offered");
        check(provider.lastRequest().system.find("song_check_draft") != std::string::npos, "guidance sent");
        const auto staged = s->takeProposals();
        check(staged.size() == 1 && staged[0].request.author == "harmony_specialist" && staged[0].summary.rfind("tool proposal:", 0) == 0,
              "propose call staged as a proposal by the role");
        check(state.current() == snap && state.pending().empty(), "nothing applied or staged in the state by the tool");
    }
    // ---- askProvider: single request when tools are absent, unsupported or the budget is too small ----
    {
        ProviderBudget b;
        Provenance prov;
        ai::ScriptedModelProvider p1("qwen-mock", ai::localCompatibleCapabilities(false), {endTurn(R"({"x":1})")});
        check(askProvider(p1, request(), b, prov).ok && p1.calls() == 1 && p1.lastRequest().tools.empty() && !prov.toolLoop, "no session: single");
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        Provenance prov2;
        ai::ScriptedModelProvider p2("plain-mock", noTools(), {endTurn(R"({"x":1})")});
        ProviderBudget b4;
        b4.maxCalls = 4;
        check(askProvider(p2, request(), b4, prov2, s.get()).ok && p2.lastRequest().tools.empty() && !prov2.toolLoop, "no tool use: single");
        Provenance prov3;
        ai::ScriptedModelProvider p3("qwen-mock", ai::localCompatibleCapabilities(false), {endTurn(R"({"x":1})")});
        check(askProvider(p3, request(), b, prov3, s.get()).ok && p3.lastRequest().tools.empty() && !prov3.toolLoop, "one call left: single");
    }
    // ---- budget refusal mid-loop ----
    {
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {toolUse({{"c1", "song_summary", parse("{}")}}), toolUse({{"c2", "song_summary", parse("{}")}}),
                                            toolUse({{"c3", "song_summary", parse("{}")}}), endTurn(R"({"late":true})")});
        ProviderBudget b;
        b.maxCalls = 3;  // MG-4950: with 2 calls and their tokens the second request asks for the answer
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        // The loop's iteration bound equals the remaining calls (tool.loop_limit); the guard refuses beyond it (budget.calls).
        check(!ans.ok && (ans.failure.find("loop_limit") != std::string::npos || ans.failure.find("budget.calls") != std::string::npos),
              "loop stops at the call budget");
        check(provider.calls() == 3 && prov.calls == 3, "nothing sent past the budget");
    }
    {  // the loop refuses a turn, unsent, once its output tokens are spent; the role says budget.tokens (MG-4554 FR-003)
        // MG-4950: the loop budget is two turn allowances (800), so the first request still offers the tools. The model says that
        // it used all 800, twice its limit; a model that keeps to its limit always leaves one allowance for the answer.
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {withOutput(toolUse({{"c1", "song_summary", parse("{}")}}), 800), endTurn(R"({"late":true})")});
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxLoopOutputTokens = 800;  // the first turn reports 800 output tokens
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        check(!ans.ok && ans.failure.find("budget.tokens") != std::string::npos, "token budget refusal mid-loop");
        check(ans.failure.find("tool.budget_exhausted") == std::string::npos && prov.fallbackCode == kFallbackBudget,
              "MG-4554: the loop's own code is shown as budget.tokens");
        check(provider.calls() == 1 && prov.calls == 1, "the refused turn was not sent");
    }
    // ---- MG-4554: no tool round the loop cannot afford ----
    auto bigRequest = [] {
        auto r = request();
        r.maxTokens = 1024;  // the role's turn allowance
        r.outputSchema = parse(R"({"type":"object","properties":{"x":{"type":"integer"}}})");
        return r;
    };
    {  // (a) 40 left, 1024 allowance: the one request goes without tools, capped to 40, and the role answers from it (SC-001)
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        RecordingProvider provider("claude-mock", ai::claudeCapabilities(), {endTurn(R"({"x":1})")});
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxLoopOutputTokens = 40;
        Provenance prov;
        prov.role = "harmony_specialist";
        const auto ans = askProvider(provider, bigRequest(), b, prov, s.get());
        check(ans.ok && ans.data["x"].asInt() == 1, "MG-4554 (a): the role's answer comes from the request without tools");
        check(provider.seen.size() == 1 && provider.seen[0].tools.empty() && provider.seen[0].maxTokens == 40,
              "MG-4554 (a): one request, no tools, output limit = the 40 left");
        check(provider.seen.size() == 1 && provider.seen[0].outputSchema.has_value(), "MG-4554 (d): the request without tools keeps the answer schema");
        check(prov.toolLoop && prov.toolsWithheld && prov.truncatedResponses == 0 && prov.calls == 1,
              "MG-4554 (a): provenance notes tools withheld, nothing cut off, one call");
        check(provenanceToJson(prov)["tools_withheld"].isBool() && provenanceToJson(prov)["tools_withheld"].asBool(),
              "MG-4554 (a): the role's record says tools_withheld");
    }
    {  // (b) 2100 budget, a first round reporting 2000 (over its limit): the second request goes without tools, capped to 100; no resend (FR-006)
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        RecordingProvider provider("claude-mock", ai::claudeCapabilities(),
                                   {withOutput(toolUse({{"c1", "song_summary", parse("{}")}}), 2000), endTurn(R"({"x":2})")});
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxLoopOutputTokens = 2100;
        Provenance prov;
        const auto ans = askProvider(provider, bigRequest(), b, prov, s.get());
        check(ans.ok && provider.seen.size() == 2 && prov.calls == 2, "MG-4554 (b): two requests, the answer used");
        check(provider.seen.size() == 2 && !provider.seen[0].tools.empty() && provider.seen[0].maxTokens == 1024,
              "MG-4554 (b): the first request offers the tools with the whole allowance");
        check(provider.seen.size() == 2 && provider.seen[1].tools.empty() && provider.seen[1].maxTokens == 100,
              "MG-4554 (b): the second request goes without tools, capped to the 100 left");
        check(prov.toolsWithheld && prov.toolCalls == 1, "MG-4554 (b): tools withheld noted; the first round's call ran");
    }
    {  // (c) replies without usage and an ample budget keep the tools on every turn (FR-005)
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        RecordingProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                   {withOutput(toolUse({{"c1", "song_summary", parse("{}")}}), 0, false),
                                    withOutput(toolUse({{"c2", "song_summary", parse("{}")}}), 0, false), withOutput(endTurn(R"({"x":3})"), 0, false)});
        ProviderBudget b;
        b.maxCalls = 4;
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        check(ans.ok && provider.seen.size() == 3, "MG-4554 (c): three requests without usage, the answer used");
        bool all = provider.seen.size() == 3;
        for (const auto& r : provider.seen) all = all && !r.tools.empty() && r.maxTokens == 400;
        check(all && !prov.toolsWithheld, "MG-4554 (c): a reply without usage does not withhold the tools; limits as today");
    }
    {  // ample budget: every request offers the same tools with the same limit, as today (FR-005, SC-002)
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
        RecordingProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                   {toolUse({{"c1", "song_summary", parse("{}")}}), toolUse({{"c2", "song_summary", parse("{}")}}), endTurn(R"({"x":4})")});
        ProviderBudget b;
        b.maxCalls = 4;
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        bool same = ans.ok && provider.seen.size() == 3;
        for (const auto& r : provider.seen)
            same = same && r.maxTokens == 400 && toolNamesOf(r) == toolNamesOf(provider.seen[0]) && !r.tools.empty() &&
                   r.system == provider.seen[0].system && r.outputSchema.has_value() == provider.seen[0].outputSchema.has_value();
        check(same && !prov.toolsWithheld && !provenanceToJson(prov).contains("tools_withheld"),
              "MG-4554: an ample budget offers the tools on every turn with today's limit; no tools_withheld in the record");
    }
    {  // FR-005, SC-002: byte for byte the requests of the loop without MG-4554's three settings (its budget off, as before)
        auto before = std::make_shared<RoleToolPolicy>(*policy);
        before->runner = [](std::string_view, ai::ModelProvider& p, const ai::StructuredRequest& r, const std::vector<ai::ClientTool>& t,
                            const ai::ToolLoopOptions& o) {
            ai::ToolLoopOptions old = o;
            const ai::ToolLoopOptions none;
            old.outputBudgetTokens = none.outputBudgetTokens;
            old.minToolCallTokens = none.minToolCallTokens;
            old.withholdOnUnreportedUsage = none.withholdOnUnreportedUsage;
            return ai::runToolLoop(p, r, t, old);
        };
        const auto sentWith = [&](const std::shared_ptr<const RoleToolPolicy>& how) {
            auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, how);
            RecordingProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                       {toolUse({{"c1", "song_summary", parse("{}")}}), toolUse({{"c2", "song_summary", parse("{}")}}), endTurn(R"({"x":4})")});
            ProviderBudget b;
            b.maxCalls = 4;
            Provenance prov;
            check(askProvider(provider, request(), b, prov, s.get()).ok, "MG-4554: an ample budget: the answer is used");
            std::vector<std::string> digests;  // of model, system, turns, output schema, limits and the tool definitions
            for (const auto& r : provider.seen) {
                std::vector<ai::ClientTool> offered;
                for (const auto& t : r.tools) offered.push_back({t, {}, {}});
                digests.push_back(ws::loopRequestDigest(r, offered));
            }
            return digests;
        };
        const auto now = sentWith(policy), then = sentWith(before);
        check(now.size() == 3 && now == then, "MG-4554: with an ample budget each request is the one sent before the change");
        check(now.size() == 3 && now[0] != now[1] && now[1] != now[2], "MG-4554: the digests tell the requests apart");
    }
    // ---- MG-4950: the last request the role can pay for asks for the answer ----
    {  // allowance 400: {tokens left at the start, requests with tools expected}
        struct Row {
            std::int64_t budget;
            int withTools;
        };
        for (const Row row : {Row{400, 0}, Row{799, 0}, Row{800, 1}, Row{1199, 1}, Row{1200, 2}}) {
            for (const bool reported : {true, false}) {  // a model that gives no usage counts as its whole allowance
                const std::string at = "MG-4950: " + std::to_string(row.budget) + " tokens, usage " + (reported ? "reported: " : "not reported: ");
                auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, policy);
                std::vector<ai::StructuredResponse> script;
                for (int i = 0; i < row.withTools; ++i)
                    script.push_back(withOutput(toolUse({{"c" + std::to_string(i), "song_summary", parse("{}")}}), reported ? 400 : 0, reported));
                script.push_back(withOutput(endTurn(R"({"x":7})"), reported ? 30 : 0, reported));
                RecordingProvider provider("claude-mock", ai::claudeCapabilities(), std::move(script));
                auto r = bigRequest();
                r.maxTokens = 400;
                ProviderBudget b;
                b.maxCalls = 6;
                b.maxLoopOutputTokens = row.budget;
                Provenance prov;
                const auto ans = askProvider(provider, r, b, prov, s.get());
                check(ans.ok && ans.data["x"].asInt() == 7, (at + "the role has its answer").c_str());
                check(static_cast<int>(provider.seen.size()) == row.withTools + 1, (at + "no request more than needed").c_str());
                bool right = !provider.seen.empty();
                for (std::size_t i = 0; i < provider.seen.size(); ++i)
                    right = right && provider.seen[i].tools.empty() == (static_cast<int>(i) >= row.withTools) &&
                            provider.seen[i].maxTokens <= 400 && provider.seen[i].outputSchema.has_value();
                check(right, (at + "tools only while two allowances are left").c_str());
                check(!provider.seen.empty() && provider.seen.back().maxTokens == 400, (at + "the last request may use a whole allowance").c_str());
                check(prov.toolsWithheld, (at + "the record notes the left-out tools").c_str());
            }
        }
    }
    {  // a saved tool call from before MG-4950, made with one allowance left: used, its tool runs, nothing is sent again for it
        class SavedFirst : public ai::ToolLoopJournal {
        public:
            int asked = 0;
            bool holdsAnswer(int iteration) const override { return iteration == 1; }
            std::optional<ai::StructuredResponse> savedResponse(int iteration) override {
                if (iteration != 1) return std::nullopt;
                return withOutput(toolUse({{"c1", "song_summary", parse("{}")}}), 150);
            }
            std::optional<ai::ProviderFailure> beforeSend(int, const ai::StructuredRequest&) override {
                ++asked;
                return std::nullopt;
            }
            std::optional<ai::ProviderFailure> afterResponse(int, const ai::StructuredResponse&) override { return std::nullopt; }
            std::optional<ai::ToolOutcome> savedToolResult(int, const ai::ToolCall&) override { return std::nullopt; }
            std::optional<ai::ProviderFailure> beforeTool(int, const ai::ToolCall&) override { return std::nullopt; }
            std::optional<ai::ProviderFailure> afterTool(int, const ai::ToolCall&, const ai::ToolOutcome&) override { return std::nullopt; }
        } journal;
        RoleToolSession s("harmony_specialist", snap, policy);
        RecordingProvider provider("claude-mock", ai::claudeCapabilities(), {endTurn(R"({"x":8})")});
        ai::ToolLoopOptions o;
        o.journal = &journal;
        o.outputBudgetTokens = 400;
        o.minToolCallTokens = 800;
        o.withholdOnUnreportedUsage = false;
        const auto r = ai::runToolLoop(provider, request(), s.clientTools(std::nullopt), o);
        check(r.ok && r.replayedTurns == 1 && r.toolCallsExecuted == 1 && r.text == R"({"x":8})", "MG-4950: the saved tool call is used and the loop goes on");
        check(provider.seen.size() == 1 && journal.asked == 1 && provider.seen[0].tools.empty() && provider.seen[0].maxTokens == 250,
              "MG-4950: only the next request is sent, without tools");
        int noted = 0;
        for (const auto& e : r.log) noted += e.note.rfind("tools withheld", 0) == 0;
        check(noted == 1 && r.toolsWithheld, "MG-4950: the note is about the new request only");
    }
    // ---- cancellation ----
    {
        auto flagged = std::make_shared<RoleToolPolicy>(*policy);
        flagged->cancelled = std::make_shared<std::atomic<bool>>(false);
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", snap, flagged);
        CancellingProvider provider(flagged->cancelled, {toolUse({{"c1", "song_summary", parse("{}")}}), endTurn(R"({"x":1})")});
        ProviderBudget b;
        b.maxCalls = 4;
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        check(!ans.ok && provider.calls() == 1, "no turn after cancellation");
        Provenance prov2;
        check(!askProvider(provider, request(), b, prov2, s.get()).ok && provider.calls() == 1, "cancelled session sends nothing");
    }
    // ---- locked material is refused ----
    {
        auto lockedState = CompositionState::create(project(true));
        auto ls = lockedState.state->current();
        auto s = std::make_shared<RoleToolSession>("harmony_specialist", ls, policy);
        const auto tools = s->clientTools(std::nullopt);
        const ai::ClientTool* propose = nullptr;
        for (const auto& t : tools)
            if (t.definition.name == "song_propose_change") propose = &t;
        check(propose != nullptr, "propose tool present");
        if (propose) {
            const auto out = propose->handler(proposeInput());
            check(!out.ok && out.content.find("refused") != std::string::npos && out.content.find("lock") != std::string::npos, "locked change refused");
        }
        check(s->takeProposals().empty(), "nothing staged");
    }
    // ---- analysis roles cannot propose ----
    {
        auto s = std::make_shared<RoleToolSession>("independent_critic", snap, policy);
        for (const auto& t : s->clientTools(std::nullopt)) check(t.definition.name != "song_propose_change", "critic not offered propose");
        ai::ScriptedModelProvider provider("claude-mock", ai::claudeCapabilities(), {toolUse({{"c1", "song_propose_change", proposeInput()}}), endTurn("{}")});
        ProviderBudget b;
        b.maxCalls = 4;
        Provenance prov;
        const auto ans = askProvider(provider, request(), b, prov, s.get());
        check(!ans.ok && ans.failure.find("tool.unknown") != std::string::npos, "unknown tool stops the loop");
        check(s->takeProposals().empty(), "no proposal from an analysis role");
    }
    // ---- coordinator: the music theorist proposes through the tool; review stages it for approval ----
    {
        auto st = CompositionState::create(project());
        auto& cs = *st.state;
        ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                           {toolUse({{"c1", "song_harmony", parse(R"({"from_bar":1,"to_bar":2})")}}),
                                            toolUse({{"c2", "song_propose_change", proposeInput("theorist bass colour")}}), endTurn("{}")});
        SessionConfig cfg;
        cfg.roles = {"music_theorist"};
        cfg.provider = &provider;
        cfg.tools = policy;
        Coordinator coord(cs, cfg);
        coord.run();
        bool staged = false;
        for (const auto& p : coord.proposals())
            staged = staged || (p.role == "music_theorist" && p.summary.find("theorist bass colour") != std::string::npos &&
                                p.status == ProposalStatus::Staged);
        check(staged, "tool proposal staged by the review for approval");
        const auto activity = coord.toJson()["usage"]["role_activity"];
        check(activity["provider_turns"].asInt() == 3 && activity["replayed_turns"].asInt() == 0,
              "scripted session counts three provider turns without replay");
        check(activity["tool_invocations"].asInt() == 2 && activity["tool_proposals"].asInt() == 1,
              "inspection and proposal are distinct from provider turns");
        check(activity["peak_tools_offered"].asInt() > 0 && activity["peak_tools_offered"].asInt() <= 20,
              "peak menu is bounded");
        check(activity.dump() == coord.usage().roleActivity().dump() &&
                  activity.dump() == coord.toJson()["usage"]["role_activity"].dump(), "reading usage never adds activity");
        check(cs.current()->sequence == 1, "the score is unchanged until approval");
        bool offered = false;
        for (const auto& e : coord.log().entries()) offered = offered || (e.event == "tools" && e.message.find("tool loop offered") != std::string::npos);
        check(offered, "run log says the tool loop was offered");
        check(provider.calls() >= 2, "the loop used the provider");

        auto st2 = CompositionState::create(project());
        ai::ScriptedModelProvider p2("qwen-mock", ai::localCompatibleCapabilities(false), {endTurn("{}"), endTurn("{}")});
        auto off = std::make_shared<RoleToolPolicy>(*policy);
        off->enabled = false;
        SessionConfig cfg2 = cfg;
        cfg2.provider = &p2;
        cfg2.tools = off;
        Coordinator c2(*st2.state, cfg2);
        c2.run();
        check(p2.lastRequest().tools.empty(), "tools off: single request without tools");
        check(c2.usage().providerCalls == 1 && c2.usage().toolInvocations == 0 && c2.usage().peakToolsOffered == 0 &&
                  c2.usage().toolProposals == 0, "plain provider has no tool activity");
        auto offlineState = CompositionState::create(project());
        cfg2.provider = nullptr;
        Coordinator offlineSession(*offlineState.state, cfg2);
        offlineSession.run();
        check(offlineSession.usage().providerCalls == 0 && offlineSession.usage().toolInvocations == 0 &&
                  offlineSession.usage().toolProposals == 0, "offline activity stays zero");
        auto off2 = std::make_shared<RoleToolPolicy>(*policy);
        off2->disabledRoles = {"music_theorist"};
        check(!off2->allows("music_theorist") && off2->allows("harmony_specialist") && !policy->allows("reviewer"), "per-role switch");
    }

    {  // MG-1375: the input limit saved for a role reaches its loop in a run: one request, then the role is made offline with the reason
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        check(ws::WorkspaceService::create(store, "input limit", ids).ok(), "MG-1375: a song");
        ai::ProfileCapabilities caps;
        caps.toolUse = true;
        ai::ProviderProfileRegistry reg;
        const auto local = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "test-model", caps, "Local").value();
        check(reg.add(local).ok(), "MG-1375: a profile");
        RoleConfiguration c = defaultRoleConfiguration("music_theorist");
        c.providerProfile = local.id;
        c.model = local.model;
        c.budget.maxRequests = 4;
        c.budget.maxLoopInputMultiple = 1;
        RoleConfigService saved(store, ids);
        check(saved.save(c, 0, TaskActor::user(), true, reg, ai::ConsentPolicy{}).ok(), "MG-1375: the role is saved");
        auto limited = std::make_shared<RoleToolPolicy>(*policy);
        limited->inputMultiples = roleInputMultiples(saved.all().value());
        for (const bool on : {true, false}) {
            auto st = CompositionState::create(project());
            ai::ScriptedModelProvider provider("qwen-mock", ai::localCompatibleCapabilities(false),
                                               {toolUse({{"c1", "song_summary", parse("{}")}}), endTurn("{}"), endTurn("{}")});
            SessionConfig cfg;
            cfg.roles = {"music_theorist"};
            cfg.provider = &provider;
            cfg.tools = on ? limited : policy;
            Coordinator coord(*st.state, cfg);
            coord.run();
            bool named = false;
            for (const auto& o : coord.roleOutcomes())
                named = named || (o.role == "music_theorist" && o.limitText.find("role Music theorist: it could go past the input limit of 10 tokens, 1 times") == 0);
            check(named == on, on ? "MG-1375: the role names its limit" : "MG-1375: without the saved limit nothing is named");
            check(on ? provider.calls() == 1 : provider.calls() >= 2, "MG-1375: the saved limit decides how often is sent");
        }
    }

    // ---- MG-607 follow-up: the session's provider calls are shared fairly, so the first roles cannot spend them all ----
    {
        auto st = CompositionState::create(project());
        std::vector<ai::StructuredResponse> replies(16, endTurn("{}"));
        ai::ScriptedModelProvider provider("claude-mock", ai::claudeCapabilities(), replies);
        SessionConfig cfg;
        cfg.roles = {kHarmonicAnalystRole, kRhythmicAnalystRole, kMixTextureReviewerRole, "music_theorist"};
        cfg.provider = &provider;
        cfg.tools = policy;
        cfg.budget.providerCallsPerRole = 4;
        cfg.budget.providerCallsPerSession = 8;
        Coordinator coord(*st.state, cfg);
        coord.run();
        int offered = 0;
        for (const auto& e : coord.log().entries())
            if (e.event == "tools" && e.message.find("tool loop offered") != std::string::npos) ++offered;
        check(offered == 4, "8 calls over 4 tool roles: every role is offered a tool loop (fair share)");
        bool firstShare = false;
        for (const auto& e : coord.log().entries())
            if (e.event == "tools" && e.message.find("tool loop offered") != std::string::npos) {
                firstShare = e.message.find("up to 2 provider call(s)") != std::string::npos;
                break;
            }
        check(firstShare, "the first role's loop is capped at its fair share (8 calls / 4 roles = 2), not the per-role 4");
        bool spent = false;
        for (const auto& e : coord.log().entries()) spent = spent || (e.event == "budget" && e.message.find("later roles run offline") != std::string::npos);
        check(!spent, "no role runs offline because earlier roles spent the budget");
    }

    // ---- privacy fix (MG-611/MG-179): withheld track names never reach a provider through tool results ----
    // The session's provider is the shared chain's privacy layer over a provider that records every request it gets
    // (the wire as the adapter would serialise it). The melody specialist reads the summary, the notes of its track by
    // the name it saw and the plan; with the default policy the private track name appears nowhere in what is sent, the
    // tool results name the track "lead 1" as the prompts do, and the model's "lead 1" reaches the real track.
    {
        const char* kPrivatePlan = "MGL 1\nCOMPOSITION \"Tool privacy\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                                   "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                   "TRACK MIAHOOK { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
        auto privateProject = [&] {
            mgl::Project p;
            p.plan = *mgl::parseText(kPrivatePlan).document;
            p.score = *mgl::compile(p.plan).composition;
            return p;
        };
        struct Recorder : ai::ScriptedModelProvider {
            using ScriptedModelProvider::ScriptedModelProvider;
            std::vector<ai::StructuredRequest> seen;
            ai::StructuredResponse send(const ai::StructuredRequest& req) override {
                seen.push_back(req);
                return ScriptedModelProvider::send(req);
            }
        };
        auto lowerOf = [](std::string s) {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        };
        std::string prompts;  // system and turn text of the last run (prompt side, without tool traffic)
        auto runPrivate = [&](bool shareNames, std::string& wire, std::string& results) {
            prompts.clear();
            auto st = CompositionState::create(privateProject());
            Recorder rec("claude-mock", ai::claudeCapabilities(),
                         {toolUse({{"p1", "song_summary", Json::object()}}),
                          toolUse({{"p2", "song_notes", parse(shareNames ? R"({"track":"MIAHOOK","from_bar":1,"to_bar":2})"
                                                                         : R"({"track":"lead 1","from_bar":1,"to_bar":2})")}}),
                          toolUse({{"p3", "song_plan", Json::object()}}), endTurn("{}")});
            ai::PrivacyPolicy pp;
            pp.shareTrackNames = shareNames;
            ai::PrivacyFilteredProvider filtered(rec, pp);
            SessionConfig cfg;
            cfg.roles = {"melody_specialist"};
            cfg.provider = &filtered;
            cfg.tools = policy;
            Coordinator coord(*st.state, cfg);
            coord.run();
            for (const auto& r : rec.seen) {
                wire += r.system + "\n";
                for (const auto& t : r.turns) {
                    wire += t.text + "\n";
                    for (const auto& c : t.toolCalls) wire += c.input.dump() + "\n";
                    for (const auto& x : t.toolResults) {
                        wire += x.content + "\n";
                        results += (x.isError ? "ERROR " : "") + x.content + "\n";
                    }
                }
            }
            return rec.seen.size();
        };
        {
            std::string wire, results;
            const auto sends = runPrivate(false, wire, results);
            check(sends >= 4, "privacy: the melody specialist's tool loop ran (4 sends)");
            check(lowerOf(prompts).find("miahook") == std::string::npos, "privacy: a withheld track name is not in the prompts");
            check(lowerOf(wire).find("miahook") == std::string::npos, "privacy: a withheld track name never appears in what is sent");
            check(results.find("\"lead 1\"") != std::string::npos, "privacy: tool results name the track by role and number");
            check(results.find("ERROR") == std::string::npos && results.find("\"pitch\"") != std::string::npos,
                  "privacy: the model's 'lead 1' reaches the real track (song_notes returns its notes)");
            check(results.find("BASS") != std::string::npos || results.find("bass") != std::string::npos,
                  "privacy: a track named by its role stays readable");
        }
        {
            std::string wire, results;
            runPrivate(true, wire, results);
            check(results.find("MIAHOOK") != std::string::npos, "privacy: with track names shared, tool results carry the real name");
            check(results.find("ERROR") == std::string::npos, "privacy: shared names, song_notes by the real name works");
        }
    }

    // ---- MG-4619 FR-011: a turn with no stop reason reported (Claude Code) is read as the answer, as end_turn is ----
    {
        int ran = 0;
        ai::ClientTool key;
        key.definition = {"get_key", "Current key of the song", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
        key.handler = [&ran](const Json&) {
            ++ran;
            return ai::ToolOutcome{true, "C minor"};
        };
        ai::StructuredResponse noStop = endTurn(R"({"answer":"C minor"})");
        noStop.stopReason = ai::StopReason::None;
        noStop.stopReasonRaw = "";
        {
            ai::ScriptedModelProvider p("claude-mock", ai::claudeCapabilities(), {noStop});
            const auto r = ai::runToolLoop(p, request(), {key});
            check(r.ok && r.text == R"({"answer":"C minor"})" && p.calls() == 1, "MG-4619: a turn with no stop reported and no tool calls is the answer");
        }
        {
            ai::StructuredResponse withCalls = noStop;
            withCalls.toolCalls = {{"toolu_1", "get_key", parse("{}")}};
            ai::ScriptedModelProvider p("claude-mock", ai::claudeCapabilities(), {withCalls});
            const auto r = ai::runToolLoop(p, request(), {key});
            check(!r.ok && r.failure.code == "tool.protocol" && ran == 0, "MG-4619: tool calls with no stop reported are still tool.protocol");
        }
        {
            ai::ToolLoopOptions o;
            o.maxIterations = 1;
            o.finalTurnWithoutTools = true;
            ai::ScriptedModelProvider p("claude-mock", ai::claudeCapabilities(), {toolUse({{"toolu_1", "get_key", parse("{}")}}), noStop});
            const auto r = ai::runToolLoop(p, request(), {key}, o);
            check(r.ok && r.text == R"({"answer":"C minor"})" && p.calls() == 2,
                  "MG-4619: the final turn without tools with no stop reported is the answer, not tool.final_turn_invalid");
        }
    }


    if (failures) return 1;
    std::printf("role_tool_use_check: OK\n");
    return 0;
}
