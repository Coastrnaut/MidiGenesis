// MG-2474: undo after a restart. "Restart" destroys the service, the bridge and the autosave and reopens the same store.
//   ac01  the autosave stores 1, 3 or 10 finished gestures in one transaction, on this thread or in the background: after a
//         restart Undo goes back one gesture at a time and Redo comes forward the same way. A gesture that changes nothing
//         makes no version. A flush that is refused (another window was faster, or a gesture touches a note that was
//         locked before it in the same flush) or fails leaves no step. Planted: three gestures stored as one version.
//   ac02  the person, an assistant (draft, then approved) and a second window take turns: after a restart each undo gives the song
//         that is played and exported at the target version. Planted: the target's notes with the later tempo.
// The song after an undo is compared with the target version and with the copy that this test held before that version
// was stored. The comparison reads the exported MIDI file and the song's own fields, never a content id.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Undo\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

// The first thing in which two songs would play, export or be locked differently; empty when nothing does.
std::string difference(const Composition& a, const Composition& b) {
    const auto &ta = a.timeMap.tempos(), &tb = b.timeMap.tempos();
    if (ta.size() != tb.size()) return "tempo";
    for (std::size_t i = 0; i < ta.size(); ++i)
        if (ta[i].tick != tb[i].tick || ta[i].microsPerQuarter != tb[i].microsPerQuarter) return "tempo";
    const auto &ma = a.timeMap.meters(), &mb = b.timeMap.meters();
    if (a.timeMap.ppq() != b.timeMap.ppq() || ma.size() != mb.size()) return "metre";
    for (std::size_t i = 0; i < ma.size(); ++i)
        if (ma[i].bar != mb[i].bar || ma[i].numerator != mb[i].numerator || ma[i].denominator != mb[i].denominator) return "metre";
    if (!(a.key == b.key) || a.keyChanges != b.keyChanges) return "key";
    if (a.tracks.size() != b.tracks.size()) return "tracks";
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const mg::Track &x = a.tracks[i], &y = b.tracks[i];
        if (x.id != y.id) return "tracks";
        if (x.program != y.program) return "instrument";
        if (x.channel != y.channel) return "channel";
        if (x.muted != y.muted) return "mute";
        if (x.solo != y.solo) return "solo";
        if (x.controls != y.controls) return "controls";
        if (x.locked != y.locked) return "track lock";
        if (x.notes != y.notes) return "notes";  // every field, the lock mark too
    }
    if (mg::midi::writeSmf(mg::midi::compositionToSmf(a)) != mg::midi::writeSmf(mg::midi::compositionToSmf(b))) return "exported file";
    return {};
}

bool same(const Composition& a, const Composition& b, const char* what) {
    const std::string d = difference(a, b);
    if (!d.empty()) std::fprintf(stderr, "%s: the %s differs\n", what, d.c_str());
    return d.empty();
}

// Everything the studio holds in memory for one song. A new Window on the same store is a restart, or a second window.
struct Window {
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;

    bool open(WorkspaceStore& store) {
        auto s = WorkspaceService::open(store);
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker);
        if (!a.ok()) return false;
        autosave.emplace(std::move(a).take());
        return true;
    }
    std::size_t undoSteps() const { return bridge->undoState().undoDepth; }
    std::size_t redoSteps() const { return bridge->undoState().redoDepth; }
};

// Ten kinds of gesture. Number 1 locks the first note; no other one touches that note.
constexpr std::size_t kLockGesture = 1;
Composition gesture(std::size_t i, Composition c) {
    mg::Track& t = c.tracks.front();
    switch (i) {
        case 0: t.notes[1].pitch += 1; break;
        case kLockGesture: t.notes[0].locked = true; break;
        case 2: t.notes[1].velocity = t.notes[1].velocity == 71 ? 72 : 71; break;
        case 3: t.notes.pop_back(); break;
        case 4: c.timeMap.setTempo(c.timeMap.barToTick(2), 133.0); break;
        case 5: t.program = 81; t.channel = 5; break;
        case 6: t.controls.push_back({c.timeMap.barToTick(3), mg::ControlType::ControlChange, 11, 64}); break;
        case 7: c.keyChanges.push_back({2, {9, "minor"}}); break;
        case 8: t.muted = true; t.solo = true; break;
        default: c.timeMap.setMeter(4, 3, 4); break;
    }
    return c;
}

bool newSong(MemoryWorkspaceStore& store) {
    auto s = WorkspaceService::create(store, "Undo");
    if (!s.ok()) return false;
    auto b = DocumentBridge::attach(s.value());
    return b.ok() && compilePlan(b.value(), {kPlan, 7, b->token(), "compile"}).ok() && b->score().tracks.size() == 1 && b->score().tracks.front().notes.size() >= 4;
}

