// MG-3473: locked notes stay unchanged when a song is edited across a 4/4 to 7/8 change with notes held over it.
// Every edit is committed through the workspace, where all lock kinds are checked. The notes protected by the four lock
// kinds are listed by hand in lock_metre/protected.txt.
// With "--write DIR" the program writes base.mid, regenerated.mid, moved.mid and planted.mid for LockMetreOracle.cmake.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/scoped_accept.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::midi;

constexpr Tick kChange = 7680;  // start of bar 5, the first 7/8 bar
constexpr int kLead = 0, kPad = 1, kKeys = 2, kBass = 3;

StableId add(Composition& c, int track, Tick start, Tick length, int pitch, int velocity, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    n.velocity = velocity;
    n.locked = locked;
    c.tracks[static_cast<std::size_t>(track)].notes.push_back(n);
    return n.id;
}

struct Held {
    int track;
    StableId note;
};

// The song of data-model.md. `held` gets one protected note held over the change for each lock kind.
Composition fixture(std::vector<Held>& held) {
    Composition c;
    c.title = "lock metre";
    c.timeMap.setMeter(4, 7, 8);
    c.sections = {{"verse", "verse", 0, 5, 0.5, 0.5, false}, {"turn", "bridge", 5, 1, 0.5, 0.5, true}, {"chorus", "chorus", 6, 3, 0.5, 0.5, false}};
    for (int bar = 0; bar < 9; ++bar) {
        ChordEvent ch;
        ch.start = c.timeMap.barToTick(bar);
        ch.duration = c.timeMap.ticksPerBar(bar);
        ch.symbol = "C";
        ch.roman = "I";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    const std::vector<std::pair<const char*, TrackRole>> parts = {{"Lead", TrackRole::Lead}, {"Pad", TrackRole::Pad}, {"Keys", TrackRole::Chords}, {"Bass", TrackRole::Bass}};
    for (std::size_t i = 0; i < parts.size(); ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = parts[i].first;
        t.role = parts[i].second;
        t.channel = static_cast<int>(i);
        c.tracks.push_back(t);
    }
    // Unlocked notes in every bar outside the locked section.
    for (int bar = 0; bar < 9; ++bar) {
        if (bar == 5) continue;
        const Tick start = c.timeMap.barToTick(bar);
        add(c, kLead, start, 240, 76, 85);
        add(c, kKeys, start, 480, 52, 75);
    }
    // The protected notes of protected.txt.
    add(c, kLead, 3360, 960, 64, 90, true);
    held.push_back({kLead, add(c, kLead, 7200, 960, 67, 90, true)});
    held.push_back({kPad, add(c, kPad, 6720, 1920, 60, 70)});
    add(c, kPad, 7680, 1680, 64, 71);
    add(c, kPad, 9120, 2640, 55, 72);
    held.push_back({kKeys, add(c, kKeys, 7440, 2160, 72, 80)});
    add(c, kKeys, 7440, 2160, 79, 80);
    held.push_back({kBass, add(c, kBass, 6000, 5280, 36, 100)});
    for (auto& t : c.tracks) t.sortEvents();
    c.tracks[kBass].locked = true;
    RegionLock lock;  // bars 5 and 6 of the Pad
    lock.id = "rl1";
    lock.start = c.timeMap.barToTick(4);
    lock.end = c.timeMap.barToTick(6);
    lock.tracks = {c.tracks[kPad].id};
    lock.kinds = kRegionNotes;
    lock.reason = "approved pad";
    if (!setRegionLocks(c, {lock})) std::fprintf(stderr, "range lock not set\n");
    return c;
}

Note* findNote(Composition& c, const Held& h) {
    for (auto& n : c.tracks[static_cast<std::size_t>(h.track)].notes)
        if (n.id == h.note) return &n;
    return nullptr;
}

// Shortening, moving or deleting a held note is refused and nothing is stored.
int refused(ws::WorkspaceService& s, ws::DocumentBridge& person, const std::vector<Held>& held) {
    const std::string head = s.snapshot("main").value().token.str();
    const std::string before = projectText(person.score());
    for (const Held& h : held) {
        for (int edit = 0; edit < 3; ++edit) {
            Composition c = person.score();
            Note* n = findNote(c, h);
            CHECK(n != nullptr);
            CHECK(n->start < kChange && n->start + n->duration > kChange);
            // Deleting a note also removes its own lock, which the service refuses as a lock change with other content.
            const char* code = edit == 2 && n->locked ? "ws.service.lock_change_content" : "ws.service.locked";
            if (edit == 0) n->duration = kChange - n->start;
            if (edit == 1) n->start += 60;
            if (edit == 2) {
                auto& notes = c.tracks[static_cast<std::size_t>(h.track)].notes;
                notes.erase(notes.begin() + (n - notes.data()));
            }
            auto r = person.edit(c, "change a held note");
            if (r.ok() || r.error().code != code) {
                std::fprintf(stderr, "track %d, edit %d: %s\n", h.track, edit, r.ok() ? "accepted" : r.error().code.c_str());
                return 1;
            }
            CHECK(s.snapshot("main").value().token.str() == head);
        }
    }
    CHECK(projectText(person.score()) == before);
    return 0;
}

int write(const std::string& dir, const char* name, const Composition& c) {
    auto st = writeFileAtomic(dir + "/" + name, writeSmf(compositionToSmf(c)));
    if (!st) std::fprintf(stderr, "write %s: %s\n", name, st.error().message.c_str());
    return st.ok() ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(lock_metre_core_check, int argc, char** argv) {
    std::vector<Held> held;
    const Composition base = fixture(held);
    CHECK(base.timeMap.barToTick(4) == kChange && base.timeMap.barToTick(5) == kChange + 1680);

    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Lock metre");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(base, "song").ok());
    if (int rc = refused(s, person, held)) return rc;

    // New material in bars 3 to 7 of the Lead, Pad and Keys.
    const auto head = s.snapshot("main").value();
    edit::RegenSpec spec;
    spec.tracks = {base.tracks[kLead].id, base.tracks[kPad].id, base.tracks[kKeys].id};
    spec.startBar = 2;
    spec.endBar = 7;
    spec.seed = 7;
    auto proposal = edit::proposeRegeneration(head.envelope.score, head.token.str(), spec);
    if (!proposal) std::fprintf(stderr, "%s: %s\n", proposal.error().code.c_str(), proposal.error().message.c_str());
    CHECK(proposal.ok());
    CHECK(ws::acceptScopedProposal(s, proposal.value(), "main", ws::Actor::user()).ok());
    const Composition regenerated = s.snapshot("main").value().envelope.score;
    for (int track : {kLead, kPad, kKeys}) {  // new notes on both sides of the change
        int before = 0, after = 0;
        for (const Note& n : regenerated.tracks[static_cast<std::size_t>(track)].notes) {
            const auto& old = head.envelope.score.tracks[static_cast<std::size_t>(track)].notes;
            if (std::any_of(old.begin(), old.end(), [&](const Note& o) { return o.id == n.id; })) continue;
            ++(n.start < kChange ? before : after);
        }
        std::printf("track %d: %d new notes before the change, %d after\n", track, before, after);
        CHECK(before > 0 && after > 0);
    }

    // By hand: an unlocked Lead note goes from the 4/4 side to the 7/8 side.
    auto person2 = ws::DocumentBridge::attach(s).take();
    Composition moved = person2.score();
    auto& lead = moved.tracks[kLead].notes;
    auto free = std::find_if(lead.begin(), lead.end(), [](const Note& n) { return !n.locked && n.start < kChange; });
    CHECK(free != lead.end());
    const StableId freeId = free->id;
    CHECK(edit::moveNote(moved, moved.tracks[kLead].id, freeId, 8640 - free->start, 0).ok());
    CHECK(person2.edit(moved, "move over the change").ok());
    moved = s.snapshot("main").value().envelope.score;
    Note* there = findNote(moved, {kLead, freeId});
    CHECK(there != nullptr && there->start == 8640);
    if (int rc = refused(s, person2, held)) return rc;

    if (argc >= 3 && std::string(argv[1]) == "--write") {
        Composition planted = regenerated;
        Note* cut = findNote(planted, held[0]);
        CHECK(cut != nullptr);
        cut->duration = kChange - cut->start;
        const std::string dir = argv[2];
        if (write(dir, "base.mid", base) || write(dir, "regenerated.mid", regenerated) || write(dir, "moved.mid", moved) ||
            write(dir, "planted.mid", planted))
            return 1;
    }
    std::printf("lock_metre_check: OK\n");
    return 0;
}
