// MG-1638 (CAP-0229 AC-3), Qt-free: a reopened song-text draft is labelled (none, compiles, broken with its first error,
// unreadable) and the song that opens is the accepted head, byte for byte; the check adds no version and no checkpoint,
// also on a read-only store. A blank draft and the text of the plan the version holds are no unsaved draft.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

const char* kGood = "MGL 1\nCOMPOSITION \"Draft\"\nKEY C_MAJOR\nTEMPO 120\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
                    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";
// One error on line 4 and a later one on line 9.
const char* kBroken = "MGL 1\nCOMPOSITION \"Draft\"\nKEY C_MAJOR\nTEMPO fast\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
                      "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n\nTEMPO slow\n";

Composition song(int pitch) {
    Composition c;
    c.title = "Reopen";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i, 90});
    c.tracks.push_back(t);
    return c;
}

std::string bundleWith(const char* text) {
    ws::DraftBundle b;
    (void)b.set(ws::kSongTextDraftKey, text);
    return b.dump();
}

struct Counts {
    std::size_t versions = 0;
    std::string checkpoint;
};

Counts counts(ws::WorkspaceService& svc) {
    Counts c;
    auto h = svc.history("main", 1000);
    if (h.ok()) c.versions = h->size();
    auto cp = svc.latestCheckpoint("main");
    if (cp.ok() && cp->has_value()) c.checkpoint = cp.value()->record.id.str();
    return c;
}

// US2: the song that opens is the accepted head; nothing is added. `before` is taken before the report ran, so a report
// that stores a version or a checkpoint fails here.
int heardIsHead(ws::WorkspaceService& svc, const ws::DraftReopenReport& r, const Counts& before) {
    auto head = svc.snapshot("main");
    CHECK(head.ok());
    auto bridge = ws::DocumentBridge::attach(svc, "main");
    CHECK(bridge.ok());
    CHECK(bridge->head().revision.id == head->revision.id);
    CHECK(bridge->head().revision.scoreHash == head->revision.scoreHash);
    CHECK(r.acceptedRevision == head->revision.id && r.acceptedSequence == head->revision.sequence);
    const Counts after = counts(svc);
    CHECK(after.versions == before.versions && after.checkpoint == before.checkpoint);
    return 0;
}

