// MG-1624 backlog.cap_0225.ac06_rescue_warns_what_is_lost, Qt-free: the note of a one-version export counts what stays only
// in the workspace: other versions (each once), drafts or other branches, saved song texts that are in no version, pending
// proposals; it names the whole-song archive. The person may delete the folder after reading it: with nothing found it says
// what was looked for, and with a damaged draft it says that there may be more. The empty version every song starts with is
// no reason for a warning by itself. With a change that no version holds in the file, every stored version is another one.
// Read-only.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;

const char* kPlan = "MGL 1\nCOMPOSITION \"Idea\"\nKEY C_MAJOR\nTEMPO 120\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
                    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";
const std::string kOnly = "This file holds only this version's music. ";
const std::string kArchive = " only in the song workspace; export a whole-song archive (.mgarchive) to keep everything.";
const std::string kUnsure = " There may be more than was counted: keep the song workspace.";
const std::string kNothing = "This file holds this version's music. No other versions with music, saved song-text drafts or pending proposals were found in "
                             "the song workspace; anything else there (briefs, prompts, settings) is not in this file.";

Composition song(int pitch) {
    Composition c;
    c.title = "Rescue";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i, 90});
    c.tracks.push_back(t);
    return c;
}

Status pendingProposal(MemoryWorkspaceStore& store, const Snapshot& head) {
    IdGenerator& ids = processIdGenerator();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "arranger", "bars 1-4", head.revision.id, "[]", "[]", "native", 7, 1,
                    TaskStatus::WaitingReview, "", t, t};
    auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"candidate\":1}");
    if (!blob.ok()) return blob.error();
    CandidateRecord c{ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, head.revision.id, blob->ref.hash, std::nullopt,
                      CandidateValidation::Valid, "{}", "{\"provider\":\"native\"}", t};
    ProposalRecord p{ids.next<IdKind::Proposal>().value(), c.id, ProposalStatus::Pending, t, t};
    for (auto st : {w.insertSession(s), w.insertTask(task), w.insertCandidate(c), w.insertProposal(p)})
        if (!st.ok()) return st.error();
    return w.commit();
}

// One version: nothing found; then a saved song text; then the same draft damaged, also under a newer empty one (the studio
// writes one at each opening).
int onlyVersion() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Only").take();
    const auto head = svc.snapshot("main").take();
    auto n = rescueNote(svc, head.revision.id);
    CHECK(n.ok() && n->otherVersions == 0 && n->otherBranches == 0 && n->pendingProposals == 0 && n->savedDrafts == 0 && n->unreadableDrafts == 0);
    CHECK(n->complete && n->text == kNothing);
    CHECK(saveDraft(svc, "main", kSongTextDraftKey, "MGL 1\nCOMPOSITION \"Idea\"\nTEMPO fast\n").ok());
    auto d = rescueNote(svc, head.revision.id);
    CHECK(d.ok() && d->savedDrafts == 1 && d->otherVersions == 0 && d->complete);
    CHECK(d->text == kOnly + "1 saved song-text draft stays" + kArchive);
    const auto saved = svc.latestCheckpoint("main");
    CHECK(saved.ok() && saved.value() && saved.value()->record.draftHash);
    CHECK(store.corruptBlobForTest(*saved.value()->record.draftHash, "damaged"));
    for (const bool emptyOnTop : {false, true}) {
        if (emptyOnTop) CHECK(svc.checkpoint("main", CheckpointReason::Stage, DraftBundle().dump(), Actor::user()).ok());
        auto u = rescueNote(svc, head.revision.id);
        CHECK(u.ok() && u->unreadableDrafts == 1 && u->savedDrafts == 0 && !u->complete);
        CHECK(u->text == "This file holds only this version's music. 1 saved draft there could not be read." + kUnsure);
        const Json j = rescueNoteJson(u.value());
        CHECK(j["complete"].isBool() && !j["complete"].asBool() && j["unreadable_drafts"].asInt() == 1);
    }
    return 0;
}

// The song text of the plan the version was made from is in that version: no saved draft.
int appliedPlan() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Applied").take();
    auto bridge = DocumentBridge::attach(svc).take();
    CHECK(saveDraft(svc, "main", kSongTextDraftKey, kPlan).ok());
    CHECK(rescueNote(svc, bridge.head().revision.id)->savedDrafts == 1);
    CompileRequest request;
    request.source = kPlan;
    request.baseToken = bridge.token();
    CHECK(compilePlan(bridge, request).ok());
    auto n = rescueNote(svc, bridge.head().revision.id);
    CHECK(n.ok() && n->savedDrafts == 0 && n->otherVersions == 1);
    CHECK(n->text == kNothing);
    return 0;
}