int oneStepPerGesture(std::size_t count, bool background) {
    MemoryWorkspaceStore store;
    CHECK(newSong(store));
    std::vector<Composition> songs;     // songs[i]: the song after i gestures, held here before it is stored
    std::vector<RevisionId> versions;   // versions[i]: the version that stored songs[i]
    std::size_t before = 0;
    {
        Window w;
        CHECK(w.open(store));
        before = w.undoSteps();
        songs.push_back(w.bridge->score());
        versions.push_back(w.bridge->head().revision.id);
        auto& a = *w.autosave;
        a.setAsyncStore(background);
        for (std::size_t i = 0; i < count; ++i) {
            songs.push_back(gesture(i, a.working()));
            CHECK(!difference(songs[i], songs[i + 1]).empty());
            CHECK(a.completed(songs.back(), "gesture " + std::to_string(i), 0).outcome == FlushOutcome::Nothing);
            // The same song again: a gesture that changes nothing.
            CHECK(a.completed(songs.back(), "nothing", 0).outcome == FlushOutcome::Nothing);
        }
        FlushResult r;
        if (background) {
            auto job = a.takeDue(0, true);
            CHECK(job.has_value());
            r = a.finishAsync(job->ticket, storeEdit(*w.svc, *job));
        } else {
            r = a.flush();
        }
        CHECK(r.outcome == FlushOutcome::Committed && r.commits.size() == count);
        for (const auto& c : r.commits) versions.push_back(c.revision);
    }
    Window w;
    CHECK(w.open(store));
    CHECK(w.undoSteps() == before + count && w.redoSteps() == 0);
    if (count > kLockGesture)
        CHECK(w.svc->revisionMetadata(versions[kLockGesture + 1].str())->operation == changeKindName(ChangeKind::LockChange));
    const auto at = [&](std::size_t i) {
        const auto& head = w.bridge->head().envelope;
        auto target = w.svc->snapshotAt(versions[i].str());
        return target.ok() && same(head.score, songs[i], "against the copy held in memory") &&
               same(head.score, target->envelope.score, "against the stored version") && head.planState == target->envelope.planState &&
               head.planState == (i == 0 ? PlanState::Attached : PlanState::Detached);
    };
    CHECK(at(count));
    for (std::size_t i = count; i-- > 0;) {
        CHECK(w.bridge->undo().ok());
        CHECK(at(i) && w.undoSteps() == before + i && w.redoSteps() == count - i);
    }
    for (std::size_t i = 1; i <= count; ++i) {
        CHECK(w.bridge->redo().ok());
        CHECK(at(i) && w.redoSteps() == count - i);
    }
    // A new gesture after an undo ends what could be redone.
    CHECK(w.bridge->undo().ok() && w.redoSteps() == 1);
    CHECK(w.bridge->edit(gesture(2, w.bridge->score()), "new idea").ok() && w.redoSteps() == 0);
    return 0;
}

enum class Stop { OtherWindow, LockedNote, StoreFails };

int noStepOfAFlushThatWasNotStored(Stop why) {
    MemoryWorkspaceStore store;
    CHECK(newSong(store));
    Composition expected;
    std::size_t steps = 0;
    {
        Window w;
        CHECK(w.open(store));
        auto& a = *w.autosave;
        expected = w.bridge->score();
        steps = w.undoSteps();
        a.completed(gesture(0, a.working()), "first", 0);
        a.completed(gesture(kLockGesture, a.working()), "lock", 0);
        if (why == Stop::LockedNote) {
            Composition touched = a.working();
            touched.tracks.front().notes[0].pitch += 1;
            a.completed(touched, "touches the locked note", 0);
        }
        if (why == Stop::OtherWindow) {
            Window other;
            CHECK(other.open(store));
            expected = gesture(4, other.bridge->score());
            CHECK(other.bridge->edit(expected, "other window").ok());
            ++steps;
        }
        if (why == Stop::StoreFails) store.failNextCommitForTest();
        const FlushResult r = a.flush();
        CHECK(r.outcome == (why == Stop::StoreFails ? FlushOutcome::Failed : FlushOutcome::Refused) && r.commits.empty() && r.error);
        if (why == Stop::OtherWindow) CHECK(r.error->code == "ws.service.stale");
        if (why == Stop::LockedNote) CHECK(r.error->code == "ws.service.locked");
    }
    Window w;
    CHECK(w.open(store));
    CHECK(w.undoSteps() == steps && w.redoSteps() == 0);
    CHECK(same(w.bridge->score(), expected, "after a flush that was not stored"));
    // Undo goes on from the stored history.
    const RevisionId target = *w.bridge->undoState().undoTarget;
    CHECK(w.bridge->undo().ok());
    CHECK(same(w.bridge->score(), w.svc->snapshotAt(target.str())->envelope.score, "undo after it"));
    return 0;
}

// Planted: the boundaries between three gestures are lost. The count that ac01 relies on must show it.
int mergedGesturesAreNoticed() {
    MemoryWorkspaceStore store;
    CHECK(newSong(store));
    std::size_t before = 0;
    {
        Window w;
        CHECK(w.open(store));
        before = w.undoSteps();
        CHECK(w.bridge->edit(gesture(3, gesture(2, gesture(0, w.bridge->score()))), "three in one").ok());
    }
    Window w;
    CHECK(w.open(store));
    CHECK(w.undoSteps() != before + 3 && w.undoSteps() == before + 1);
    return 0;
}

