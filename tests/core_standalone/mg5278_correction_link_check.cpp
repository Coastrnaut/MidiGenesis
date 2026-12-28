// MG-5278 (specs/5278-mg-5278-correction-and-link-together): a corrected candidate (child) and its link to the original are
// stored in one commit, a repeat after a stop finishes the same correction, and a child that lies in a song without its link
// gets it on a repeat. Each commit fails once in turn, with the memory store's own hooks. No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/orchestration/inline_correction.h"
#include "midigenesis/orchestration/revision_request.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return false; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

// A song with one candidate of the bass; the wish is to raise its added note by `amount`, as the correction panel does it.
struct World {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::WorkspaceService song = ws::WorkspaceService::create(store, "correct", ids).take();
    SessionService sessions{store, ids, mgtest::StepClock{}};
    ws::SessionId sid;
    StoredCandidate parent;
    LoadedCandidate original;
    RegionInstruction wish;
    std::int64_t now = 1700000100000;

    World() {
        auto person = ws::DocumentBridge::attach(song).take();
        (void)person.edit(mgtest::modeSong(), "seed").take();
        sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
        original = loadCandidate(song, parent.recordHash).take();
        wish.text = "Raise the passing tone.";
        wish.fromBar = wish.toBar = 1;
        wish.tracks = {"Bass"};
        wish.role = "bass_specialist";
        for (const auto& n : original.envelope.score.tracks[0].notes)
            if (n.start == 960) wish.notes = {n.id};
    }
    const ws::TaskId& task() const { return parent.record.task; }
    static CandidateProvenance maker() { return {"bass_specialist", "offline", "native-correction:transpose", false}; }
    NotePatch raised(int amount) const {
        return nativeCorrectionPatch(original.envelope.score, wish, {NativeCorrectionKind::Transpose, amount}).take().patch;
    }
    Result<CorrectionRequest> request() { return requestCorrection(song, ids, parent.recordHash, wish, TaskActor::user(), ws::UtcTime{now += 1000}); }
    // The button: a request, then the correction, both with the same time.
    Result<ChildCandidate> correct(int amount = 2) {
        auto r = request();
        if (!r.ok()) return r.error();
        return storeCorrectionCandidate(song, ids, r.value().id, raised(amount), maker(), ws::UtcTime{now});
    }
    // The raised notes as a candidate of the task without a link: what a stop left behind before MG-5278, or another role result.
    Result<StoredCandidate> storeUnlinked(int amount, const CandidateProvenance& from) {
        const Composition child = *checkInstructionPatch(original.envelope.score, wish, raised(amount)).candidate;
        const auto base = song.snapshotAt(parent.record.baseRevision.str()).take();
        const auto whole = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), patchBetween(base.envelope.score, child));
        return storeIngestedCandidate(song, ids, task(), from, base, whole, ws::UtcTime{now});
    }
    std::size_t candidates() { return listCandidates(song, task()).take().size(); }
    std::vector<LineageLink> links() { return candidateLineage(song, task()).take(); }
    std::size_t requests() { return correctionRequests(song, task()).take().size(); }
    bool everyChildLinked() { return candidates() == 1 + links().size(); }
};

// The same song in a second window: forwards everything to the given store and counts its writes. Just before the write with the
// number `before` it runs `meanwhile`, once: what the other window does in that moment.
class SecondWindowStore final : public ws::WorkspaceStore {
public:
    explicit SecondWindowStore(ws::WorkspaceStore& song) : song_(song) {}
    Result<std::unique_ptr<ws::StoreReader>> read() override { return song_.read(); }
    Result<std::unique_ptr<ws::StoreTransaction>> write() override {
        if (++writes == before) meanwhile();
        return song_.write();
    }
    bool readOnly() const override { return song_.readOnly(); }

    int writes = 0;
    int before = 0;  // 0: never
    std::function<void()> meanwhile;

private:
    ws::WorkspaceStore& song_;
};

