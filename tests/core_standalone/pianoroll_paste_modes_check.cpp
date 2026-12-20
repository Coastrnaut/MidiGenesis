// MG-3777 (CAP-0198 AC-3): paste modes merge, replace and insert, each one edit and one undo. A one-bar phrase copied from
// track A is pasted at bar 3 of a planted song: merge keeps both, replace leaves only the pasted notes starting in the span
// (a note ringing in from bar 2 is kept), insert moves the later notes of A by one bar; track B is never touched. Each
// paste is one UndoHistory step: one undo restores the song byte-identically and one redo repeats it. Locked notes and
// tracks refuse the whole paste; an insert past the song range is refused; an empty span is still one edit. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/clipboard.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::roll;

struct Fx {
    Composition song;
    StableId a = 0, b = 0;
};

Fx planted() {
    Fx f;
    Composition& c = f.song;
    Track A, B;
    A.id = c.allocateId();
    A.name = "A";
    B.id = c.allocateId();
    B.name = "B";
    A.notes = {{c.allocateId(), 0, 480, 60, 90},      // bar 1: the phrase that is copied
               {c.allocateId(), 3360, 960, 67, 90},   // bar 2, rings into bar 3
               {c.allocateId(), 3840, 480, 62, 90},   // bar 3
               {c.allocateId(), 4320, 480, 64, 90},   // bar 3
               {c.allocateId(), 5760, 480, 65, 90}};  // bar 4
    B.notes = {{c.allocateId(), 3840, 480, 50, 90}};
    f.a = A.id;
    f.b = B.id;
    c.tracks = {A, B};
    return f;
}

EditScope scopeOf(const Fx& f) {
    EditScope s;
    s.mode = EditMode::MultiTrack;
    s.tracks = {f.a, f.b};
    return s;
}

const Track& track(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return t;
    return c.tracks.front();
}

int starting(const Track& t, Tick from, Tick to) {
    int n = 0;
    for (const auto& x : t.notes) n += (x.start >= from && x.start < to) ? 1 : 0;
    return n;
}

// Applies the paste as one UndoHistory step, checks one undo and one redo, leaves `song` pasted.
int pasteOneStep(Composition& song, const NoteEdit& e, const EditScope& scope) {
    const std::string before = toJson(song).dump();
    UndoHistory h;
    h.push(song, "before");
    CHECK(applyEdit(song, e, scope).ok());
    h.push(song, e.label());
    const std::string after = toJson(song).dump();
    CHECK(after != before);
    const Composition* u = h.undo();
    CHECK(u && toJson(*u).dump() == before);  // one undo restores the span exactly
    CHECK(!h.canUndo());
    const Composition* r = h.redo();
    CHECK(r && toJson(*r).dump() == after);
    return 0;
}

int checkModes() {
    for (PasteMode mode : {PasteMode::Merge, PasteMode::Replace, PasteMode::Insert}) {
        Fx f = planted();
        const EditScope scope = scopeOf(f);
        auto clip = copyNotes(f.song, {{track(f.song, f.a).notes[0].id, f.a}});
        CHECK(clip.ok());
        auto e = pasteEdit(f.song, clip.value(), 2, TrackMapping{}, scope, mode);
        CHECK(e.ok());
        const Composition original = f.song;
        if (int r = pasteOneStep(f.song, e.value(), scope); r != 0) return r;
        const Track& A = track(f.song, f.a);
        CHECK(track(f.song, f.b).notes == track(original, f.b).notes);  // B untouched in every mode
        switch (mode) {
            case PasteMode::Merge:
                CHECK(A.notes.size() == 6);
                CHECK(starting(A, 3840, 5760) == 3);
                CHECK(e.value().kind == EditKind::Create);
                break;
            case PasteMode::Replace:
                CHECK(A.notes.size() == 4);
                CHECK(starting(A, 3840, 5760) == 1);  // only the pasted note starts in the span
                for (const auto& n : A.notes)
                    if (n.start >= 3840 && n.start < 5760) CHECK(n.pitch == 60);
                CHECK(starting(A, 3360, 3361) == 1);  // the ring-in note is kept
                CHECK(starting(A, 5760, 5761) == 1);
                CHECK(e.value().label() == "Paste (replace) 1 note in 1 track, 2 removed");
                break;
            case PasteMode::Insert: {
                CHECK(A.notes.size() == 6);
                CHECK(e.value().deltaTick == 1920);
                CHECK(starting(A, 3360, 3361) == 1);  // started before the paste bar: stays
                CHECK(starting(A, 3840, 3841) == 1);  // the pasted note
                CHECK(starting(A, 5760, 5761) == 1 && starting(A, 6240, 6241) == 1 && starting(A, 7680, 7681) == 1);
                for (const auto& n : A.notes)
                    if (n.start == 5760) CHECK(n.pitch == 62);
                CHECK(e.value().label() == "Paste (insert) 1 note in 1 track, 3 moved later");
                break;
            }
        }
    }
    return 0;
}

