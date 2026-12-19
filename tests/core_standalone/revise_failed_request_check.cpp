// MG-1297 (backlog.cap_0011.ac01): the person opens a failed provider revision request from the history and revises it.
// A new request is saved (same candidate, region, profile, inclusions; new text; linked to the failed one) and nothing
// is sent: an independent counter - dispatch records counted in the workspace event log plus the calls received by a
// counting scripted mock provider owned by this check - shows zero added dispatches, and the failed request, the
// candidate and the main branch head are unchanged. Plant: a revise path that reuses the dispatch wiring (saves, then
// opens a dispatch and calls the provider) is caught by the same counter. Refusals write nothing. Qt-free; the mock is
// never a real model and nothing leaves the process.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/revision_request.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::size_t eventsOf(ws::WorkspaceStore& s, const char* kind) {
    std::size_t n = 0;
    for (const auto& e : s.read().value()->events(100000).value()) n += e.kind == kind ? 1 : 0;
    return n;
}
std::string recordOf(ws::WorkspaceStore& s, const std::string& id) {
    for (const auto& e : s.read().value()->events(100000).value())
        if (e.id.str() == id) return e.kind + "|" + e.subject.value_or("") + "|" + e.payload;
    return {};
}

// The check's own scripted mock provider: it only counts calls and answers with a failure.
struct CountingMock {
    int calls = 0;
    Result<RevisionReply> send(const RevisionDispatch&) {
        ++calls;
        return Result<RevisionReply>(Error{"ai.http.503", "scripted outage"});
    }
};

struct Counter {
    std::size_t dispatchRecords = 0;
    int mockCalls = 0;
};
Counter counted(ws::WorkspaceStore& s, const CountingMock& m) { return {eventsOf(s, kRevisionDispatchEvent), m.calls}; }
bool sentNothing(const Counter& before, const Counter& after) {
    return after.dispatchRecords == before.dispatchRecords && after.mockCalls == before.mockCalls;
}