Composition seed() {
    Composition c;
    c.title = "Turns";
    c.timeMap.setTempo(0, 100.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 16; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i % 5;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

int whatIsHeardAcrossTurns() {
    MemoryWorkspaceStore store;
    std::vector<Composition> songs;
    std::vector<RevisionId> versions;
    std::string draftHead;
    {
        auto created = WorkspaceService::create(store, "Turns");
        CHECK(created.ok());
        Window person;
        CHECK(person.open(store));
        auto& b = *person.bridge;
        const auto stored = [&](const Composition& song) {
            songs.push_back(song);
            versions.push_back(person.svc->snapshot("main")->revision.id);
        };
        // The person.
        const Composition first = seed();
        CHECK(b.edit(first, "first idea").ok());
        stored(first);
        // The assistant, on a draft; the person approves it.
        CHECK(person.svc->createBranch("assistant", BranchKind::Draft, "main", Actor::user()).ok());
        Composition second = b.score();
        second.tracks.front().notes[4].pitch = 72;
        second.tracks.front().controls.push_back({960, mg::ControlType::ControlChange, 1, 40});
        const auto draft = person.svc->snapshot("assistant");
        CHECK(draft.ok());
        auto proposed = envelopeWithScore(draft->envelope, second, "assistant");
        CHECK(proposed.ok());
        ChangeRequest patch;
        patch.branch = "assistant";
        patch.baseToken = draft->token.str();
        patch.proposed = proposed.value();
        patch.kind = ChangeKind::AgentPatch;
        patch.reason = "proposal";
        CHECK(person.svc->commit(patch, Actor::agent("arranger")).ok());
        draftHead = person.svc->snapshot("assistant")->revision.id.str();
        CHECK(b.approve(second, b.token(), "approve the proposal").ok());
        stored(second);
        // Another window: tempo, instrument, key.
        Window other;
        CHECK(other.open(store));
        Composition third = other.bridge->score();
        third.timeMap.setTempo(0, 120.0);
        third.tracks.front().program = 40;
        third.keyChanges.push_back({1, {7, "major"}});
        CHECK(other.bridge->edit(third, "other window").ok());
        stored(third);
        // The person again: channel, mute, solo, metre, a note.
        CHECK(b.refresh().ok());
        Composition fourth = b.score();
        fourth.tracks.front().channel = 3;
        fourth.tracks.front().muted = true;
        fourth.tracks.front().solo = true;
        fourth.tracks.front().notes[8].duration = 240;
        fourth.timeMap.setMeter(4, 3, 4);
        CHECK(b.edit(fourth, "last idea").ok());
        stored(fourth);
    }
    for (std::size_t i = 0; i + 1 < songs.size(); ++i) CHECK(!difference(songs[i], songs[i + 1]).empty());
    for (std::size_t i = songs.size() - 1; i-- > 0;) {
        Window w;  // a restart before every undo
        CHECK(w.open(store));
        CHECK(w.bridge->undo().ok());
        CHECK(same(w.bridge->score(), songs[i], "against the copy held in memory"));
        CHECK(same(w.bridge->score(), w.svc->snapshotAt(versions[i].str())->envelope.score, "against the stored version"));
        CHECK(w.svc->snapshot("assistant")->revision.id.str() == draftHead);
    }
    // Planted: the first version's notes come back, but the later tempo stays.
    Window w;
    CHECK(w.open(store));
    Composition kept = songs.front();
    kept.timeMap.setTempo(0, 120.0);
    CHECK(w.bridge->edit(kept, "tempo kept").ok());
    const Composition& head = w.bridge->score();
    CHECK(head.tracks.front().notes == songs.front().tracks.front().notes);
    CHECK(difference(head, songs.front()) == "tempo");
    CHECK(mg::midi::writeSmf(mg::midi::compositionToSmf(head)) != mg::midi::writeSmf(mg::midi::compositionToSmf(songs.front())));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(undo_boundaries_check, int argc, char** argv) {
    const std::string mode = argc == 2 ? argv[1] : "";
    if (mode == "ac01") {
        for (const bool background : {false, true})
            for (const std::size_t count : {std::size_t{1}, std::size_t{3}, std::size_t{10}})
                if (oneStepPerGesture(count, background)) {
                    std::fprintf(stderr, "with %zu gestures, %s\n", count, background ? "stored in the background" : "stored at once");
                    return 1;
                }
        for (const Stop why : {Stop::OtherWindow, Stop::LockedNote, Stop::StoreFails})
            if (noStepOfAFlushThatWasNotStored(why)) return 1;
        if (mergedGesturesAreNoticed()) return 1;
    } else if (mode == "ac02") {
        if (whatIsHeardAcrossTurns()) return 1;
    } else {
        std::fprintf(stderr, "usage: undo_boundaries_check ac01|ac02\n");
        return 2;
    }
    std::printf("undo_boundaries_check: OK (%s)\n", mode.c_str());
    return 0;
}
