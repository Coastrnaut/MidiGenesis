// MG-2172 Qt-free check (specs/2172-mg-2172-role-orchestration-system-create).
// critic_tools: the independent critic's role tool set offers evaluate.critique_support (read, workspace binding,
//   song-bound) and mgl.grammar (analyze, both bindings) within the 16-tool cap; every set validates against the in-app
//   registry; the critique check built for the critic runs on the bound song with only a critique text; another project
//   id is refused; a planted 17-tool critic set is refused.
// dispatch: the coordinator's role_dispatch section names every built-in role profile exactly once (dispatched, or never
//   run with a reason) in a default, a step-budget, a cancelled, an awaiting-approval and a not-yet-run session; planted
//   records that leave a role out, name one twice, name an unknown role or give an unknown reason fail naming the role.
// Offline: no provider is called.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>

#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const RoleToolEntry* findEntry(const RoleToolSet& s, const std::string& tool) {
    for (const auto& e : s.tools)
        if (e.tool == tool) return &e;
    return nullptr;
}

int criticTools() {
    const RoleToolSet* critic = roleToolSet("independent_critic");
    check(critic != nullptr, "critic set exists");
    if (!critic) return 1;
    const auto* support = findEntry(*critic, "evaluate.critique_support");
    const auto* grammar = findEntry(*critic, "mgl.grammar");
    check(support && support->cls == ToolClass::Read && support->availability == ToolAvailability::WorkspaceOnly,
          "critique support: read, workspace binding");
    check(grammar && grammar->cls == ToolClass::Analyze && grammar->availability == ToolAvailability::Both &&
              grammar->optional == std::vector<std::string>{"code"},
          "mgl.grammar: analyze, both bindings, optional code");
    check(critic->tools.size() <= kMaxRoleTools && kMaxRoleTools <= 20, "critic within the cap (16, owner limit 20)");
    std::printf("critic tools: %zu of %zu\n", critic->tools.size(), kMaxRoleTools);
    check(mcp::isSongBoundTool("evaluate.critique_support"), "critique support is song-bound");

    const auto registry = mcp::inAppRegistry();
    const auto issues = mcp::validateRoleToolSets(registry);
    for (const auto& i : issues) std::printf("issue %s %s %s: %s\n", i.role.c_str(), i.tool.c_str(), i.code.c_str(), i.message.c_str());
    check(issues.empty(), "every role set validates against the in-app registry");

    // Session binding: the critique check is never offered there; the grammar is.
    const auto session = roleToolEntries("independent_critic", ToolBinding::Session);
    check(std::none_of(session.begin(), session.end(), [](const RoleToolEntry& e) { return e.tool == "evaluate.critique_support"; }),
          "critique support not in the session binding");
    check(std::any_of(session.begin(), session.end(), [](const RoleToolEntry& e) { return e.tool == "mgl.grammar"; }),
          "grammar in the session binding");

    // Workspace binding on a song: call the critique check with a critique only.
    ws::MemoryWorkspaceStore store;
    auto workspace = ws::WorkspaceService::create(store, "critic tools check");
    check(workspace.ok(), "workspace");
    if (workspace.ok()) {
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(registry, "independent_critic", workspace.value(), run);
        check(tools.ok(), "critic tools built");
        if (tools.ok()) {
            const ai::ClientTool* cs = nullptr;
            const ai::ClientTool* gr = nullptr;
            for (const auto& t : tools.value()) {
                if (t.definition.name == "evaluate_critique_support") cs = &t;
                if (t.definition.name == "mgl_grammar") gr = &t;
            }
            check(cs && gr, "both tools offered in the workspace binding");
            if (cs) {
                const Json& props = cs->definition.inputSchema["properties"];
                check(props.contains("critique") && !props.contains("project_id") && !props.contains("session_id") &&
                          !props.contains("candidate_id") && !props.contains("facts"),
                      "offered schema: critique only (no project, session, candidate or facts)");
                Json in = Json::object();
                in["critique"] = Json("The song is very good. The chorus feels big.");
                const auto out = cs->handler(in);
                check(out.ok, "critique check runs on the bound song: " + out.content);
                auto j = Json::parse(out.content);
                check(j.ok() && j.value()["facts_source"].asString() == "song" && j.value()["counts"]["total"].isNumber(),
                      "facts measured from the bound song");
            }
            if (gr) {
                const auto out = gr->handler(Json::object());
                check(out.ok && out.content.find("grammar") != std::string::npos, "grammar returns the grammar");
            }
        }
        // The registry handler refuses another project id on a bound song workspace.
        mcp::ToolContext ctx;
        ctx.songWorkspace = &workspace.value();
        Json bad = Json::object();
        bad["critique"] = Json("x");
        bad["project_id"] = Json("ws_not_this_one");
        const auto refused = registry.call("evaluate.critique_support", bad, ctx);
        check(refused && refused->isError &&
                  (refused->text.find("mcp.critique.unknown_project") != std::string::npos ||
                   refused->structured.dump().find("mcp.critique.unknown_project") != std::string::npos),
              "another project id refused");
    }

    // Planted: a critic set grown to 17 tools is refused by the role-set rules.
    auto sets = roleToolSets();
    for (auto& s : sets)
        if (s.role == "independent_critic")
            while (s.tools.size() <= kMaxRoleTools) s.tools.push_back({"planted.tool_" + std::to_string(s.tools.size()), ToolClass::Analyze});
    const auto planted = roleToolSetProblems(sets);
    check(std::any_of(planted.begin(), planted.end(), [](const std::string& m) { return m.find("independent_critic") != std::string::npos; }),
          "planted 17-tool critic set refused");

    if (failures) return 1;
    std::printf("critic_tools_dispatch_check critic_tools: OK\n");
    return 0;
}