// Two windows store the same correction. B does it as a whole just before A's last write: that of the new child with its link, or,
// where an unlinked child lies in the song, that of its link. `before` 0: A alone, to count its writes.
bool twoWindows(bool olderChild, int before, int& writes) {
    World w;
    const auto request = w.request().take();
    std::string older;
    if (olderChild) older = w.storeUnlinked(2, World::maker()).take().recordHash;
    SecondWindowStore storeA(w.store);
    auto windowA = ws::WorkspaceService::open(storeA).take();
    const auto store = [&](ws::WorkspaceService& window) {
        return storeCorrectionCandidate(window, w.ids, request.id, w.raised(2), World::maker(), ws::UtcTime{w.now});
    };
    std::string byB;
    storeA.writes = 0;
    storeA.before = before;
    storeA.meanwhile = [&] {
        if (const auto b = store(w.song); b.ok()) byB = b.value().stored.recordHash;
    };
    const auto a = store(windowA);
    writes = storeA.writes;
    CHECK(a.ok() && a.value().request == request.id && a.value().parent == w.parent.recordHash);
    CHECK(before == 0 || byB == a.value().stored.recordHash);
    CHECK(!olderChild || older == a.value().stored.recordHash);
    const auto links = w.links();
    CHECK(links.size() == 1 && links[0].child == a.value().stored.recordHash && links[0].request == request.id);
    CHECK(w.candidates() == 2 && w.requests() == 1);
    return true;
}

bool twoWindowsStoreTheSameChild() {
    int alone = 0, both = 0;
    CHECK(twoWindows(false, 0, alone) && alone == 2);  // the version, then the child with its link
    CHECK(twoWindows(false, alone, both) && both == alone + 1);  // A looks again
    return true;
}

bool twoWindowsLinkTheSameOlderChild() {
    int alone = 0, both = 0;
    CHECK(twoWindows(true, 0, alone) && alone == 1);  // the link
    CHECK(twoWindows(true, alone, both) && both == alone);
    return true;
}

// The commit after `through` good ones fails; the button is pressed again. `done`: there was no such commit any more.
bool writeFails(int through, bool& done) {
    World w;
    w.store.failCommitAfterForTest(through);
    done = w.correct().ok();
    w.store.failCommitAfterForTest(-1);
    CHECK(w.everyChildLinked());
    const auto again = w.correct();
    CHECK(again.ok());
    const auto links = w.links();
    CHECK(w.candidates() == 2 && links.size() == 1);
    CHECK(links[0].parent == w.parent.recordHash && links[0].child == again.value().stored.recordHash && links[0].request == again.value().request);
    CHECK(done || w.requests() == 1);
    return true;
}

bool eachWriteFailsOnce() {
    bool ok = true, done = false;
    int commits = 0;
    for (; !done && commits < 10; ++commits)
        if (!writeFails(commits, done)) {
            std::fprintf(stderr, "  with commit %d failing\n", commits + 1);
            ok = false;
        }
    CHECK(done && commits == 4);  // three commits: the request, the version, the child with its link
    return ok;
}

bool storedAlthoughAFailureWasReported() {
    World w;
    const auto r = w.request().take();
    CHECK(w.storeUnlinked(2, World::maker()).ok());  // the version is there; what is left is one write
    w.store.reportNextCommitFailedForTest();
    CHECK(!storeCorrectionCandidate(w.song, w.ids, r.id, w.raised(2), World::maker(), ws::UtcTime{w.now}).ok());
    const auto again = storeCorrectionCandidate(w.song, w.ids, r.id, w.raised(2), World::maker(), ws::UtcTime{w.now});
    CHECK(again.ok() && w.candidates() == 2 && w.links().size() == 1);
    return true;
}

bool olderUnlinkedChildGetsItsLink() {
    for (const bool otherWords : {false, true}) {
        World w;
        const auto first = w.request().take();
        const auto child = w.storeUnlinked(2, World::maker()).take();
        CHECK(w.links().empty());
        if (otherWords) w.wish.text = "Up a whole step, please.";
        const auto again = w.correct();
        CHECK(again.ok() && !again.value().stored.created && again.value().stored.recordHash == child.recordHash);
        CHECK(again.value().parent == w.parent.recordHash && again.value().request == first.id);
        const auto links = w.links();
        CHECK(links.size() == 1 && links[0].child == child.recordHash && links[0].request == first.id);
        CHECK(w.candidates() == 2 && w.requests() == (otherWords ? 2u : 1u));
        CHECK(lineageChain(w.song, w.task(), child.recordHash).take().size() == 2);
    }
    return true;
}