int checkRefusals() {
    // A locked note in the replace span: the whole paste refused, nothing changed.
    {
        Fx f = planted();
        f.song.tracks[0].notes[2].locked = true;
        const EditScope scope = scopeOf(f);
        auto clip = copyNotes(f.song, {{f.song.tracks[0].notes[0].id, f.a}});
        auto e = pasteEdit(f.song, clip.value(), 2, TrackMapping{}, scope, PasteMode::Replace);
        CHECK(e.ok());
        const std::string before = toJson(f.song).dump();
        Status st = applyEdit(f.song, e.value(), scope);
        CHECK(!st.ok() && st.error().code == "pianoroll.note_locked");
        CHECK(toJson(f.song).dump() == before);
        // The same note is later than the insert point: insert is refused too.
        auto ins = pasteEdit(f.song, clip.value(), 2, TrackMapping{}, scope, PasteMode::Insert);
        CHECK(!applyEdit(f.song, ins.value(), scope).ok());
        CHECK(toJson(f.song).dump() == before);
        // Merge does not touch it and works.
        auto mer = pasteEdit(f.song, clip.value(), 2, TrackMapping{}, scope, PasteMode::Merge);
        CHECK(applyEdit(f.song, mer.value(), scope).ok());
    }
    // A note pushed past the song range by insert.
    {
        Fx f = planted();
        f.song.tracks[0].notes.push_back({f.song.allocateId(), kMaxTick - 960, 480, 70, 90});
        const EditScope scope = scopeOf(f);
        auto clip = copyNotes(f.song, {{f.song.tracks[0].notes[0].id, f.a}});
        auto ins = pasteEdit(f.song, clip.value(), 2, TrackMapping{}, scope, PasteMode::Insert);
        Status st = applyEdit(f.song, ins.value(), scope);
        CHECK(!st.ok() && st.error().code == "pianoroll.edit_out_of_range");
    }
    // Empty span (replace) and nothing after the paste bar (insert): still one edit with the pasted notes.
    {
        Fx f = planted();
        const EditScope scope = scopeOf(f);
        auto clip = copyNotes(f.song, {{f.song.tracks[0].notes[0].id, f.a}});
        auto rep = pasteEdit(f.song, clip.value(), 10, TrackMapping{}, scope, PasteMode::Replace);
        CHECK(rep.ok() && rep.value().targets.empty());
        if (int r = pasteOneStep(f.song, rep.value(), scope); r != 0) return r;
        auto ins = pasteEdit(f.song, clip.value(), 20, TrackMapping{}, scope, PasteMode::Insert);
        CHECK(ins.ok() && ins.value().targets.empty());
        if (int r = pasteOneStep(f.song, ins.value(), scope); r != 0) return r;
    }
    // Mode names and the cycle.
    CHECK(pasteModeName(PasteMode::Replace) == "replace");
    CHECK(nextPasteMode(PasteMode::Merge) == PasteMode::Replace && nextPasteMode(PasteMode::Insert) == PasteMode::Merge);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_paste_modes_check) {
    if (int r = checkModes(); r != 0) return r;
    if (int r = checkRefusals(); r != 0) return r;
    std::printf("pianoroll_paste_modes_check: OK\n");
    return 0;
}