const char* kPlan = "MGL 1\nCOMPOSITION \"Dispatch check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

mgl::Project project() {
    mgl::Project p;
    p.plan = *mgl::parseText(kPlan).document;
    p.score = *mgl::compile(p.plan).composition;
    return p;
}

// Every built-in profile exactly once; returns reason per never-run role.
std::map<std::string, std::string> complete(const Json& rd, const std::string& label) {
    const auto problems = roleDispatchProblems(rd);
    for (const auto& p : problems) std::printf("  %s: %s\n", label.c_str(), p.c_str());
    check(problems.empty(), label + ": every built-in role profile exactly once");
    check(rd["schema"].asString() == kRoleDispatchSchema, label + ": schema");
    check(rd["dispatched"].asArray().size() + rd["never_run"].asArray().size() == builtinRoleProfiles().size() &&
              builtinRoleProfiles().size() == 20,
          label + ": 20 of 20");
    std::map<std::string, std::string> reasons;
    for (const auto& x : rd["never_run"].asArray()) reasons[x["role"].asString()] = x["reason"].asString();
    check(reasons["coordinator"] == "dispatcher", label + ": coordinator is the dispatcher");
    return reasons;
}

bool dispatched(const Json& rd, const std::string& role) {
    for (const auto& r : rd["dispatched"].asArray())
        if (r.asString() == role) return true;
    return false;
}