// The empty version every song starts with holds nothing to lose: alone it is no warning, and beside something else that is
// counted it is not named. The number of stored versions stays what it is.
int emptyFirstVersion() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "First").take();
    CHECK(rescueNote(svc, std::nullopt)->text == kNothing);  // the first change is not stored: only the empty version is there
    auto bridge = DocumentBridge::attach(svc).take();
    CHECK(bridge.edit(song(60), "first").ok());
    const RevisionId first = bridge.head().revision.id;
    auto n = rescueNote(svc, first);
    CHECK(n.ok() && n->otherVersions == 1 && n->complete && n->text == kNothing);
    CHECK(saveDraft(svc, "main", kSongTextDraftKey, kPlan).ok());
    CHECK(rescueNote(svc, first)->text == kOnly + "1 saved song-text draft stays" + kArchive);
    CHECK(saveDraft(svc, "main", kSongTextDraftKey, "\n").ok());
    // The file holds a change that could not be stored: the last stored version stays only in the song.
    auto unsaved = rescueNote(svc, std::nullopt);
    CHECK(unsaved.ok() && unsaved->otherVersions == 2 && unsaved->text == kOnly + "2 other versions stay" + kArchive);
    // Emptied later: the version with music is another one now, and so is an empty version that is not the first.
    CHECK(bridge.edit(Composition{}, "emptied").ok());
    CHECK(rescueNote(svc, bridge.head().revision.id)->text == kOnly + "2 other versions stay" + kArchive);
    return 0;
}

// More versions than one page of history holds (1000).
int longSong() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Long").take();
    auto bridge = DocumentBridge::attach(svc).take();
    for (int i = 0; i < 1005; ++i) CHECK(bridge.edit(song(40 + i % 50), "take").ok());
    auto n = rescueNote(svc, bridge.head().revision.id);
    CHECK(n.ok() && n->otherVersions == 1005 && n->complete);
    return 0;
}

int plantedSong() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Rescue").take();  // version 1
    std::string second;
    {
        auto bridge = DocumentBridge::attach(svc).take();
        CHECK(bridge.edit(song(60), "v2").ok());
        second = svc.snapshot("main")->revision.id.str();
        CHECK(bridge.edit(song(62), "v3").ok());
        CHECK(bridge.edit(song(64), "v4").ok());
    }
    const auto head = svc.snapshot("main").take();
    CHECK(svc.createBranch("idea", BranchKind::Draft, second, Actor::user()).ok());  // shares versions 1 and 2
    CHECK(pendingProposal(store, head).ok());
    CHECK(svc.history("main", 1000)->size() == 4);
    auto n = rescueNote(svc, head.revision.id);
    CHECK(n.ok() && n->otherVersions == 3 && n->otherBranches == 1 && n->pendingProposals == 1 && n->complete);
    CHECK(n->text == kOnly + "3 other versions, 1 draft or other branch and 1 pending proposal stay" + kArchive);
    const Json j = rescueNoteJson(n.value());
    CHECK(j["other_versions"].asInt() == 3 && j["other_branches"].asInt() == 1 && j["pending_proposals"].asInt() == 1);
    CHECK(j["saved_drafts"].asInt() == 0 && j["unreadable_drafts"].asInt() == 0 && j["complete"].asBool() && j["text"].asString() == n->text);
    CHECK(rescueNote(svc, std::nullopt)->otherVersions == 4);  // a file with a change that no version holds
    // An earlier version exported: the later ones count too.
    CHECK(rescueNote(svc, RevisionId::parse(second).value())->otherVersions == 3);
    // An own version on the draft, and a saved song text there: both count, although the export is from main.
    {
        auto draft = DocumentBridge::attach(svc, "idea").take();
        CHECK(draft.edit(song(70), "draft take").ok());
    }
    CHECK(saveDraft(svc, "idea", kSongTextDraftKey, kPlan).ok());
    auto after = rescueNote(svc, head.revision.id);
    CHECK(after.ok() && after->otherVersions == 4 && after->otherBranches == 1 && after->savedDrafts == 1);
    CHECK(after->text == kOnly + "4 other versions, 1 draft or other branch, 1 saved song-text draft and 1 pending proposal stay" + kArchive);
    CHECK(svc.snapshot("main")->revision.id == head.revision.id);  // read-only
    // FR-003: a note that can't be made is said.
    const auto failed = Result<RescueNote>::fail("ws.store.read", "the store could not be read");
    CHECK(rescueNoteFailedText(failed.error()) == "could not be built: the store could not be read");
    const Json fj = rescueNoteResultJson(failed);
    CHECK(fj["error"].asString() == "ws.store.read" && fj["text"].asString() == "could not be built: the store could not be read");
    CHECK(rescueNoteResultJson(n).dump() == j.dump());
    return 0;
}
}  // namespace

MG_TEST_MAIN(rescue_note_check) {
    if (onlyVersion() || appliedPlan() || emptyFirstVersion() || longSong() || plantedSong()) return 1;
    std::printf("rescue_note_check: OK\n");
    return 0;
}
