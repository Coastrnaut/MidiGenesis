// MG-2900 (core.rejection_sources): a rejection made in any place is listed, refuses the promotion and can be taken back; the
// restored proposal is the same proposal. In memory, Qt-free, offline, scripted music. One song for each source: the approval
// inbox, Candidate decisions and the command line as written now, and the inbox, the composer session and the command line as
// older programs wrote them. (The composer session as written now needs the window: test_mg2900_restore_every_rejection.)
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

// A guided session whose bass task waits for the person's decision on one stored proposal.
struct Song {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::WorkspaceService service = ws::WorkspaceService::create(store, "Rejections", ids).take();
    ws::DocumentBridge person = ws::DocumentBridge::attach(service).take();
    SessionService sessions{store, ids, mgtest::StepClock{}};
    GuidedMode guided{service, sessions, ids, mgtest::StepClock{}};
    ws::SessionId session;
    std::string record;  // the proposal's record hash
    ws::RevisionId version;
    std::string hash;

    int make() {
        CHECK(person.edit(mgtest::modeSong(), "seed").ok());
        session = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        CHECK(guided.decidePlan(session, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            return r.ok() ? okStatus() : Status(r.error());
        };
        const auto move = [&](const char* key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, session, key, to, a, gated); };
        for (const char* key : {"form@song", "harmony@song", "motif@song"})
            for (const auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(move(key, to, TaskActor::systemActor()).ok());
        CHECK(move("bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
        auto made = mgtest::produceCandidate(service, sessions, session, "bass@s01", "main");
        CHECK(made.ok());
        CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        record = made->recordHash;
        version = made->record.candidateRevision;
        hash = made->record.candidateHash;
        return 0;
    }
    bool append(const char* kind, const std::string& subject, const std::string& payload) {
        auto tx = store.write();
        return tx.ok() &&
               tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), kind, subject, payload, ws::UtcTime{1700000900000}}).ok() &&
               tx.value()->commit().ok();
    }
    std::string promotion() {  // the refusal code, empty when the promotion is offered
        auto staged = ws::stagePromotion(service, "main", version.str(), hash);
        return staged.ok() ? std::string() : staged.error().code;
    }
    std::size_t events() { return store.read().take()->events(1000000).take().size(); }
    std::string commandRecord() const {
        Json j = Json::object();
        j["schema"] = "mg.studio.proposal/1";
        j["id"] = version.str();
        j["candidate_hash"] = hash;
        j["state"] = "rejected";
        j["reason"] = "no";
        return j.dump();
    }
};

using Reject = std::function<bool(Song&)>;

bool inInbox(Song& s) { return s.guided.decidePatch(s.session, s.person, s.record, DecisionChoice::Reject, TaskActor::user(), "no").ok(); }
bool inDecisions(Song& s) { return rejectCandidate(s.service, s.ids, {s.record, s.hash}, "no", ws::Actor::user(), ws::UtcTime{1700000900000}).ok(); }
bool onCommandLine(Song& s) {
    return s.append(ws::kCandidateRejectedEvent, s.version.str(), rejectionPayload(s.version, s.hash, {}, ws::Actor::user(), "no")) &&
           s.append(ws::kStudioProposalRejectedEvent, s.version.str(), s.commandRecord());
}
bool olderCommandLine(Song& s) { return s.append(ws::kStudioProposalRejectedEvent, s.version.str(), s.commandRecord()); }
bool olderInbox(Song& s) {
    Json j = Json::object();
    j["schema"] = "mg.mode.decision/1";
    j["subject"] = "patch";
    j["choice"] = "reject";
    j["candidate"] = s.record;
    j["actor"] = "user";
    j["rationale"] = "no";
    return s.append("mode.decision", s.session.str(), j.dump());
}
bool olderComposerSession(Song& s) {
    ws::SessionRecord r;
    r.origin = "plan";
    r.status = "awaiting_approval";
    ws::SessionProposalRecord p;
    p.id = "p1";
    p.role = "bass_specialist";
    p.status = "rejected";
    p.candidateRevision = s.version;
    p.candidateHash = s.hash;
    r.proposals.push_back(p);
    return ws::saveDraft(s.service, "main", ws::kSessionDraftKey, ws::sessionRecordToJson(r).dump(), ws::CheckpointReason::Manual).ok();
}

// MG-4387 (FR-012): the start mark of an older program stands on the saved state; it is still found.
bool olderComposerSessionUnderAStart(Song& s) {
    return olderComposerSession(s) && s.service.checkpoint("main", ws::CheckpointReason::Stage, ws::DraftBundle{}.dump(), ws::Actor::user()).ok();
}