int checkpointDraft(ws::WorkspaceService& svc, std::string blob) {
    CHECK(svc.checkpoint("main", ws::CheckpointReason::Timer, std::move(blob), ws::Actor::user()).ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN(broken_draft_reopen_check) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Reopen").take();
    {
        auto bridge = ws::DocumentBridge::attach(svc).take();
        CHECK(bridge.edit(song(60), "first").ok());
        CHECK(bridge.edit(song(62), "accepted").ok());
    }
    const std::uint64_t accepted = svc.snapshot("main")->revision.sequence;

    // None: no checkpoint yet (FR-007).
    const Counts noneBefore = counts(svc);
    auto none = ws::draftReopenReport(svc);
    CHECK(none.ok() && none->state == ws::DraftReopenState::None && none->sentence.empty());
    CHECK(none->acceptedSequence == accepted);
    if (heardIsHead(svc, none.value(), noneBefore)) return 1;

    // Broken: the first error is the one on line 4 (FR-002), the sentence names the heard version (FR-003), no paths (FR-006).
    if (checkpointDraft(svc, bundleWith(kBroken))) return 1;
    const Counts brokenBefore = counts(svc);
    const std::size_t versionsBefore = brokenBefore.versions;
    auto broken = ws::draftReopenReport(svc);
    CHECK(broken.ok());
    std::printf("broken: %s\n", broken->sentence.c_str());
    CHECK(broken->state == ws::DraftReopenState::Broken);
    CHECK(broken->line && *broken->line == 4);
    CHECK(!broken->firstError.empty());
    CHECK(broken->sentence.find("has an error (line 4: ") != std::string::npos);
    CHECK(broken->sentence.find("The song you hear is version #" + std::to_string(accepted) + ".") != std::string::npos);
    CHECK(broken->sentence.find('/') == std::string::npos && broken->sentence.find('\\') == std::string::npos);
    CHECK(ws::draftReopenStateName(broken->state) == "broken");
    if (heardIsHead(svc, broken.value(), brokenBefore)) return 1;
    CHECK(counts(svc).versions == versionsBefore);  // FR-005: checking the draft adds no version

    // Compiles.
    if (checkpointDraft(svc, bundleWith(kGood))) return 1;
    const Counts goodBefore = counts(svc);
    auto good = ws::draftReopenReport(svc);
    CHECK(good.ok() && good->state == ws::DraftReopenState::Compiles && !good->line);
    CHECK(good->sentence.find("it has no error, but it isn't in the song yet") != std::string::npos);
    if (heardIsHead(svc, good.value(), goodBefore)) return 1;

    // Unreadable: the stored draft is not a draft bundle.
    if (checkpointDraft(svc, "{not json")) return 1;
    const Counts badBefore = counts(svc);
    auto bad = ws::draftReopenReport(svc);
    CHECK(bad.ok() && bad->state == ws::DraftReopenState::Unreadable);
    CHECK(bad->sentence.find("could not be read and was not restored") != std::string::npos);
    CHECK(bad->sentence.find("(" + badBefore.checkpoint + ")") != std::string::npos);  // it names the record that keeps the bytes
    if (heardIsHead(svc, bad.value(), badBefore)) return 1;
    // The window shows the older text that can be read (MG-4743), so its report is about that one.
    const auto offered = ws::restoredDraftReport(svc, "main");
    CHECK(offered.ok() && offered->state == ws::DraftReopenState::Compiles);
    CHECK(offered->sentence.find("it has no error, but it isn't in the song yet") != std::string::npos);

    // Unreadable too: the stored bytes are damaged. The report names the record; it is no error that a caller could drop.
    {
        ws::MemoryWorkspaceStore damaged;
        auto song3 = ws::WorkspaceService::create(damaged, "Damaged").take();
        if (checkpointDraft(song3, bundleWith(kBroken))) return 1;
        const auto record = song3.latestCheckpoint("main").value()->record;
        CHECK(damaged.corruptBlobForTest(*record.draftHash, "damaged"));
        const auto r = ws::draftReopenReport(song3);
        CHECK(r.ok() && r->state == ws::DraftReopenState::Unreadable);
        CHECK(r->sentence.find("(" + record.id.str() + ")") != std::string::npos);
        const auto alone = ws::restoredDraftReport(song3, "main");  // no older text stands in for it
        CHECK(alone.ok() && alone->state == ws::DraftReopenState::Unreadable && !alone->unchecked);
    }

    // A start mark of a window that found no text hides the typed text under it neither here nor in the editor (MG-5220).
    {
        ws::MemoryWorkspaceStore marked;
        auto song4 = ws::WorkspaceService::create(marked, "Marked").take();
        if (checkpointDraft(song4, bundleWith(kGood)) || checkpointDraft(song4, ws::DraftBundle{}.dump())) return 1;
        CHECK(ws::draftReopenReport(song4)->state == ws::DraftReopenState::Compiles);
        CHECK(ws::restoredDraftReport(song4, "main")->state == ws::DraftReopenState::Compiles);
    }

    // Any other failure is said as well: the report of a check that could not be made. It keeps the version that is heard.
    {
        const auto head = svc.snapshot("main").take();
        const auto r = ws::draftReopenFailure(head, Error{"ws.store.busy", "this store already has an open transaction"});
        CHECK(r.state == ws::DraftReopenState::Unreadable && r.unchecked && r.acceptedRevision == head.revision.id);
        CHECK(r.sentence == "The saved drafts of this branch could not be checked (this store already has an open transaction). What is stored of "
                            "them is kept in the song folder. The song you hear is version #" + std::to_string(accepted) + ".");
        CHECK(r.sentence.size() > r.songHeard.size() && r.sentence.compare(r.sentence.size() - r.songHeard.size(), std::string::npos, r.songHeard) == 0);
    }

    // None: a blank draft.
    if (checkpointDraft(svc, bundleWith(" \n\t"))) return 1;
    CHECK(ws::draftReopenReport(svc)->state == ws::DraftReopenState::None);

    // None: the draft is the plan this version was compiled from (applied, also after a later edit by hand).
    {
        ws::MemoryWorkspaceStore other;
        auto song2 = ws::WorkspaceService::create(other, "Applied").take();
        auto bridge = ws::DocumentBridge::attach(song2).take();
        ws::CompileRequest request;
        request.source = kGood;
        request.baseToken = bridge.token();
        if (checkpointDraft(song2, bundleWith(kGood))) return 1;
        CHECK(ws::draftReopenReport(song2)->state == ws::DraftReopenState::Compiles);
        auto applied = ws::compilePlan(bridge, request);
        if (!applied.ok()) std::fprintf(stderr, "compile: %s\n", applied.error().message.c_str());
        CHECK(applied.ok());
        CHECK(ws::draftReopenReport(song2)->state == ws::DraftReopenState::None);
        Composition byHand = bridge.head().envelope.score;
        CHECK(!byHand.tracks.empty() && !byHand.tracks[0].notes.empty());
        byHand.tracks[0].notes[0].velocity = 71;
        CHECK(bridge.edit(byHand, "by hand").ok());
        CHECK(ws::draftReopenReport(song2)->state == ws::DraftReopenState::None);
        std::string changed = kGood;
        changed.replace(changed.find("120"), 3, "121");
        if (checkpointDraft(song2, bundleWith(changed.c_str()))) return 1;
        CHECK(ws::draftReopenReport(song2)->state == ws::DraftReopenState::Compiles);
    }

    // A version that is not the newest one is named when it is the one that is shown.
    {
        const auto first = svc.history("main", 1000).take().back();
        ws::Snapshot older = svc.snapshot("main").take();
        older.revision.id = first.record.id;
        older.revision.sequence = first.record.sequence;
        if (checkpointDraft(svc, bundleWith(kGood))) return 1;
        const auto r = ws::draftReopenReport(svc, "main", &older);
        CHECK(r.ok() && r->acceptedSequence == first.record.sequence && r->acceptedSequence != accepted);
    }

    // Read-only store: the same report, nothing written.
    if (checkpointDraft(svc, bundleWith(kBroken))) return 1;
    const Counts roBefore = counts(svc);
    store.setReadOnly(true);
    auto roSvc = ws::WorkspaceService::open(store);
    CHECK(roSvc.ok());
    auto ro = ws::draftReopenReport(roSvc.value());
    CHECK(ro.ok() && ro->state == ws::DraftReopenState::Broken && ro->line && *ro->line == 4);
    const Counts roAfter = counts(roSvc.value());
    CHECK(roAfter.versions == roBefore.versions && roAfter.checkpoint == roBefore.checkpoint);
    std::printf("broken_draft_reopen_check: OK\n");
    return 0;
}
