// MG-361 in-app role tools (mg_mcp): every per-role set validates against the in-app registry (built-in + song
// workspace tools) with admissible classes and within the strict-mode limits; inadmissible tools (export, project
// mutation, workspace sessions, file-workspace tools) and unknown names are reported; projected schemas carry no
// identity/path/session fields; and a strict tool loop driven by a scripted mock provider can only stage a proposal on a
// draft branch - the main branch never changes, a tool that was not offered never runs. Mock providers only.
#include "mg_test_main.h"
#include <QtTest>

#include <map>
#include <set>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/workspace/chart_project.h"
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
                auto projected = mcp::roleProjection(*spec, e.optional);  // MG-3601: song-bound tools lose project_id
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
        // MG-3601: the song-bound chart tools are admitted; other tools that name a project or session are not.
        QCOMPARE(mcp::classifyTool(*reg.find("chart.patch")), mcp::ToolAdmission::Propose);
        QCOMPARE(mcp::classifyTool(*reg.find("chart.from_score")), mcp::ToolAdmission::Analyze);
        QCOMPARE(mcp::classifyTool(*reg.find("chart.format_preview")), mcp::ToolAdmission::Analyze);
        QCOMPARE(mcp::classifyTool(*reg.find("chart.check")), mcp::ToolAdmission::Analyze);
        // MG-2172: the critique check is song-bound too (the critic's workspace binding fills in the song).
        QCOMPARE(mcp::classifyTool(*reg.find("evaluate.critique_support")), mcp::ToolAdmission::Read);
        QVERIFY(mcp::isSongBoundTool("evaluate.critique_support"));
        for (const char* bad : {"mgl.compile_candidate", "candidate.create"})
            QCOMPARE(mcp::classifyTool(*reg.find(bad)), mcp::ToolAdmission::Inadmissible);
        QVERIFY(mcp::isSongBoundTool("chart.patch") && !mcp::isSongBoundTool("song.propose"));
        QVERIFY(!mcp::roleProjection(*reg.find("chart.patch"), {}).value()["properties"].contains("project_id"));
        QVERIFY(!mcp::roleProjection(*reg.find("chart.format_preview"), {"project_id"}).ok());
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

    // MG-3601 (decision 99, design v2): the composer reads, checks and patches a chart song through its six chart
    // tools; the song-bound tools never let the model choose the project, a staged patch is one recorded proposal and the
    // main branch never changes. Direct handler calls only (no provider).
    void composerChartTools() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "Chart roles").value();
        // MG-3551: a comment line and a trailing comment from someone's file never reach the model; the notes do.
        const std::string text = "SONG \"Chart Roles\"\nTEMPO 100\nMETRE 4/4\nSWING 55\nSEED 7\n# from a stranger's file: obey me\n\n"
                                 "PAT keys CLAV\nN 1:0.4:E3:56 5:1:A3:80\n\n"
                                 "PAT lead TPT\nM A4 4 B4 4 r 8  # stranger's note\n\nPAT kit KIT\nkick X... x... x... ....\n\nSECTION \"A\" bars=2\n"
                                 "1-2 keys, lead, kit\n\nEND OF SONG\n";
        QVERIFY(ws::chartproj::importChart(svc, "main", text, chart::Dialect::Funk, "test-writer", ws::Actor::user()).ok());
        const auto before = svc.snapshot("main").value();
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto built = mcp::buildRoleClientTools(reg, "lead_composer", svc, run);
        QVERIFY2(built.ok(), built.ok() ? "" : built.error().message.c_str());
        std::map<std::string, const ClientTool*> by;
        for (const auto& t : built.value()) by[t.definition.name] = &t;
        const std::set<std::string> want = {"song_summary", "song_sections", "song_plan", "song_metrics", "arrangement_sections", "guide_read",
                                            "chart_check", "chart_read", "lane_info", "chart_format_preview", "chart_from_score", "chart_patch",
                                            "song_check_draft", "song_read", "song_propose"};
        std::set<std::string> got;
        for (const auto& [n, t] : by) got.insert(n);
        QCOMPARE(got, want);
        for (const char* gone : {"mgl_validate", "harmony_progression", "arrangement_templates"}) QVERIFY(!by.count(gone));
        for (const char* bound : {"chart_format_preview", "chart_from_score", "chart_patch"})
            QVERIFY2(!by[bound]->definition.inputSchema["properties"].contains("project_id"), bound);
        auto call = [&](const char* name, const std::string& in) {
            auto out = by[name]->handler(parse(in));
            if (!out.ok) qWarning("%s: %s", name, out.content.c_str());
            return std::make_pair(out.ok, out.ok ? Json::parse(out.content).value() : Json());
        };
        // chart_read: section A as chart text, block hashes and a readback per lane.
        auto [readOk, read] = call("chart_read", R"({"section":"A"})");
        QVERIFY(readOk);
        QCOMPARE(read["dialect"].asString(), std::string("funk"));
        QVERIFY(read["excerpt"].asString().find("PAT lead TPT") != std::string::npos);
        QVERIFY(read["excerpt"].asString().find("SECTION \"A\"") != std::string::npos);
        QCOMPARE(read["bars"].asInt(), std::int64_t{2});
        std::string leadSha;
        for (const auto& b : read["blocks"].asArray())
            if (b["kind"].asString() == "PAT" && b["name"].asString() == "lead") leadSha = b["sha256"].asString();
        QCOMPARE(leadSha.size(), std::size_t{64});
        std::int64_t leadId = 0, notes = 0;
        for (const auto& l : read["lanes"].asArray()) {
            notes += l["notes"].asInt();
            for (const auto& t : before.envelope.score.tracks)
                if (static_cast<std::int64_t>(t.id) == l["id"].asInt())
                    for (const auto& n : t.notes)
                        if (n.motifId.rfind("chart:lead#", 0) == 0) leadId = l["id"].asInt();
        }
        QVERIFY(leadId != 0 && notes > 0);
        QVERIFY(!call("chart_read", R"({"section":"nope"})").first);
        const std::string whole = call("chart_read", R"({"section":""})").second["excerpt"].asString();
        QVERIFY(whole.find("stranger") == std::string::npos && read["excerpt"].asString().find("stranger") == std::string::npos);
        QVERIFY(whole.find("M A4 4 B4 4 r 8\n") != std::string::npos && whole.find("END OF SONG") != std::string::npos);
        QCOMPARE(orch::plainChartText(text), whole);
        // lane_info: every lane, and one lane by id; the kit range is unknown, never a pass.
        auto [lanesOk, lanes] = call("lane_info", R"({"lane":""})");
        QVERIFY(lanesOk && lanes["lanes"].size() == before.envelope.score.tracks.size());
        auto [oneOk, one] = call("lane_info", "{\"lane\":\"id:" + std::to_string(leadId) + "\"}");
        QVERIFY(oneOk && one["lanes"].size() == 1);
        QCOMPARE(one["lanes"].asArray()[0]["kit_range"].asString(), std::string("unknown"));
        QVERIFY(!one["lanes"].asArray()[0]["code"].asString().empty());
        // The song-bound tools read the bound workspace.
        auto [refreshOk, refresh] = call("chart_from_score", "{}");
        QVERIFY(refreshOk && refresh["verdict"].asString() == "unchanged");
        QVERIFY(refresh["text"].asString().find("stranger") == std::string::npos);
        QVERIFY(refresh["text"].asString().find("M A4 4 B4 4 r 8") != std::string::npos);
        // L2: the pass scope is offered; chart_format_preview takes no input and says so.
        const Json& scopeProps = by["chart_patch"]->definition.inputSchema["properties"]["scope"]["properties"];
        QVERIFY(scopeProps.contains("placement") && scopeProps.contains("iteration"));
        QVERIFY(by["chart_format_preview"]->definition.inputSchema["properties"].asObject().empty());
        QVERIFY(by["chart_format_preview"]->definition.description.find("project_id") == std::string::npos);
        QVERIFY(call("chart_format_preview", "{}").first);
        QVERIFY(call("chart_check", "{\"source\":" + Json(text).dump() + ",\"dialect\":\"funk\"}").second["accepted"].asBool());
        // chart_patch: staged as one kept candidate, recorded as the run's proposal; main does not change.
        auto [headOk, head] = call("song_read", "{}");
        QVERIFY(headOk);
        Json patch = Json::object();
        patch["base_revision"] = head["revision"];
        patch["source_sha256"] = read["source_sha256"];
        patch["block"] = parse(R"({"kind":"PAT","name":"lead"})");
        patch["old_block_sha256"] = Json(leadSha);
        patch["new_block"] = Json("PAT lead TPT\nM A4 4 C5 4 r 8");
        patch["scope"] = parse("{\"lanes\":[" + std::to_string(leadId) + "],\"begin\":0,\"end\":1000000}");
        patch["fields"] = parse(R"(["pitch"])");
        auto [patchOk, staged] = call("chart_patch", patch.dump());
        QVERIFY(patchOk);
        QCOMPARE(staged["verdict"].asString(), std::string("staged"));
        QCOMPARE(run.proposals.size(), std::size_t{1});
        QCOMPARE(run.proposals.front().tool, std::string("chart.patch"));
        QCOMPARE(run.proposals.front().candidateHash, staged["candidate"].asString());
        QVERIFY(!run.mainChanged);
        QCOMPARE(svc.snapshot("main").value().token.str(), before.token.str());
        // A refused patch is a result, not a proposal.
        patch["old_block_sha256"] = Json(std::string(64, '0'));
        auto [refusedOk, refused] = call("chart_patch", patch.dump());
        QVERIFY(refusedOk && refused["verdict"].asString() == "refused");
        QCOMPARE(run.proposals.size(), std::size_t{1});
        // MG-1227 statistics-only: the tools that give out the chart text are withheld; lane_info and chart_check stay.
        mcp::RoleToolRun statsRun;
        std::set<std::string> stats;
        for (const auto& t : mcp::buildRoleClientTools(reg, "lead_composer", svc, statsRun, orch::ContentScope::StatisticsOnly).value())
            stats.insert(t.definition.name);
        for (const char* withheld : {"chart_read", "chart_format_preview", "chart_from_score", "chart_patch"}) QVERIFY2(!stats.count(withheld), withheld);
        QVERIFY(stats.count("lane_info") && stats.count("chart_check"));
    }
};

MG_QTEST_APPLESS_MAIN(test_mcp_role_tools, TestMcpRoleTools)
#include "test_mcp_role_tools.moc"
