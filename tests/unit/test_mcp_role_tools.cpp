// MG-361 in-app role tools (mg_mcp): every per-role set validates against the in-app registry (built-in + song
// workspace tools) with admissible classes and within the strict-mode limits; inadmissible tools (export, project
// mutation, workspace sessions, file-workspace tools) and unknown names are reported; projected schemas carry no
// identity/path/session fields; and a strict tool loop driven by a scripted mock provider can only stage a proposal on a
// draft branch - the main branch never changes, a tool that was not offered never runs. Mock providers only.
#include "mg_test_main.h"
#include <QtTest>

#include <set>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ai;

namespace {
Json parse(const std::string& s) { return Json::parse(s).value(); }
StructuredResponse toolUse(std::vector<ToolCall> calls) {
    StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {10, 5, 0, 0, true};
    return r;
}
StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {20, 7, 0, 0, true};
    return r;
}
Composition seed() {
    Composition c;
    c.title = "Role tools";
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = TrackRole::Bass;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() {
        svc.emplace(ws::WorkspaceService::create(store, "Role tools").value());
        auto snap = svc->snapshot("main").value();
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(seed()).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        if (!svc->commit(req, ws::Actor::user()).ok()) qFatal("seed commit failed");
    }
};
}  // namespace

class TestMcpRoleTools : public QObject {
    Q_OBJECT
private slots:
    void allRoleSetsValidate() {
        const auto reg = mcp::inAppRegistry();
        QVERIFY(reg.find("song.propose") != nullptr);
        QVERIFY(reg.find("song.read") != nullptr);
        const auto issues = mcp::validateRoleToolSets(reg);
        for (const auto& i : issues) qWarning("%s %s %s: %s", i.role.c_str(), i.tool.c_str(), i.code.c_str(), i.message.c_str());
        QVERIFY(issues.empty());
        // Each set fits the provider limits after projection; no identity or path fields are offered.
        for (const auto& set : orch::roleToolSets()) {
            int strict = 0, optional = 0, unions = 0;
            std::set<std::string> names;
            for (const auto& e : set.tools) {
                if (e.source == orch::ToolSource::Song) {  // MG-611: core song tools (strict, every property required)
                    QVERIFY2(checkProviderSchema(orch::findSongTool(e.tool)->inputSchema).ok, e.tool.c_str());
                    QVERIFY(names.insert(mcp::providerToolName(e.tool)).second);
                    ++strict;
                    continue;
                }
                const auto* spec = reg.find(e.tool);
                QVERIFY(spec != nullptr);
                QVERIFY(mcp::classifyTool(*spec) != mcp::ToolAdmission::Inadmissible);
                auto projected = mcp::strictProjection(spec->inputSchema, e.optional);
                QVERIFY2(projected.ok(), e.tool.c_str());
                const auto rep = checkProviderSchema(projected.value());
                QVERIFY2(rep.ok, (e.tool + ": " + (rep.problems.empty() ? std::string() : rep.problems.front())).c_str());
                ++strict;
                optional += rep.optionalParameters;
                unions += rep.unionParameters;
                for (const char* field : {"session_id", "project_id", "path", "file", "actor", "author"})
                    QVERIFY2(!projected.value()["properties"].contains(field), (e.tool + " offers " + field).c_str());
                QVERIFY(names.insert(mcp::providerToolName(e.tool)).second);
            }
            QVERIFY(strict <= kMaxStrictTools);
            QVERIFY2(optional <= kMaxOptionalParameters, set.role.c_str());
            QVERIFY(unions <= kMaxUnionParameters);
        }
    }

    void classification() {
        const auto reg = mcp::inAppRegistry();
        QCOMPARE(mcp::classifyTool(*reg.find("song.read")), mcp::ToolAdmission::Read);
        QCOMPARE(mcp::classifyTool(*reg.find("harmony.progression")), mcp::ToolAdmission::Analyze);
        QCOMPARE(mcp::classifyTool(*reg.find("mgl.validate")), mcp::ToolAdmission::Analyze);
        QCOMPARE(mcp::classifyTool(*reg.find("song.propose")), mcp::ToolAdmission::Propose);
        for (const char* bad : {"export.midi", "export.musicxml", "workspace.open_session", "workspace.close_session", "permissions.status",
                                "score.notes", "evaluate.metrics", "edit.apply", "generator.apply", "candidate.discard"})
            QCOMPARE(mcp::classifyTool(*reg.find(bad)), mcp::ToolAdmission::Inadmissible);
        QCOMPARE(mcp::providerToolName("song.read"), std::string("song_read"));
        QCOMPARE(mcp::providerToolName("melody.apply_motif"), std::string("melody_apply_motif"));
    }