// PLANT: a revise path that reuses the dispatch wiring.
Result<RevisionRequestView> reviseAndSendPlant(ws::WorkspaceService& song, ws::IdGenerator& ids, const std::string& id, std::string text,
                                               CountingMock& mock, ws::UtcTime at) {
    auto v = reviseFailedRevision(song, ids, id, std::move(text), TaskActor::user(), at);
    if (!v.ok()) return v;
    auto d = beginRevisionDispatch(song, ids, v.value().id, true, false, TaskActor::user(), ws::UtcTime{at.ms + 1});
    if (!d.ok()) return d.error();
    return finishRevisionDispatch(song, ids, d.value(), mock.send(d.value()), ws::UtcTime{at.ms + 2});
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "revise-failed", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    Composition seed = mgtest::modeSong();
    seed.tracks[0].notes[0].locked = true;  // the locked root makes an offline exact edit refused
    CHECK(person.edit(seed, "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    const ws::TaskId task = parent.record.task;
    CountingMock mock;

    // A provider request sent to the counting mock; its outcome is recorded as failed.
    RevisionRequestSpec prov;
    prov.parent = parent.recordHash;
    prov.text = "Make the passing tone lead into bar 2 more smoothly.";
    prov.fromBar = 1;
    prov.toBar = 1;
    prov.tracks = {"Bass"};
    prov.route = RevisionRoute::Provider;
    prov.providerProfile = "pp_00000000000000a1";
    prov.model = "scripted-mock";
    prov.mock = true;
    auto failedReq = saveRevisionRequest(song, ids, prov, TaskActor::user(), ws::UtcTime{1700000400000}).take();
    auto d = beginRevisionDispatch(song, ids, failedReq.id, true, false, TaskActor::user(), ws::UtcTime{1700000401000}).take();
    auto failed = finishRevisionDispatch(song, ids, d, mock.send(d), ws::UtcTime{1700000402000});
    CHECK(failed.ok() && failed.value().state == RevisionState::Failed && failed.value().dispatches == 1 && mock.calls == 1);

    // History: the person finds the failed request.
    auto history = revisionRequests(song, task).take();
    CHECK(history.size() == 1 && history[0].state == RevisionState::Failed && history[0].revises.empty());
    const RevisionRequestView before = loadRevisionRequest(song, failedReq.id).take();
    const std::string recordBefore = recordOf(store, failedReq.id);
    const auto parentBefore = loadCandidate(song, parent.recordHash).take();
    const std::string mainBefore = song.snapshot("main").take().token.str();
    const Counter c0 = counted(store, mock);

    // ---- Revise: saved, linked, nothing sent ------------------------------------------------------------------------
    const std::string newText = "Keep the passing tone but land on the root of bar 2.";
    auto rev = reviseFailedRevision(song, ids, failedReq.id, newText, TaskActor::user(), ws::UtcTime{1700000403000});
    CHECK(rev.ok());
    const RevisionRequestView& nv = rev.value();
    CHECK(nv.id != failedReq.id && nv.revises == failedReq.id && nv.text == newText);
    CHECK(nv.state == RevisionState::Saved && nv.dispatches == 0 && nv.child.empty());
    CHECK(nv.parent == before.parent && nv.task == before.task && nv.route == RevisionRoute::Provider);
    CHECK(nv.providerProfile == before.providerProfile && nv.model == before.model && nv.mock == before.mock);
    CHECK(nv.included == before.included && nv.payloadHash.size() == 64 && nv.payloadHash != before.payloadHash);
    // The original, the candidate and the branch head are unchanged.
    const RevisionRequestView after = loadRevisionRequest(song, failedReq.id).take();
    CHECK(after.text == before.text && after.state == before.state && after.code == before.code && after.dispatches == before.dispatches);
    CHECK(after.payloadHash == before.payloadHash && after.revises.empty());
    CHECK(recordOf(store, failedReq.id) == recordBefore);
    auto parentAfter = loadCandidate(song, parent.recordHash).take();
    CHECK(parentAfter.record == parentBefore.record && parentAfter.patch == parentBefore.patch);
    CHECK(song.snapshot("main").take().token.str() == mainBefore);
    // The independent counter: zero added dispatches, zero provider calls.
    const Counter c1 = counted(store, mock);
    std::printf("revise: dispatch records +%zu, mock calls +%d\n", c1.dispatchRecords - c0.dispatchRecords, c1.mockCalls - c0.mockCalls);
    CHECK(sentNothing(c0, c1));
    // The history lists both, linked.
    history = revisionRequests(song, task).take();
    CHECK(history.size() == 2 && history[1].revises == failedReq.id && history[1].state == RevisionState::Saved);
    // The revised request is sent only through the consent-gated dispatch.
    CHECK(beginRevisionDispatch(song, ids, nv.id, false, false, TaskActor::user(), ws::UtcTime{1700000404000}).error().code ==
          "orch.revision.consent");
    CHECK(sentNothing(c0, counted(store, mock)));

    // A second revision of the same failed request is a separate request.
    auto rev2 = reviseFailedRevision(song, ids, failedReq.id, "Try a chromatic approach instead.", TaskActor::user(), ws::UtcTime{1700000405000});
    CHECK(rev2.ok() && rev2.value().id != nv.id && rev2.value().revises == failedReq.id);
    CHECK(sentNothing(c0, counted(store, mock)));

    // ---- Refusals write nothing -------------------------------------------------------------------------------------
    std::size_t e0 = events(store);
    CHECK(reviseFailedRevision(song, ids, nv.id, "x y z", TaskActor::user(), ws::UtcTime{9}).error().code == "orch.revision.not_failed");  // saved
    CHECK(reviseFailedRevision(song, ids, "ev_unknown", "x y z", TaskActor::user(), ws::UtcTime{9}).error().code == "orch.revision.unknown");
    CHECK(reviseFailedRevision(song, ids, failedReq.id, "x y z", TaskActor::agent("bass_specialist"), ws::UtcTime{9}).error().code ==
          "orch.revision.not_permitted");
    CHECK(reviseFailedRevision(song, ids, failedReq.id, "", TaskActor::user(), ws::UtcTime{9}).error().code == "orch.revision.text");
    CHECK(reviseFailedRevision(song, ids, failedReq.id, "use sk-ant-fake99999999 please", TaskActor::user(), ws::UtcTime{9}).error().code ==
          "orch.revision.text");
    CHECK(events(store) == e0);
    // Uncertain (dispatched, no outcome) is never revised.
    auto unc = saveRevisionRequest(song, ids, prov, TaskActor::user(), ws::UtcTime{1700000406000}).take();
    auto ud = beginRevisionDispatch(song, ids, unc.id, true, false, TaskActor::user(), ws::UtcTime{1700000407000}).take();
    (void)ud;
    e0 = events(store);
    const Counter cu = counted(store, mock);
    auto ur = reviseFailedRevision(song, ids, unc.id, "x y z", TaskActor::user(), ws::UtcTime{10});
    CHECK(!ur.ok() && ur.error().code == "orch.revision.not_failed" && ur.error().message.find("uncertain") != std::string::npos);
    CHECK(events(store) == e0 && sentNothing(cu, counted(store, mock)));
    // Read-only refuses.
    store.setReadOnly(true);
    {
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(reviseFailedRevision(ro, ids, failedReq.id, "x y z", TaskActor::user(), ws::UtcTime{11}).error().code == "ws.service.read_only");
    }
    store.setReadOnly(false);

    // ---- Refused offline request: the edit is kept, saved not applied ------------------------------------------------
    const auto pb = loadCandidate(song, parent.recordHash).take();
    RevisionRequestSpec lockedEdit;
    lockedEdit.parent = parent.recordHash;
    lockedEdit.text = "Move the root.";
    lockedEdit.fromBar = 1;
    lockedEdit.toBar = 1;
    lockedEdit.tracks = {"Bass"};
    NotePatch touch;
    touch.modify = {NoteModify{pb.envelope.score.tracks[0].notes[0].id, 41, std::nullopt, std::nullopt, std::nullopt}};  // the locked root
    lockedEdit.exactEdit = touch;
    auto ls = saveRevisionRequest(song, ids, lockedEdit, TaskActor::user(), ws::UtcTime{1700000408000});
    CHECK(ls.ok());
    auto lr = applyOfflineRevision(song, ids, ls.value().id, TaskActor::user(), ws::UtcTime{1700000409000});
    CHECK(lr.ok() && lr.value().state == RevisionState::Refused && lr.value().code == "orch.correction.locked");
    const std::size_t cands = listCandidates(song, task).take().size();
    const Counter co = counted(store, mock);
    auto orv = reviseFailedRevision(song, ids, ls.value().id, "Move the root a step.", TaskActor::user(), ws::UtcTime{1700000410000});
    CHECK(orv.ok() && orv.value().state == RevisionState::Saved && orv.value().route == RevisionRoute::Offline &&
          orv.value().revises == ls.value().id);
    CHECK(listCandidates(song, task).take().size() == cands);  // saved, not applied
    CHECK(sentNothing(co, counted(store, mock)));
    // The kept exact edit: applying the revision explicitly is still refused the same way (the edit was copied).
    auto again = applyOfflineRevision(song, ids, orv.value().id, TaskActor::user(), ws::UtcTime{1700000410500});
    CHECK(again.ok() && again.value().state == RevisionState::Refused && again.value().code == "orch.correction.locked");

    // A stored offline request (the edit applied) is not failed: refused, nothing written or sent.
    {
        RevisionRequestSpec okEdit = lockedEdit;
        okEdit.text = "Raise the second note.";
        NotePatch second;
        second.modify = {NoteModify{pb.envelope.score.tracks[0].notes[1].id, 45, std::nullopt, std::nullopt, std::nullopt}};
        okEdit.exactEdit = second;
        auto ss = saveRevisionRequest(song, ids, okEdit, TaskActor::user(), ws::UtcTime{1700000410600});
        CHECK(ss.ok());
        auto sa = applyOfflineRevision(song, ids, ss.value().id, TaskActor::user(), ws::UtcTime{1700000410700});
        CHECK(sa.ok() && sa.value().state == RevisionState::Stored);
        const auto es = events(store);
        const Counter cs = counted(store, mock);
        auto sr = reviseFailedRevision(song, ids, ss.value().id, "x y z", TaskActor::user(), ws::UtcTime{1700000410800});
        CHECK(!sr.ok() && sr.error().code == "orch.revision.not_failed");
        CHECK(events(store) == es && sentNothing(cs, counted(store, mock)));
    }

    // ---- PLANT: reuse of the dispatch wiring is caught ---------------------------------------------------------------
    const Counter p0 = counted(store, mock);
    auto planted = reviseAndSendPlant(song, ids, failedReq.id, "Planted: revise and send.", mock, ws::UtcTime{1700000411000});
    CHECK(planted.ok());
    const Counter p1 = counted(store, mock);
    std::printf("plant: dispatch records +%zu, mock calls +%d\n", p1.dispatchRecords - p0.dispatchRecords, p1.mockCalls - p0.mockCalls);
    CHECK(!sentNothing(p0, p1));
    CHECK(p1.dispatchRecords == p0.dispatchRecords + 1 && p1.mockCalls == p0.mockCalls + 1);

    std::printf("revise_failed_request_check: OK\n");
    return 0;
}

MG_TEST_MAIN(revise_failed_request_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "revise_failed_request_check: unexpected exception: %s\n", e.what());
        return 1;
    }
}
