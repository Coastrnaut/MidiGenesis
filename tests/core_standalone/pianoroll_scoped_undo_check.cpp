// MG-1576 (CAP-0204 AC-4): undoing a passage or a track change reverts only that passage or track and keeps later
// independent changes to other tracks; an overlapping later change is reported as a conflict instead of being lost.
// History of a planted two-track song: step 1 edits Lead bars 1-4 and renames Lead, step 2 edits Bass, step 3 edits Lead
// bar 8. Undoing step 1 on Lead brings back the old Lead notes of bars 1-4 and the old name, keeps the Bass edit and the
// later Lead bar-8 edit; undoing it on Lead bars 1-2 brings back only those bars; later edits of the same notes and a
// later note at a restored place are conflicts that change nothing; Bass and other settings are never touched; the
// result is one UndoHistory step that one ordinary undo reverses. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/scoped_undo.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::roll;

constexpr Tick kBar = 1920;
std::string json(const Composition& c) { return toJson(c).dump(); }

struct History {
    UndoHistory h;
    StableId lead = 0, bass = 0;
};

Composition planted(StableId& lead, StableId& bass) {
    Composition c;
    for (const char* name : {"Lead", "Bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    lead = c.tracks[0].id;
    bass = c.tracks[1].id;
    for (int bar = 0; bar < 8; ++bar) {
        c.tracks[0].notes.push_back({c.allocateId(), bar * kBar, 480, 72, 90});
        c.tracks[1].notes.push_back({c.allocateId(), bar * kBar, 960, 40, 90});
    }
    return c;
}

// Step 1: Lead bars 1-4 up a tone, plus a new Lead note in bar 2 and the first Lead note deleted; Lead renamed.
// Step 2: Bass bar 1 louder. Step 3: Lead bar 8 down an octave.
History history() {
    History H;
    Composition c = planted(H.lead, H.bass);
    H.h.push(c, "load");
    for (auto& n : c.tracks[0].notes)
        if (n.start < 4 * kBar && n.start > 0) n.pitch = 74;
    c.tracks[0].notes.erase(c.tracks[0].notes.begin());  // bar 1 note deleted
    c.tracks[0].notes.push_back({c.allocateId(), kBar + 960, 240, 79, 80});  // new note in bar 2
    c.tracks[0].sortEvents();
    c.tracks[0].name = "Lead line";
    H.h.push(c, "Edit lead");
    c.tracks[1].notes[0].velocity = 120;
    H.h.push(c, "Louder bass");
    c.tracks[0].notes.back().pitch = 60;  // bar 8
    H.h.push(c, "Lower lead end");
    return H;
}

const Track& track(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return t;
    return c.tracks.front();
}

int checkTrackUndo() {
    History H = history();
    const Composition before = *H.h.stateAt(0), after = *H.h.stateAt(1), current = *H.h.current();
    CHECK(touchesScope(before, after, {{H.lead}, std::nullopt}));
    CHECK(!touchesScope(before, after, {{H.bass}, std::nullopt}));
    auto r = scopedUndo(before, after, current, {{H.lead}, std::nullopt}, H.h.labelAt(1));
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    const Composition& s = r.value().song;
    const Track& L = track(s, H.lead);
    CHECK(L.name == "Lead");  // the setting comes back on a whole-track undo
    CHECK(L.notes.size() == 8);
    for (int bar = 0; bar < 7; ++bar) CHECK(L.notes[bar].start == bar * kBar && L.notes[bar].pitch == 72);  // bars 1-7 as before
    CHECK(L.notes[7].pitch == 60);  // the later bar-8 edit is kept
    CHECK(track(s, H.bass) == track(current, H.bass));  // the later Bass edit is kept, Bass untouched
    CHECK(r.value().restored == 4 && r.value().removed == 1 && r.value().settingsRestored == 1);
    CHECK(r.value().label == "Undo Edit lead in Lead line");
    // One new step; one ordinary undo returns to the song before it.
    H.h.push(s, r.value().label);
    const Composition* u = H.h.undo();
    CHECK(u && json(*u) == json(current));
    return 0;
}

int checkPassageUndo() {
    History H = history();
    const Composition before = *H.h.stateAt(0), after = *H.h.stateAt(1), current = *H.h.current();
    auto r = scopedUndo(before, after, current, {{H.lead}, std::pair{1, 2}}, H.h.labelAt(1));
    CHECK(r.ok());
    const Track& L = track(r.value().song, H.lead);
    CHECK(L.name == "Lead line");  // a passage undo leaves the settings
    for (const auto& n : L.notes) {
        if (n.start < 2 * kBar) CHECK(n.pitch == 72);                               // bars 1-2 back (and the new note gone)
        else if (n.start < 4 * kBar) CHECK(n.pitch == 74);                          // bars 3-4 keep the change
    }
    CHECK(L.notes.size() == 8);
    CHECK(r.value().restored == 2 && r.value().removed == 1);
    CHECK(r.value().label == "Undo Edit lead in Lead line, bars 1-2");
    CHECK(track(r.value().song, H.bass) == track(current, H.bass));
    // Bars 5-7 were not changed by step 1.
    auto none = scopedUndo(before, after, current, {{H.lead}, std::pair{5, 7}}, "Edit lead");
    CHECK(!none.ok() && none.error().code == "pianoroll.undo_nothing_in_scope");
    return 0;
}

int checkConflicts() {
    History H = history();
    const Composition before = *H.h.stateAt(0), after = *H.h.stateAt(1);
    // A later edit of a note step 1 also edited (bar 3).
    Composition later = *H.h.current();
    for (auto& n : later.tracks[0].notes)
        if (n.start == 2 * kBar) n.velocity = 30;
    const std::string snapshot = json(later);
    auto r = scopedUndo(before, after, later, {{H.lead}, std::nullopt}, "Edit lead");
    CHECK(!r.ok() && r.error().code == "pianoroll.undo_conflict");
    CHECK(r.error().message.find("bar 3 pitch 74") != std::string::npos);
    CHECK(json(later) == snapshot);
    // A later delete of the note step 1 created.
    Composition deleted = *H.h.current();
    std::erase_if(deleted.tracks[0].notes, [](const Note& n) { return n.pitch == 79; });
    auto d = scopedUndo(before, after, deleted, {{H.lead}, std::nullopt}, "Edit lead");
    CHECK(!d.ok() && d.error().code == "pianoroll.undo_conflict");
    // A later note of the same pitch where the deleted bar-1 note would return.
    Composition overlap = *H.h.current();
    overlap.tracks[0].notes.push_back({overlap.allocateId(), 120, 240, 72, 64});
    overlap.tracks[0].sortEvents();
    auto o = scopedUndo(before, after, overlap, {{H.lead}, std::nullopt}, "Edit lead");
    CHECK(!o.ok() && o.error().code == "pianoroll.undo_conflict");
    CHECK(o.error().message.find("overlaps a restored note") != std::string::npos);
    // A later rename conflicts with the whole-track undo but not with a passage undo.
    Composition renamed = *H.h.current();
    renamed.tracks[0].name = "Hook";
    auto n = scopedUndo(before, after, renamed, {{H.lead}, std::nullopt}, "Edit lead");
    CHECK(!n.ok() && n.error().message.find("Hook settings") != std::string::npos);
    CHECK(scopedUndo(before, after, renamed, {{H.lead}, std::pair{1, 2}}, "Edit lead").ok());
    // Locks and bad scopes.
    Composition locked = *H.h.current();
    locked.tracks[0].locked = true;
    auto lk = scopedUndo(before, after, locked, {{H.lead}, std::pair{1, 2}}, "Edit lead");
    CHECK(!lk.ok() && lk.error().code == "pianoroll.track_locked");
    CHECK(scopedUndo(before, after, *H.h.current(), {{}, std::nullopt}, "x").error().code == "pianoroll.undo_bad_scope");
    CHECK(scopedUndo(before, after, *H.h.current(), {{H.lead}, std::pair{3, 2}}, "x").error().code == "pianoroll.undo_bad_scope");
    CHECK(scopedUndo(before, after, *H.h.current(), {{999999}, std::nullopt}, "x").error().code == "pianoroll.undo_track_missing");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_scoped_undo_check) {
    if (int r = checkTrackUndo(); r != 0) return r;
    if (int r = checkPassageUndo(); r != 0) return r;
    if (int r = checkConflicts(); r != 0) return r;
    std::printf("pianoroll_scoped_undo_check: OK\n");
    return 0;
}
