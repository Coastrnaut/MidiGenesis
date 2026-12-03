// Qt-free MG-455 proposal detail check (mg_core only; every preset including core-only): the detail of a stored
// candidate equals its records - role and profile title, recorded profile, model label and mock flag, base and
// candidate versions, the exact added note (Bass, bar 1 beat 3, ticks 960-1440), the changed region and tracks,
// base -> candidate symbolic measures with unknowns kept unknown, a linked audit row; without a recorded summary it
// says so; a recorded summary is shown under "Summary supplied with the result" with the disclaimer and never as
// reasoning; recording is validated, idempotent, refuses a different second summary and read-only workspaces; viewing
// writes nothing; a stale base is reported after main moves; modified and removed notes are described before -> after.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/workspace/provider_audit.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
bool noReasoningClaim(const std::string& t) {
    for (const char* bad : {"chain of thought", "chain-of-thought", "Chain of thought", "thinking", "Thinking", "thought process", "reasoning trace",
                            "Reasoning:", "the model reasoned", "Why the model"})
        if (t.find(bad) != std::string::npos) return false;
    return true;
}
}  // namespace

MG_TEST_MAIN(proposal_detail_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "detail", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
    const auto base = song.snapshot("main").take();

    const std::size_t before = events(store);
    auto d = proposalDetail(song, cand.recordHash);
    CHECK(d.ok());
    const auto& v = d.value();
    CHECK(events(store) == before);
    CHECK(v.role == "bass_specialist" && !v.roleTitle.empty());
    CHECK(v.providerProfile == "offline" && v.model == "scripted-fixture" && v.mock);
    CHECK(v.source.find("scripted test result (mock)") == 0);
    CHECK(v.baseRevision == base.revision.id && v.baseToken == base.token.str());
    CHECK(v.candidateRevision == cand.record.candidateRevision && v.candidateBranch == cand.record.candidateBranch);
    CHECK(v.hashesVerified && !v.stale);
    CHECK(v.changes.size() == 1 && v.changes[0].kind == ChangeKindOfNote::Added && v.changes[0].track == "Bass");
    CHECK(v.changes[0].bar == 1 && v.changes[0].beat == 3 && v.changes[0].after && v.changes[0].after->pitch == 43);
    CHECK(v.changedRegion && v.fromTick == 960 && v.toTick == 1440 && v.fromBar == 1 && v.toBar == 1);
    CHECK((v.tracks == std::vector<std::string>{"Bass"}));
    CHECK(v.footprint == cand.record.evaluation.footprint);
    CHECK(v.metricsAvailable == cand.record.evaluation.metricsAvailable);
    CHECK(v.metrics.size() == cand.record.evaluation.candidateMetrics.size());
    for (const auto& m : v.metrics)
        if (!m.base || !m.candidate) CHECK(m.text().find("unknown") != std::string::npos);
    CHECK(!v.rationale);
    const std::string t0 = v.text();
    CHECK(t0.find("No summary was recorded with this result.") != std::string::npos);
    CHECK(t0.find("not a judgement of quality") != std::string::npos || !v.metricsAvailable);
    CHECK(t0.find("No provider request is linked") != std::string::npos);
    CHECK(noReasoningClaim(t0));

    // Recording the summary that came with the result.
    CandidateRationale r{cand.recordHash, RationaleSource::Result, "Adds a passing tone on beat 3 to lead into bar 2.",
                         {Finding{"Bass", 1, "passing tone leads to the next root"}}};
    CandidateRationale ctrl = r;
    ctrl.summary = std::string("bad\x01", 4);
    CHECK(recordCandidateRationale(song, ids, ctrl, ws::UtcTime{1}).error().code == "orch.rationale.text");
    CandidateRationale longText = r;
    longText.summary.assign(kMaxSummaryBytes + 1, 'a');
    CHECK(recordCandidateRationale(song, ids, longText, ws::UtcTime{1}).error().code == "orch.rationale.text");
    CandidateRationale badFinding = r;
    badFinding.findings[0].bar = 0;
    CHECK(recordCandidateRationale(song, ids, badFinding, ws::UtcTime{1}).error().code == "orch.rationale.text");
    CHECK(recordCandidateRationale(song, ids, r, ws::UtcTime{1700000000000}).ok());
    const std::size_t afterOne = events(store);
    CHECK(recordCandidateRationale(song, ids, r, ws::UtcTime{1700000001000}).ok());  // idempotent
    CHECK(events(store) == afterOne);
    CandidateRationale other = r;
    other.summary = "Something else.";
    CHECK(recordCandidateRationale(song, ids, other, ws::UtcTime{2}).error().code == "orch.rationale.exists");
    CandidateRationale unknown = r;
    unknown.candidate = std::string(64, 'f');
    CHECK(!recordCandidateRationale(song, ids, unknown, ws::UtcTime{2}).ok());

    auto d2 = proposalDetail(song, cand.recordHash).take();
    CHECK(d2.rationale && *d2.rationale == r);
    const std::string t1 = d2.text();
    CHECK(t1.find(kRationaleHeading) != std::string::npos && t1.find(kRationaleDisclaimer) != std::string::npos);
    CHECK(t1.find("bar 1 (Bass): passing tone") != std::string::npos);
    CHECK(noReasoningClaim(t1));

    // A linked audit row (scripted mock exchange) is listed without request text.
    {
        ws::ProviderAuditLog log(store);
        ws::ProviderAuditRecord a;
        a.sessionLabel = "song";
        a.role = "bass_specialist";
        a.providerProfile = "prof_test";
        a.providerName = "scripted";
        a.providerKind = "mock";
        a.mock = true;
        a.model = "scripted-fixture";
        a.requestId = "req-1";
        a.schemaHash = std::string(64, 'a');
        a.requestHash = std::string(64, 'b');
        a.responseHash = std::string(64, 'c');
        a.stopReason = "end_turn";
        a.outcome = ws::AuditOutcome::Completed;
        a.usageKnown = true;
        a.inputTokens = 12;
        a.outputTokens = 7;
        a.createdAt = ws::UtcTime{1700000000000};
        auto seq = log.append(a);
        CHECK(seq.ok());
        CHECK(log.link(seq.value(), ws::ResultLink{cand.record.patchHash, std::nullopt, std::nullopt}).ok());
        auto d3 = proposalDetail(song, cand.recordHash).take();
        CHECK(d3.audit.size() == 1 && d3.audit[0].find("mock mock via profile prof_test") != std::string::npos);
        CHECK(d3.audit[0].find("tokens reported 12 in / 7 out") != std::string::npos);
    }

    // Read-only: viewing works, recording is refused.
    {
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(proposalDetail(ro, cand.recordHash).ok());
        CandidateRationale n2 = r;
        n2.summary = "new";
        CHECK(recordCandidateRationale(ro, ids, n2, ws::UtcTime{3}).error().code == "ws.service.read_only");
        store.setReadOnly(false);
    }

    // Stale after main moves; modified and removed notes described.
    {
        auto head = song.snapshot("main").take();
        Composition moved = head.envelope.score;
        moved.tracks[0].notes[19].velocity = 50;
        CHECK(person.edit(moved, "manual").ok());
        CHECK(proposalDetail(song, cand.recordHash).take().stale);
        auto now = song.snapshot("main").take();
        NotePatch p;
        p.modify = {NoteModify{now.envelope.score.tracks[0].notes[0].id, 45, std::nullopt, std::nullopt, 70}};
        p.remove = {now.envelope.score.tracks[0].notes[1].id};
        auto ing = checkNotePatch(now.envelope.score, IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), p);
        CHECK(ing.outcome == IngestOutcome::Accepted);
        auto stored = storeIngestedCandidate(song, ids, mgtest::taskId(sessions, sid, "bass@s01"),
                                             CandidateProvenance{"bass_specialist", "offline", "native", false}, now, ing, ws::UtcTime{5});
        CHECK(stored.ok());
        auto d4 = proposalDetail(song, stored.value().recordHash).take();
        CHECK(d4.source == "native algorithms (offline)" && !d4.mock && !d4.stale);
        CHECK(d4.changes.size() == 2);
        bool sawModified = false, sawRemoved = false;
        for (const auto& c : d4.changes) {
            if (c.kind == ChangeKindOfNote::Modified) {
                sawModified = c.text.find("pitch E2 -> A2") != std::string::npos && c.text.find("velocity") != std::string::npos;
                CHECK(c.before && c.after && c.before->pitch == 40 && c.after->pitch == 45);
            }
            if (c.kind == ChangeKindOfNote::Removed) sawRemoved = c.bar == 2 && c.text.find("removed Bass note") == 0;
        }
        CHECK(sawModified && sawRemoved);
        CHECK(d4.fromBar == 1 && d4.toBar == 2);
    }
    CHECK(!proposalDetail(song, "nope").ok());
    std::printf("proposal_detail_check: OK\n");
    return 0;
}
