// Qt-free MG-505 revision request check (mg_core only; every preset including core-only). A guided session's bass@s01
// candidate (bar 1 root locked) is revised. Offline route: the request (text, region, typed edit) is saved first (MG-456
// correction request + revision.request), then applied: a NEW child candidate of the same task and base, the parent
// record, patch and music byte-identical, one lineage link, main untouched; a refused edit (locked note, outside the
// region, no change) records a refused result and stores no child. Provider route (scripted mock reply, no provider):
// the minimized payload holds only in-scope notes plus the request and only what the person included (annotation note,
// preference reasons); dispatch refuses without consent, in a paused session and when the saved payload no longer
// matches; the dispatch record exists before the reply is handled; a reply outside the region is refused; an unanswered
// dispatch is uncertain after reopen and is not resent without the person's charge acknowledgement; a valid reply
// stores a child with the provider profile and model label; reopen lists every request from records; read-only refuses.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/preference_feedback.h"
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
StableId noteAt(const Composition& c, Tick start, int pitch) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start == start && n.pitch == pitch) return n.id;
    return 0;
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "revise", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    Composition seed = mgtest::modeSong();
    seed.tracks[0].notes[0].locked = true;
    CHECK(person.edit(seed, "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto other = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 47).take();
    const ws::TaskId task = parent.record.task;
    const auto parentBefore = loadCandidate(song, parent.recordHash).take();
    const StableId added = noteAt(parentBefore.envelope.score, 960, 43);
    CHECK(added != 0);
    const auto mainBefore = song.snapshot("main").take().token.str();

    // ---- Offline route -------------------------------------------------------------------------------------------
    RevisionRequestSpec off;
    off.parent = parent.recordHash;
    off.text = "Raise the passing tone a whole step.";
    off.fromBar = 1;
    off.toBar = 1;
    off.tracks = {"Bass"};
    off.notes = {added};
    off.typedEdit = NativeCorrection{NativeCorrectionKind::Transpose, 2};

    // Refusals before anything is stored.
    const std::size_t e0 = events(store);
    CHECK(saveRevisionRequest(song, ids, off, TaskActor::agent("bass_specialist"), ws::UtcTime{1}).error().code == "orch.revision.not_permitted");
    RevisionRequestSpec noText = off;
    noText.text.clear();
    CHECK(saveRevisionRequest(song, ids, noText, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.text");
    RevisionRequestSpec keyText = off;
    keyText.text = "use sk-ant-fake99999999 please";
    CHECK(saveRevisionRequest(song, ids, keyText, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.text");
    RevisionRequestSpec badRegion = off;
    badRegion.tracks = {"Cello"};
    CHECK(saveRevisionRequest(song, ids, badRegion, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.region");
    RevisionRequestSpec twoEdits = off;
    twoEdits.exactEdit = NotePatch{};
    CHECK(saveRevisionRequest(song, ids, twoEdits, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.edit");
    RevisionRequestSpec noEdit = off;
    noEdit.typedEdit.reset();
    CHECK(saveRevisionRequest(song, ids, noEdit, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.edit");
    RevisionRequestSpec zero = off;
    zero.typedEdit = NativeCorrection{NativeCorrectionKind::Transpose, 0};
    CHECK(saveRevisionRequest(song, ids, zero, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.revision.edit");
    CHECK(events(store) == e0);

    // Saved first: correction request + revision record, no child yet.
    auto saved = saveRevisionRequest(song, ids, off, TaskActor::user(), ws::UtcTime{1700000300000});
    CHECK(saved.ok() && saved.value().state == RevisionState::Saved && saved.value().task == task && saved.value().parent == parent.recordHash);
    CHECK(correctionRequests(song, task).take().size() == 1 && listCandidates(song, task).take().size() == 2);
    CHECK(saved.value().stateText().find("not been applied") != std::string::npos);
    // Apply: new child, parent untouched.
    auto applied = applyOfflineRevision(song, ids, saved.value().id, TaskActor::user(), ws::UtcTime{1700000301000});
    CHECK(applied.ok() && applied.value().state == RevisionState::Stored && !applied.value().child.empty());
    auto child = loadCandidate(song, applied.value().child).take();
    CHECK(child.record.task == task && child.record.baseRevision == parent.record.baseRevision && child.record.baseToken == parent.record.baseToken);
    CHECK(child.record.provenance.model == "native-revision:transpose" && child.record.provenance.providerProfile == "offline");
    CHECK(child.patch.add.size() == 1 && child.patch.add[0].pitch == 45);
    auto parentAfter = loadCandidate(song, parent.recordHash).take();
    CHECK(parentAfter.record == parentBefore.record && parentAfter.patch == parentBefore.patch);
    CHECK(toJson(parentAfter.envelope.score).dump() == toJson(parentBefore.envelope.score).dump());
    CHECK((lineageChain(song, task, applied.value().child).take() == std::vector<std::string>{parent.recordHash, applied.value().child}));
    CHECK(song.snapshot("main").take().token.str() == mainBefore);
    CHECK(applyOfflineRevision(song, ids, saved.value().id, TaskActor::user(), ws::UtcTime{2}).error().code == "orch.revision.done");

    // A refused offline edit: the locked root through an exact edit -> refused result, no child.
    RevisionRequestSpec lockedEdit = off;
    lockedEdit.notes.clear();
    lockedEdit.typedEdit.reset();
    NotePatch touchRoot;
    touchRoot.modify = {NoteModify{parentBefore.envelope.score.tracks[0].notes[0].id, 41, std::nullopt, std::nullopt, std::nullopt}};
    lockedEdit.exactEdit = touchRoot;
    auto ls = saveRevisionRequest(song, ids, lockedEdit, TaskActor::user(), ws::UtcTime{1700000302000}).take();
    const std::size_t candsBefore = listCandidates(song, task).take().size();
    auto lr = applyOfflineRevision(song, ids, ls.id, TaskActor::user(), ws::UtcTime{1700000303000});
    CHECK(lr.ok() && lr.value().state == RevisionState::Refused && lr.value().code == "orch.correction.locked" && lr.value().child.empty());
    CHECK(listCandidates(song, task).take().size() == candsBefore);

    // ---- Provider route (scripted mock reply; nothing is sent anywhere) ---------------------------------------------
    CHECK(saveCandidateAnnotation(song, ids, parent.recordHash, {"PRIVATE-NOTE: brighter please", true, {"keeper"}}, TaskActor::user(),
                                  ws::UtcTime{1700000304000}).ok());
    CHECK(recordPreference(song, ids, {parent.recordHash, other.recordHash, PreferenceChoice::First, "PRIVATE-REASON: the groove"}, TaskActor::user(),
                           ws::UtcTime{1700000305000}).ok());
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
    RevisionRequestSpec provOffline = prov;
    provOffline.providerProfile = "offline";
    CHECK(saveRevisionRequest(song, ids, provOffline, TaskActor::user(), ws::UtcTime{3}).error().code == "orch.revision.profile");
    RevisionRequestSpec provEdit = prov;
    provEdit.typedEdit = NativeCorrection{NativeCorrectionKind::Velocity, 5};
    CHECK(saveRevisionRequest(song, ids, provEdit, TaskActor::user(), ws::UtcTime{3}).error().code == "orch.revision.edit");

    // Minimized payload: private records only when included; only in-scope notes (bar 1) of the region.
    auto plain = previewRevisionPayload(song, prov).take();
    CHECK(plain.included.empty() && plain.bytes.find("PRIVATE") == std::string::npos && plain.hash.size() == 64 && plain.size == plain.bytes.size());
    CHECK(plain.bytes.find(prov.text) != std::string::npos);
    CHECK(plain.payload["region"]["context"]["notes"].size() <= 3 && plain.payload["region"]["context"]["notes"].size() >= 1);  // the bar-1 notes only, never the 20-bar line
    RevisionRequestSpec withNotes = prov;
    withNotes.includeAnnotation = true;
    withNotes.includePreferenceReasons = true;
    auto rich = previewRevisionPayload(song, withNotes).take();
    CHECK(rich.bytes.find("PRIVATE-NOTE") != std::string::npos && rich.bytes.find("PRIVATE-REASON") != std::string::npos);
    CHECK((rich.included == std::vector<std::string>{"annotation", "preference_reasons"}));

    auto ps = saveRevisionRequest(song, ids, withNotes, TaskActor::user(), ws::UtcTime{1700000306000}).take();
    CHECK(ps.route == RevisionRoute::Provider && ps.payloadHash == rich.hash && ps.state == RevisionState::Saved);
    CHECK(applyOfflineRevision(song, ids, ps.id, TaskActor::user(), ws::UtcTime{4}).error().code == "orch.revision.route");
    // No consent: nothing recorded.
    const std::size_t d0 = eventsOf(store, kRevisionDispatchEvent);
    CHECK(beginRevisionDispatch(song, ids, ps.id, false, false, TaskActor::user(), ws::UtcTime{5}).error().code == "orch.revision.consent");
    CHECK(beginRevisionDispatch(song, ids, ps.id, true, false, TaskActor::agent("bass_specialist"), ws::UtcTime{5}).error().code ==
          "orch.revision.not_permitted");
    // Paused session refuses.
    CHECK(sessions.pause(sid, TaskActor::user()).ok());
    CHECK(beginRevisionDispatch(song, ids, ps.id, true, false, TaskActor::user(), ws::UtcTime{5}).error().code == "orch.revision.session");
    CHECK(sessions.resume(sid, TaskActor::user()).ok());
    // The payload changed since saving (annotation edited): refused.
    CHECK(saveCandidateAnnotation(song, ids, parent.recordHash, {"PRIVATE-NOTE: changed", true, {}}, TaskActor::user(), ws::UtcTime{1700000307000}).ok());
    CHECK(beginRevisionDispatch(song, ids, ps.id, true, false, TaskActor::user(), ws::UtcTime{5}).error().code == "orch.revision.payload");
    CHECK(eventsOf(store, kRevisionDispatchEvent) == d0);
    auto ps2 = saveRevisionRequest(song, ids, withNotes, TaskActor::user(), ws::UtcTime{1700000308000}).take();

    // Dispatch: the record exists before the reply is handled.
    auto d = beginRevisionDispatch(song, ids, ps2.id, true, false, TaskActor::user(), ws::UtcTime{1700000309000});
    CHECK(d.ok() && !d.value().rerun && d.value().payload.hash == ps2.payloadHash && d.value().role == "bass_specialist");
    CHECK(eventsOf(store, kRevisionDispatchEvent) == d0 + 1);
    CHECK(loadRevisionRequest(song, ps2.id).take().state == RevisionState::Uncertain);
    // Simulated crash before the reply: reopen shows uncertain; no automatic resend; rerun needs acknowledgement.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto v = loadRevisionRequest(reopened, ps2.id).take();
        CHECK(v.state == RevisionState::Uncertain && v.dispatches == 1 && v.stateText().find("charged") != std::string::npos);
        CHECK(eventsOf(store, kRevisionDispatchEvent) == d0 + 1);
        CHECK(beginRevisionDispatch(reopened, ids, ps2.id, true, false, TaskActor::user(), ws::UtcTime{6}).error().code == "orch.revision.uncertain");
    }
    auto d2 = beginRevisionDispatch(song, ids, ps2.id, true, true, TaskActor::user(), ws::UtcTime{1700000310000}).take();
    CHECK(d2.rerun && eventsOf(store, kRevisionDispatchEvent) == d0 + 2);
    // The stale first dispatch cannot finish the request.
    CHECK(finishRevisionDispatch(song, ids, d.value(), Result<RevisionReply>(RevisionReply{}), ws::UtcTime{7}).error().code == "orch.revision.dispatch");
    // A reply outside the region (bar 3) is refused, nothing stored.
    NotePatch outside;
    outside.add = {NoteAdd{"Bass", 50, 2 * mgtest::kModeBar, 240, 90}};
    RevisionReply bad{roleResultDocument("moved", {}, outside), 1, std::nullopt};
    const std::size_t c0 = listCandidates(song, task).take().size();
    auto br = finishRevisionDispatch(song, ids, d2, Result<RevisionReply>(bad), ws::UtcTime{1700000311000});
    CHECK(br.ok() && br.value().state == RevisionState::Refused && listCandidates(song, task).take().size() == c0);
    CHECK(beginRevisionDispatch(song, ids, ps2.id, true, true, TaskActor::user(), ws::UtcTime{8}).error().code == "orch.revision.done");

    // A valid reply on a fresh request: child with the provider profile and model label (mock labelled).
    auto ps3 = saveRevisionRequest(song, ids, prov, TaskActor::user(), ws::UtcTime{1700000312000}).take();
    auto d3 = beginRevisionDispatch(song, ids, ps3.id, true, false, TaskActor::user(), ws::UtcTime{1700000313000}).take();
    CHECK(d3.payload.bytes.find("PRIVATE") == std::string::npos);
    NotePatch good;
    good.modify = {NoteModify{added, 44, std::nullopt, std::nullopt, std::nullopt}};
    auto gr = finishRevisionDispatch(song, ids, d3, Result<RevisionReply>(RevisionReply{roleResultDocument("smoother", {}, good), 1, 1200}),
                                     ws::UtcTime{1700000314000});
    CHECK(gr.ok() && gr.value().state == RevisionState::Stored);
    auto pchild = loadCandidate(song, gr.value().child).take();
    CHECK(pchild.record.provenance.providerProfile == "pp_00000000000000a1" && pchild.record.provenance.model == "scripted-mock" && pchild.record.provenance.mock);
    CHECK(pchild.record.baseRevision == parent.record.baseRevision);
    // A failed reply on another request: failed result, no child.
    auto ps4 = saveRevisionRequest(song, ids, prov, TaskActor::user(), ws::UtcTime{1700000315000}).take();
    auto d4 = beginRevisionDispatch(song, ids, ps4.id, true, false, TaskActor::user(), ws::UtcTime{1700000316000}).take();
    auto fr = finishRevisionDispatch(song, ids, d4, Result<RevisionReply>(Error{"ai.http.429", "rate limited"}), ws::UtcTime{1700000317000});
    CHECK(fr.ok() && fr.value().state == RevisionState::Failed && fr.value().code == "ai.http.429");

    // Parent still byte-identical; main untouched; no provider attempt rows were created by this feature.
    auto parentEnd = loadCandidate(song, parent.recordHash).take();
    CHECK(parentEnd.record == parentBefore.record && parentEnd.patch == parentBefore.patch);
    CHECK(song.snapshot("main").take().token.str() == mainBefore);
    CHECK(store.read().take()->attemptsForSession(sid).take().empty());

    // Reopen lists every request from records; read-only refuses changes.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        auto all = revisionRequests(reopened, task).take();
        CHECK(all.size() == 6);
        CHECK(all[0].state == RevisionState::Stored && all[1].state == RevisionState::Refused && all[2].state == RevisionState::Saved);
        CHECK(all[3].state == RevisionState::Refused && all[3].dispatches == 2 && all[4].state == RevisionState::Stored && all[5].state == RevisionState::Failed);
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        CHECK(revisionRequests(ro, task).take().size() == 6);
        CHECK(saveRevisionRequest(ro, ids, off, TaskActor::user(), ws::UtcTime{9}).error().code == "ws.service.read_only");
        CHECK(beginRevisionDispatch(ro, ids, ps.id, true, true, TaskActor::user(), ws::UtcTime{9}).error().code == "ws.service.read_only");
        store.setReadOnly(false);
    }
    std::printf("revision_request_check: OK\n");
    return 0;
}

MG_TEST_MAIN(revision_request_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "revision_request_check: unexpected exception: %s\n", e.what());
        return 1;
    }
}
