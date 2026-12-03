// MG-362 role tool-run ingestion through the MG-361 bridge (mg_mcp): a scripted mock provider (labelled mock, never a
// real model) drives the bass specialist's strict tools; a valid song.propose stays a staged proposal on a draft branch
// and passes ingestion; a run whose proposal changes a locked note is quarantined with every candidate withheld; a run
// during which the person edited main is quarantined; main never changes through ingestion.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/role_ingestion.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ai;

namespace {
StructuredResponse toolUse(std::vector<ToolCall> calls) {
    StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    return r;
}
StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    return r;
}
Composition seed(bool lockSecond) {
    Composition c;
    c.title = "Role ingestion";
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
        n.locked = lockSecond && i == 1;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() {
        svc.emplace(ws::WorkspaceService::create(store, "Role ingestion").value());
        for (bool lock : {false, true}) {
            auto snap = svc->snapshot("main").value();
            ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(seed(lock)).value(),
                                  lock ? ws::ChangeKind::LockChange : ws::ChangeKind::ManualEdit, "seed", "song", {}};
            if (!svc->commit(req, ws::Actor::user()).ok()) qFatal("seed commit failed");
        }
    }
};
struct Run {
    mcp::RoleToolRun run;
    std::vector<ClientTool> tools;
    ToolLoopResult loop;
};
Run proposeRun(Song& song, const Composition& changed) {
    Run r;
    const auto reg = mcp::inAppRegistry();
    r.tools = mcp::buildRoleClientTools(reg, "bass_specialist", *song.svc, r.run).value();
    const auto head = song.svc->snapshot("main").value();
    Json propose = Json::object();
    propose["base_revision"] = Json(head.token.str());
    propose["score"] = Json(toJson(changed).dump());
    propose["reason"] = Json("bass change");
    ScriptedModelProvider provider("qwen-mock", localCompatibleCapabilities(true),
                                   {toolUse({{"call_1", "song_read", Json::parse(R"({"include_score":true})").value()}}),
                                    toolUse({{"call_2", "song_propose", propose}}), endTurn("proposed one change")});
    StructuredRequest req;
    req.model = "qwen/qwen3.8-27b";
    req.turns = {{"user", "Improve the bass line.", {}, {}}};
    req.maxTokens = 512;
    r.loop = runToolLoop(provider, req, r.tools);
    return r;
}
}  // namespace

class TestMcpRoleIngestion : public QObject {
    Q_OBJECT
private slots:
    void validProposalStaysStaged() {
        Song song;
        const auto base = song.svc->snapshot("main").value();
        Composition changed = base.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        auto r = proposeRun(song, changed);
        QVERIFY2(r.loop.ok, r.loop.failure.message.c_str());
        QCOMPARE(r.run.proposals.size(), std::size_t{1});
        const auto v = mcp::ingestRoleToolRun(*song.svc, base, orch::IngestScope::song("bass_specialist"), r.tools, r.loop, r.run);
        QVERIFY(v.outcome == orch::IngestOutcome::Accepted);
        QCOMPARE(v.staged.size(), std::size_t{1});
        QCOMPARE(v.staged.front().patch.modify.size(), std::size_t{1});
        QCOMPARE(v.callsChecked, std::size_t{2});
        QCOMPARE(v.resultsChecked, std::size_t{2});
        QCOMPARE(song.svc->snapshot("main").value().token.str(), base.token.str());
    }

    void lockedOrOutOfScopeProposalIsWithheld() {
        Song song;
        const auto base = song.svc->snapshot("main").value();
        // A lock-breaking proposal is refused by the workspace itself: nothing is staged and main is unchanged.
        Composition locked = base.envelope.score;
        locked.tracks[0].notes[1].pitch += 1;
        auto r1 = proposeRun(song, locked);
        QVERIFY(r1.run.proposals.empty());
        const auto v1 = mcp::ingestRoleToolRun(*song.svc, base, orch::IngestScope::song("bass_specialist"), r1.tools, r1.loop, r1.run);
        QVERIFY(v1.staged.empty());
        // A stored proposal outside the task scope (the task covers another track) quarantines the run.
        Composition changed = base.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        auto r2 = proposeRun(song, changed);
        QCOMPARE(r2.run.proposals.size(), std::size_t{1});
        const auto v2 = mcp::ingestRoleToolRun(*song.svc, base, orch::IngestScope::bars("bass_specialist", 1, 4, {"Keys"}), r2.tools, r2.loop, r2.run);
        QVERIFY(v2.outcome == orch::IngestOutcome::Quarantined);
        QVERIFY(v2.staged.empty());
        QCOMPARE(v2.withheld.size(), std::size_t{1});
        QCOMPARE(song.svc->snapshot("main").value().token.str(), base.token.str());
    }

    void mainChangedQuarantines() {
        Song song;
        const auto base = song.svc->snapshot("main").value();
        Composition changed = base.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        auto r = proposeRun(song, changed);
        r.run.mainChanged = true;
        const auto v = mcp::ingestRoleToolRun(*song.svc, base, orch::IngestScope::song("bass_specialist"), r.tools, r.loop, r.run);
        QVERIFY(v.outcome == orch::IngestOutcome::Quarantined);
        QVERIFY(v.staged.empty());
        QCOMPARE(v.withheld.size(), std::size_t{1});
        bool found = false;
        for (const auto& i : v.issues) found = found || i.code == "ingest.main_changed";
        QVERIFY(found);
    }
};

MG_QTEST_APPLESS_MAIN(test_mcp_role_ingestion, TestMcpRoleIngestion)
#include "test_mcp_role_ingestion.moc"