// MG-4387 (FR-012): the clean-up never takes a branch away on which something was typed, also when a start mark stands on that text.
int cleanUpKeepsTypedText() {
    Song s;
    if (s.make() != 0) return 1;
    const auto offered = [&]() -> const ws::CleanupCandidate* {
        static std::vector<ws::CleanupCandidate> all;
        auto now = ws::cleanupCandidates(*s.store.read().take());
        all = now.ok() ? std::move(now).take() : std::vector<ws::CleanupCandidate>{};
        return all.size() == 1 ? &all.front() : nullptr;
    };
    CHECK(offered());
    const std::string branch = offered()->branch.str();
    CHECK(ws::saveDraft(s.service, branch, "mgl.source", "typed").ok());
    CHECK(s.service.checkpoint(branch, ws::CheckpointReason::Stage, ws::DraftBundle{}.dump(), ws::Actor::user()).ok());
    const auto* c = offered();
    CHECK(c && !c->eligible && std::count(c->reasons.begin(), c->reasons.end(), "checkpoint") == 1);
    CHECK(ws::latestDrafts(s.service, branch)->get("mgl.source") == std::string("typed"));
    return 0;
}

// AC-1, AC-2, AC-4, AC-5, AC-7: rejected, reopened, restored, promoted.
int takeBack(const char* name, const Reject& reject) {
    std::printf("source: %s\n", name);
    Song s;
    if (s.make() != 0) return 1;
    CHECK(s.promotion().empty());  // offered before, so a refusal for another reason can't pass
    const auto before = s.service.snapshotAt(s.version.str()).take();
    const auto recordBefore = loadCandidate(s.service, s.record).take().record;
    CHECK(reject(s));

    auto again = ws::WorkspaceService::open(s.store);
    CHECK(again.ok());
    auto& song = again.value();
    auto d = candidateDisposition(song, s.version);
    CHECK(d.ok() && d->rejected && d->history.size() == 1 && d->history[0].kind == "rejected" && d->history[0].actor == "user");
    auto listed = rejectedCandidates(song);
    CHECK(listed.ok() && listed->size() == 1 && listed->front().candidate == s.version);
    CHECK(rejectionOptions(song, s.version)->canReinstate);
    CHECK(s.promotion() == "ws.promote.rejected");
    // Approving the stored proposal directly is refused as well (the inbox and the composer session do that).
    CHECK(s.person.refresh().ok());
    auto approved = ws::acceptStoredCandidate(s.person, s.version, s.hash, song.snapshot("main").take().token.str(), "take it");
    CHECK(!approved.ok() && approved.error().code == "ws.promote.rejected");
    auto marks = ws::cleanupCandidates(*song.store().read().take());
    CHECK(marks.ok() && marks->size() == 1 && marks->front().rejected);

    const std::string head = song.snapshot("main").take().token.str();
    const auto task = [&] {
        const auto view = s.sessions.load(s.session).take();
        const auto* t = view.task("bass@s01");
        return std::string(taskStateName(t->state)) + "/" + std::to_string(t->transitionCount());
    };
    const std::string taskBefore = task();
    // Stopped before the write: rejected. Stopped after it: open.
    s.store.failNextCommitForTest();
    CHECK(!reinstateCandidate(song, s.ids, s.version, "", ws::Actor::user(), ws::UtcTime{1700001000000}).ok());
    CHECK(candidateDisposition(song, s.version)->rejected && s.promotion() == "ws.promote.rejected");
    const std::size_t stored = s.events();
    s.store.reportNextCommitFailedForTest();
    CHECK(!reinstateCandidate(song, s.ids, s.version, "second thoughts", ws::Actor::user(), ws::UtcTime{1700001000000}).ok());
    CHECK(s.events() == stored + 1);
    d = candidateDisposition(song, s.version);
    CHECK(d.ok() && !d->rejected && d->history.size() == 2 && d->history[0].kind == "rejected" && d->history[1].kind == "reinstated");
    CHECK(d->history[1].rationale == "second thoughts");
    auto twice = reinstateCandidate(song, s.ids, s.version, "", ws::Actor::user(), ws::UtcTime{1700001100000});
    CHECK(!twice.ok() && twice.error().code == "cand.reject.not_rejected" && s.events() == stored + 1);

    // The same proposal; the song and the task are untouched; nothing was sent.
    const auto after = song.snapshotAt(s.version.str()).take();
    CHECK(after.revision.envelopeHash == before.revision.envelopeHash && ws::envelopeHash(after.envelope) == ws::envelopeHash(before.envelope));
    const auto recordAfter = loadCandidate(song, s.record).take().record;
    CHECK(recordAfter.candidateRevision == s.version && recordAfter.provenance == recordBefore.provenance);
    CHECK(recordAfter.provenance.role == "bass_specialist" && recordAfter.provenance.providerProfile == "offline" &&
          recordAfter.provenance.model == "scripted-fixture");
    CHECK(song.snapshot("main").take().token.str() == head && task() == taskBefore);
    CHECK(s.store.read().take()->attemptsForSession(s.session).take().empty());
    CHECK(rejectedCandidates(song)->empty());
    CHECK(!ws::cleanupCandidates(*song.store().read().take())->front().rejected);

    // Rejected again counts again; restored again it is promoted.
    CHECK(rejectCandidate(song, s.ids, {s.record, s.hash}, "still no", ws::Actor::user(), ws::UtcTime{1700001200000}).ok());
    CHECK(s.promotion() == "ws.promote.rejected");
    CHECK(reinstateCandidate(song, s.ids, s.version, "", ws::Actor::user(), ws::UtcTime{1700001300000}).ok());
    auto staged = ws::stagePromotion(s.service, "main", s.version.str(), s.hash);
    CHECK(staged.ok());
    CHECK(s.person.refresh().ok());
    CHECK(ws::commitPromotion(s.person, staged.value(), "take it").ok());
    CHECK(song.snapshot("main").take().token.str() != head);
    return 0;
}