bool otherCandidatesAreNoCorrection() {
    {
        World w;  // the same notes by another maker, after the request
        (void)w.request().take();
        CHECK(w.storeUnlinked(2, {"bass_specialist", "offline", "scripted-fixture", true}).ok());
        const auto r = w.correct();
        CHECK(!r.ok() && r.error().code == "orch.correction.noop" && w.links().empty() && w.candidates() == 2);
    }
    {
        World w;  // stored before anybody asked for a correction
        CHECK(w.storeUnlinked(2, World::maker()).ok());
        const auto r = w.correct();
        CHECK(!r.ok() && r.error().code == "orch.correction.noop" && w.links().empty() && w.candidates() == 2);
    }
    return true;
}

bool openRequestIsReused() {
    World w;
    const auto first = w.request().take();
    const auto second = w.request().take();
    CHECK(second.id == first.id && second.at == first.at && w.requests() == 1);
    CHECK(second.parent == w.parent.recordHash && second.instructionHash == first.instructionHash && second.task == w.task());
    const auto child = w.correct().take();
    CHECK(child.request == first.id && w.requests() == 1);
    CHECK(w.request().take().id != first.id && w.requests() == 2);  // the first one is finished
    w.wish.text = "Raise it more.";
    CHECK(w.request().ok() && w.requests() == 3);
    w.wish.notes.clear();
    CHECK(requestCorrection(w.song, w.ids, child.stored.recordHash, w.wish, TaskActor::user(), ws::UtcTime{w.now += 1000}).ok());
    CHECK(w.requests() == 4);
    return true;
}

bool revisionsKeepTheirOwnRequest() {
    World w;
    RevisionRequestSpec s;
    s.parent = w.parent.recordHash;
    s.text = "Raise the passing tone.";
    s.tracks = {"Bass"};
    s.notes = w.wish.notes;
    s.typedEdit = NativeCorrection{NativeCorrectionKind::Transpose, 2};
    const auto save = [&] { return saveRevisionRequest(w.song, w.ids, s, TaskActor::user(), ws::UtcTime{w.now += 1000}); };
    w.store.failCommitAfterForTest(1);  // the request is stored, the revision isn't
    CHECK(!save().ok());
    w.store.failCommitAfterForTest(-1);
    CHECK(w.requests() == 1);
    const auto a = save().take();
    CHECK(w.requests() == 1);
    const auto b = save().take();
    CHECK(w.requests() == 2 && a.correction != b.correction);
    CHECK(w.correct().ok() && w.requests() == 3);  // the button doesn't take a revision's request
    return true;
}

}  // namespace

MG_TEST_MAIN(mg5278_correction_link_check) {
    struct Case {
        const char* name;
        bool (*run)();
    };
    int failed = 0;
    for (const Case& c : {Case{"eachWriteFailsOnce", eachWriteFailsOnce}, Case{"storedAlthoughAFailureWasReported", storedAlthoughAFailureWasReported},
                          Case{"olderUnlinkedChildGetsItsLink", olderUnlinkedChildGetsItsLink}, Case{"otherCandidatesAreNoCorrection", otherCandidatesAreNoCorrection},
                          Case{"openRequestIsReused", openRequestIsReused}, Case{"revisionsKeepTheirOwnRequest", revisionsKeepTheirOwnRequest},
                          Case{"twoWindowsStoreTheSameChild", twoWindowsStoreTheSameChild},
                          Case{"twoWindowsLinkTheSameOlderChild", twoWindowsLinkTheSameOlderChild}}) {
        const bool ok = c.run();
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", c.name);
        failed += ok ? 0 : 1;
    }
    if (failed) return 1;
    std::printf("mg5278_correction_link_check: OK\n");
    return 0;
}