int dispatch() {
    {  // not yet run
        auto st = CompositionState::create(project());
        check(st.ok(), "state");
        if (!st.ok()) return 1;
        Coordinator c(*st.state, SessionConfig{});
        const auto rd = c.toJson()["role_dispatch"];
        auto r = complete(rd, "not run");
        check(rd["dispatched"].asArray().empty() && r["harmonic_analyst"] == "not_started" && r["melody_specialist"] == "not_in_session",
              "not run: session roles not_started, others not_in_session");
    }
    {  // default, completed
        auto st = CompositionState::create(project());
        Coordinator c(*st.state, SessionConfig{});
        const auto status = c.run();
        check(status == SessionStatus::Completed, "default session completes");
        const auto rd = c.toJson()["role_dispatch"];
        auto r = complete(rd, "default");
        for (const auto& role : c.roleOrder()) check(dispatched(rd, role), "default: " + role + " dispatched");
        check(rd["dispatched"].asArray().back().asString() == "reviewer", "default: reviewer last");
        check(r["lead_composer"] == "not_in_session" && r["melody_specialist"] == "not_in_session", "default: left-out roles not_in_session");
    }
    {  // step budget
        auto st = CompositionState::create(project());
        SessionConfig cfg;
        cfg.budget.maxSteps = 2;
        Coordinator c(*st.state, cfg);
        c.run();
        const auto rd = c.toJson()["role_dispatch"];
        auto r = complete(rd, "step budget");
        int budget = 0;
        for (const auto& [role, why] : r) budget += why == "step_budget";
        check(budget >= 1 && !c.usage().skippedRoles.empty(), "step budget: skipped roles have reason step_budget");
        for (const auto& s : c.usage().skippedRoles) check(r[s] == "step_budget", "step budget: " + s);
    }
    {  // cancelled before its first role
        auto st = CompositionState::create(project());
        Coordinator c(*st.state, SessionConfig{});
        c.cancel();
        check(c.run() == SessionStatus::Cancelled, "cancelled session");
        const auto rd = c.toJson()["role_dispatch"];
        auto r = complete(rd, "cancelled");
        check(rd["dispatched"].asArray().empty() && r["harmonic_analyst"] == "cancelled" && r["reviewer"] == "cancelled",
              "cancelled: session roles cancelled, reviewer not dispatched");
    }
    {  // awaiting approval of the lead plan
        auto st = CompositionState::create(project());
        SessionConfig cfg;
        CompositionBrief brief;
        brief.genre = "synthwave";  // as the MG-218 coordination test that stages a lead plan
        brief.durationSeconds = 30;
        cfg.brief = brief;
        Coordinator c(*st.state, cfg);
        const auto status = c.run();
        const auto rd = c.toJson()["role_dispatch"];
        auto r = complete(rd, "awaiting approval");
        if (status == SessionStatus::AwaitingApproval)
            check(dispatched(rd, "lead_composer") && r["harmonic_analyst"] == "awaiting_approval" && r["reviewer"] == "awaiting_approval",
                  "awaiting approval: lead dispatched, the rest awaiting_approval");
        else
            check(false, "brief session awaits approval of the lead plan (status " + sessionStatusName(status) + ")");
    }
    {  // planted records
        auto st = CompositionState::create(project());
        Coordinator c(*st.state, SessionConfig{});
        c.run();
        const Json good = c.toJson()["role_dispatch"];
        const auto names = [](const std::vector<std::string>& ps, const std::string& needle) {
            return std::any_of(ps.begin(), ps.end(), [&](const std::string& m) { return m.find(needle) != std::string::npos; });
        };
        {  // one never-run role removed
            Json bad = good;
            Json kept = Json::array();
            std::string removed;
            for (const auto& x : good["never_run"].asArray())
                if (removed.empty()) removed = x["role"].asString();
                else kept.push(x);
            bad["never_run"] = kept;
            check(names(roleDispatchProblems(bad), "'" + removed + "' is neither dispatched nor listed"), "planted: missing role named");
        }
        {  // a role named twice
            Json bad = good;
            Json d = good["dispatched"];
            d.push(Json("reviewer"));
            bad["dispatched"] = d;
            check(names(roleDispatchProblems(bad), "'reviewer' named more than once"), "planted: duplicate named");
        }
        {  // unknown role and unknown reason
            Json bad = good;
            Json nr = good["never_run"];
            Json x = Json::object();
            x["role"] = Json("ghost_role");
            x["reason"] = Json("not_in_session");
            nr.push(x);
            Json y = Json::object();
            y["role"] = Json("melody_specialist");
            y["reason"] = Json("forgot");
            bad["never_run"] = nr;
            check(names(roleDispatchProblems(bad), "unknown role 'ghost_role'"), "planted: unknown role named");
            Json nr2 = Json::array();
            for (const auto& z : good["never_run"].asArray()) nr2.push(z["role"].asString() == "melody_specialist" ? y : z);
            Json bad2 = good;
            bad2["never_run"] = nr2;
            check(names(roleDispatchProblems(bad2), "'melody_specialist' has unknown reason"), "planted: unknown reason named");
        }
        check(!roleDispatchProblems(Json::object()).empty(), "planted: missing section refused");
    }
    if (failures) return 1;
    std::printf("critic_tools_dispatch_check dispatch: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(critic_tools_dispatch_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "critic_tools") return criticTools();
    if (mode == "dispatch") return dispatch();
    std::printf("usage: critic_tools_dispatch_check critic_tools|dispatch\n");
    return 2;
}