// A damaged restoration opens nothing, at promotion either; Restore works again.
int damagedRestoration() {
    Song s;
    if (s.make() != 0) return 1;
    CHECK(inDecisions(s));
    for (const char* payload : {"{}", "{\"schema\":"}) CHECK(s.append(ws::kCandidateReinstatedEvent, s.version.str(), payload));
    CHECK(candidateDisposition(s.service, s.version)->rejected);
    CHECK(s.promotion() == "ws.promote.rejected");
    CHECK(reinstateCandidate(s.service, s.ids, s.version, "", ws::Actor::user(), ws::UtcTime{1700001000000}).ok());
    CHECK(s.promotion().empty());
    return 0;
}

// The inbox stores its decision and the shared record together or not at all; an already rejected version gets no second record.
int inboxInOneStep() {
    Song s;
    if (s.make() != 0) return 1;
    const auto state = [](Song& x) { return x.sessions.load(x.session).value().task("bass@s01")->state; };
    const auto decisions = [](Song& x) {
        std::size_t n = 0;
        for (const auto& e : x.store.read().take()->eventsFor(x.session.str()).take()) n += e.kind == "mode.decision" && e.payload.find(x.record) != std::string::npos;
        return n;
    };
    const std::size_t before = s.events(), commits = s.store.publishedCommitsForTest();
    s.store.failNextCommitForTest();  // stopped before the write: neither the task, nor the decision, nor the shared record
    CHECK(!inInbox(s));
    CHECK(!candidateDisposition(s.service, s.version)->rejected && s.promotion().empty());
    CHECK(state(s) == TaskState::WaitingApproval && decisions(s) == 0 && s.events() == before);
    CHECK(inInbox(s));
    CHECK(s.store.publishedCommitsForTest() == commits + 1);  // one write, so no stop can come between the three
    CHECK(state(s) != TaskState::WaitingApproval && decisions(s) == 1);
    const auto shared = [&] {
        std::size_t n = 0;
        for (const auto& e : s.store.read().take()->eventsFor(s.version.str()).take()) n += e.kind == ws::kCandidateRejectedEvent;
        return n;
    };
    CHECK(shared() == 1);
    CHECK(candidateDisposition(s.service, s.version)->history[0].rationale == "no");

    Song u;  // stopped right after the write, before the answer came back: all three are there, and a second try adds nothing
    if (u.make() != 0) return 1;
    u.store.reportNextCommitFailedForTest();
    CHECK(!inInbox(u));
    CHECK(candidateDisposition(u.service, u.version)->rejected && u.promotion() == "ws.promote.rejected");
    CHECK(state(u) != TaskState::WaitingApproval && decisions(u) == 1);
    const std::size_t after = u.events();
    CHECK(!inInbox(u) && u.events() == after);

    Song t;
    if (t.make() != 0) return 1;
    CHECK(inDecisions(t));
    CHECK(inInbox(t));
    CHECK(candidateDisposition(t.service, t.version)->history.size() == 1);
    return 0;
}

// The window asks at every save: the song's records are read again only when there is a new one.
int readOnce() {
    Song s;
    if (s.make() != 0) return 1;
    ws::RejectedVersions kept;
    const auto rejected = [&] {
        const auto now = kept.now(*s.store.read().take());
        return now.ok() && now->count(s.version) == 1;
    };
    for (int i = 0; i < 3; ++i) CHECK(!rejected());
    CHECK(kept.reads() == 1);
    CHECK(inDecisions(s));
    for (int i = 0; i < 3; ++i) CHECK(rejected());
    CHECK(kept.reads() == 2);
    CHECK(reinstateCandidate(s.service, s.ids, s.version, "", ws::Actor::user(), ws::UtcTime{1700001000000}).ok());
    CHECK(!rejected() && kept.reads() == 3);
    CHECK(olderComposerSession(s));  // the session's saved state counts too: saving it writes a record
    CHECK(!rejected() && kept.reads() == 4);
    return 0;
}

}  // namespace

MG_TEST_MAIN(rejection_sources_check) {
    int bad = 0;
    bad += takeBack("approval inbox", inInbox);
    bad += takeBack("Candidate decisions", inDecisions);
    bad += takeBack("command line", onCommandLine);
    bad += takeBack("command line, older", olderCommandLine);
    bad += takeBack("approval inbox, older", olderInbox);
    bad += takeBack("composer session, older", olderComposerSession);
    bad += takeBack("composer session, older, under a start mark", olderComposerSessionUnderAStart);
    bad += cleanUpKeepsTypedText();
    bad += damagedRestoration();
    bad += inboxInOneStep();
    bad += readOnce();
    if (bad) return 1;
    std::printf("rejection_sources_check: OK\n");
    return 0;
}