    void injectedBadEntriesAreReported() {
        const auto reg = mcp::inAppRegistry();
        auto sets = orch::roleToolSets();
        for (auto& s : sets)
            if (s.role == "harmony_specialist") {
                s.tools.push_back({"export.midi", orch::ToolClass::Read, {}});
                s.tools.push_back({"workspace.open_session", orch::ToolClass::Read, {}});
                s.tools.push_back({"score.notes", orch::ToolClass::Read, {}});
                s.tools.push_back({"shell.run", orch::ToolClass::Read, {}});
            } else if (s.role == "melody_specialist") {
                s.tools.push_back({"harmony.cadence", orch::ToolClass::Read, {}});           // wrong class
                s.tools.push_back({"guide.read", orch::ToolClass::Analyze, {"not_a_param"}});  // unknown optional
            }
        const auto issues = mcp::validateRoleToolSets(reg, sets);
        auto has = [&](const std::string& tool, const std::string& code) {
            for (const auto& i : issues)
                if (i.tool == tool && i.code == code) return true;
            return false;
        };
        QVERIFY(has("export.midi", "inadmissible"));
        QVERIFY(has("workspace.open_session", "inadmissible"));
        QVERIFY(has("score.notes", "inadmissible"));
        QVERIFY(has("shell.run", "unknown"));
        QVERIFY(has("harmony.cadence", "class"));
        QVERIFY(has("guide.read", "optional"));
        // Too many optional parameters for one request.
        auto heavy = orch::roleToolSets();
        for (auto& s : heavy)
            if (s.role == "harmony_specialist") {
                s.tools.clear();
                s.tools.push_back({"melody.constrained", orch::ToolClass::Analyze,
                                   {"bars", "beam_width", "bpm", "chord_tones_on_strong_beats", "chords", "end_pitch_class", "high", "key", "low",
                                    "max_leap", "meter", "notes_per_beat", "start_bar"}});
                s.tools.push_back({"melody.vary", orch::ToolClass::Analyze,
                                   {"bars", "bpm", "chords", "high", "key", "low", "meter", "neighbor", "octave", "ornament", "passing", "start_bar",
                                    "syncopation"}});
            }
        bool limits = false;
        for (const auto& i : mcp::validateRoleToolSets(reg, heavy))
            if (i.role == "harmony_specialist" && i.code == "limits") limits = true;
        QVERIFY(limits);
    }

    // The amendment's safety property: a tool-produced change is only a staged proposal; main is unchanged.
    void toolLoopStagesProposalOnly() {
        Song song;
        const auto mainBefore = song.svc->snapshot("main").value();
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, "bass_specialist", *song.svc, run);
        QVERIFY2(tools.ok(), tools.ok() ? "" : tools.error().message.c_str());
        QCOMPARE(run.mainToken, mainBefore.token.str());
        std::set<std::string> offered;
        for (const auto& t : tools.value()) {
            offered.insert(t.definition.name);
            QVERIFY(t.definition.strict);
        }
        QVERIFY(offered.count("song_read") && offered.count("song_propose"));
        QVERIFY(!offered.count("export_midi"));
        // The changed score the scripted model proposes: one pitch up.
        Composition changed = mainBefore.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        Json propose = Json::object();
        propose["base_revision"] = Json(mainBefore.token.str());
        propose["score"] = Json(toJson(changed).dump());
        propose["reason"] = Json("raise the first bass note");
        ScriptedModelProvider provider("qwen-mock", localCompatibleCapabilities(true),
                                       {toolUse({{"call_1", "song_read", parse(R"({"include_score":true})")}}),
                                        toolUse({{"call_2", "song_propose", propose}}), endTurn("proposed one change")});
        StructuredRequest req;
        req.model = "qwen/qwen3.8-27b";
        req.system = "You are the bass specialist.";
        req.turns = {{"user", "Improve the bass line.", {}, {}}};
        req.maxTokens = 512;
        auto result = runToolLoop(provider, req, tools.value());
        QVERIFY2(result.ok, result.failure.message.c_str());
        QCOMPARE(result.toolCallsExecuted, 2);
        QCOMPARE(run.calls, (std::vector<std::string>{"song.read", "song.propose"}));
        QCOMPARE(run.proposals.size(), std::size_t{1});
        const auto& p = run.proposals.front();
        QCOMPARE(p.tool, std::string("song.propose"));
        QCOMPARE(p.baseToken, mainBefore.token.str());
        QVERIFY(p.candidateBranch != "main" && !p.candidateBranch.empty());
        QVERIFY(!run.mainChanged);
        // Main is unchanged; the candidate sits on its own draft branch with the change.
        const auto mainAfter = song.svc->snapshot("main").value();
        QCOMPARE(mainAfter.token.str(), mainBefore.token.str());
        auto cand = song.svc->snapshot(p.candidateBranch);
        QVERIFY(cand.ok());
        QCOMPARE(cand.value().branch.kind, ws::BranchKind::Draft);
        QCOMPARE(cand.value().envelope.score.tracks[0].notes[0].pitch, changed.tracks[0].notes[0].pitch);
        QCOMPARE(provider.calls(), 3);
    }

    void notOfferedToolNeverRuns() {
        Song song;
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, "bass_specialist", *song.svc, run).value();
        ScriptedModelProvider provider("claude-mock", claudeCapabilities(), {toolUse({{"call_1", "export_midi", parse("{}")}}), endTurn("x")});
        StructuredRequest req;
        req.model = "claude-opus-5-5";
        req.turns = {{"user", "Export it.", {}, {}}};
        auto result = runToolLoop(provider, req, tools);
        QVERIFY(!result.ok);
        QCOMPARE(result.failure.code, std::string("tool.unknown"));
        QVERIFY(run.calls.empty());
        // A critic is never offered the propose tool, so a propose call is unknown for it.
        mcp::RoleToolRun criticRun;
        auto critic = mcp::buildRoleClientTools(reg, "independent_critic", *song.svc, criticRun).value();
        for (const auto& t : critic) QVERIFY(t.definition.name != "song_propose");
        ScriptedModelProvider p2("claude-mock", claudeCapabilities(),
                                 {toolUse({{"call_1", "song_propose", parse(R"({"base_revision":"w1-1-x","score":"{}"})")}}), endTurn("x")});
        auto r2 = runToolLoop(p2, req, critic);
        QVERIFY(!r2.ok);
        QCOMPARE(r2.failure.code, std::string("tool.unknown"));
        QVERIFY(criticRun.proposals.empty());
        // Offline-only roles have no tools; unknown roles are refused.
        mcp::RoleToolRun other;
        QVERIFY(mcp::buildRoleClientTools(reg, "reviewer", *song.svc, other).value().empty());
        QCOMPARE(mcp::buildRoleClientTools(reg, "dj", *song.svc, other).error().code, std::string("mcp.roletools.role"));
    }

    // FR-008 guard: if the main branch changes during a run (by anyone), the next tool call is refused and the run is
    // marked; no proposal is recorded afterwards.
    void mainChangedGuardStopsTheRun() {
        Song song;
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, "bass_specialist", *song.svc, run).value();
        const ClientTool* readTool = nullptr;
        for (const auto& t : tools)
            if (t.definition.name == "song_read") readTool = &t;
        QVERIFY(readTool != nullptr);
        QVERIFY(readTool->handler(parse("{}")).ok);
        // The person edits main while the role is working.
        auto snap = song.svc->snapshot("main").value();
        auto env = snap.envelope;
        env.score.title = "edited by the person";
        ws::ChangeRequest req{"main", snap.token.str(), env, ws::ChangeKind::ManualEdit, "edit", "title", {}};
        QVERIFY(song.svc->commit(req, ws::Actor::user()).ok());
        auto out = readTool->handler(parse("{}"));
        QVERIFY(!out.ok);
        QVERIFY(out.content.find("mcp.roletools.main_changed") != std::string::npos);
        QVERIFY(run.mainChanged);
        auto again = readTool->handler(parse("{}"));
        QVERIFY(!again.ok);
        QVERIFY(run.proposals.empty());
    }

    void schemaInvalidInputIsAnErrorResult() {
        Song song;
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, "bass_specialist", *song.svc, run).value();
        const ClientTool* proposeTool = nullptr;
        for (const auto& t : tools)
            if (t.definition.name == "song_propose") proposeTool = &t;
        QVERIFY(proposeTool != nullptr);
        // A stale token is refused by the song workspace and returned as a tool error; nothing is staged.
        auto out = proposeTool->handler(parse(R"({"base_revision":"w1-1-0000000000000000000000000000000000000000000000000000000000000000","score":"{}"})"));
        QVERIFY(!out.ok);
        QVERIFY(run.proposals.empty());
    }
};

MG_QTEST_APPLESS_MAIN(test_mcp_role_tools, TestMcpRoleTools)
#include "test_mcp_role_tools.moc"
