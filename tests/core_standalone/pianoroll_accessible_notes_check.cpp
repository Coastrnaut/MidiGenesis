// Qt-free check for MG-530 accessible notes: links only mg_core and runs in every preset incl. core-only.
// Oracle: the expected spoken strings are written out literally here (not produced by the code under test); list
// membership is compared with a brute-force rectangle scan of every note; building the list must not change inputs.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/accessible_notes.h"
#include "midigenesis/pianoroll/edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_EQ(a, b) do { const std::string _a = (a), _b = (b); if (_a != _b) { std::fprintf(stderr, "CHECK_EQ failed (%s:%d)\n  got:  %s\n  want: %s\n", __FILE__, __LINE__, _a.c_str(), _b.c_str()); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

static_assert(kMaxAccessibleNotes == 512, "MG-530 documented cap");

namespace {

Note mk(Composition& c, Tick start, Tick dur, int pitch, int vel = 90, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    n.locked = locked;
    return n;
}

Track& addTrack(Composition& c, const std::string& name, int channel = 0, TrackRole role = TrackRole::Other) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = channel;
    t.role = role;
    c.tracks.push_back(t);
    return c.tracks.back();
}

bool intersectsView(const PixelRect& r, const Viewport& vp) {
    return r.x < vp.width && r.x + r.w > 0 && r.y < vp.height && r.y + r.h > 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_accessible_notes_check) {
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setMeter(2, 3, 4);  // bar 3 (1-based) onwards in 3/4, starting at tick 3840
    {
        Track& piano = addTrack(c, "Piano");
        piano.notes.push_back(mk(c, 0, 480, 60, 96));                   // C4
        piano.notes.push_back(mk(c, 2160, 240, 64));                    // E4, bar 2 beat 1 + 240
        piano.notes.push_back(mk(c, 0, 1680, 67, 90, true));            // G4 locked, 3 1/2 beats
        piano.notes.push_back(mk(c, 9600, 480, 60));                    // outside the view
    }
    { Track& bass = addTrack(c, "Bass", 1, TrackRole::Bass); bass.notes.push_back(mk(c, 960, 480, 36)); }
    { Track& drums = addTrack(c, "Drums", 9, TrackRole::Drums); drums.notes.push_back(mk(c, 0, 120, 38)); }
    const StableId tPiano = c.tracks[0].id, tBass = c.tracks[1].id, tDrums = c.tracks[2].id;
    const StableId nC4 = c.tracks[0].notes[0].id, nE4 = c.tracks[0].notes[1].id, nG4 = c.tracks[0].notes[2].id;
    const StableId nFar = c.tracks[0].notes[3].id, nC2 = c.tracks[1].notes[0].id, nD2 = c.tracks[2].notes[0].id;

    auto built = Scene::build(c);
    CHECK(built.ok());
    const Scene scene = std::move(built).take();

    // --- wording (literal oracle) ---
    const TimeMap* tm = &c.timeMap;
    CHECK_EQ(positionWords(0, tm), "bar 1 beat 1");
    CHECK_EQ(positionWords(2160, tm), "bar 2 beat 1, tick 240");
    CHECK_EQ(positionWords(4320, tm), "bar 3 beat 2");  // 3/4 bar: meter-aware
    CHECK_EQ(positionWords(5, nullptr), "tick 5");
    CHECK_EQ(lengthWords(480, 0, tm), "1 beat (480 ticks)");
    CHECK_EQ(lengthWords(240, 0, tm), "1/2 beat (240 ticks)");
    CHECK_EQ(lengthWords(1680, 0, tm), "3 1/2 beats (1680 ticks)");
    CHECK_EQ(lengthWords(1440, 3840, tm), "3 beats (1440 ticks)");
    CHECK_EQ(lengthWords(1, 0, tm), "1/480 beat (1 tick)");
    CHECK_EQ(lengthWords(7, 0, nullptr), "7 ticks");

    const NoteWording wPiano = noteWording(scene, &c, tPiano, tm, false);
    CHECK(wPiano.trackNumber == 1 && wPiano.trackName == "Piano" && !wPiano.drumNames);
    const NoteWording wDrums = noteWording(scene, &c, tDrums, tm, false);
    CHECK(wDrums.trackNumber == 3 && wDrums.drumNames);
    CHECK(!noteWording(scene, &c, tDrums, tm, true).drumNames);  // pitch view: no drum names
    const NoteWording wNoSong = noteWording(scene, nullptr, tBass, tm, false);
    CHECK(wNoSong.trackNumber == 2 && wNoSong.trackName.empty());

    const NoteItem* c4 = scene.findNote(nC4);
    CHECK(c4 != nullptr);
    NoteStates cs;
    cs.cursor = true;
    cs.selected = true;
    CHECK_EQ(describeNote(*c4, wPiano, cs),
             "C4 (60), bar 1 beat 1, length 1 beat (480 ticks), velocity 96, track 1 Piano, note cursor, selected");
    NoteStates ls;
    ls.locked = true;
    CHECK_EQ(describeNote(*scene.findNote(nG4), wPiano, ls),
             "G4 (67), bar 1 beat 1, length 3 1/2 beats (1680 ticks), velocity 90, track 1 Piano, locked");
    NoteStates ctx;
    ctx.context = true;
    CHECK_EQ(describeNote(*scene.findNote(nC2), noteWording(scene, &c, tBass, tm, false), ctx),
             "C2 (36), bar 1 beat 3, length 1 beat (480 ticks), velocity 90, track 2 Bass, context, not editable");
    CHECK_EQ(describeNote(*scene.findNote(nD2), wDrums, ctx),
             "D2 (38) Acoustic Snare, bar 1 beat 1, length 1/4 beat (120 ticks), velocity 90, track 3 Drums, context, not editable");
    NoteStates out;
    out.cursor = true;
    out.outsideView = true;
    CHECK_EQ(describeNote(*scene.findNote(nE4), noteWording(scene, nullptr, tPiano, tm, false), out),
             "E4 (64), bar 2 beat 1, tick 240, length 1/2 beat (240 ticks), velocity 90, track 1, note cursor, outside the view");

    // --- list ---
    Viewport vp;
    vp.width = 800;
    vp.height = 400;
    vp.scrollY = (127 - 80) * vp.rowHeight;  // pitches 80 down to 31 visible
    LayerOrder order = LayerOrder::fromScene(scene);
    order.active = tPiano;
    EditScope scope = focusScope(c, order);
    CHECK(scope.contains(tPiano) && !scope.contains(tBass));
    const LayerOrder orderBefore = order;
    const Viewport vpBefore = vp;
    const std::vector<StableId> sel = {nC4};

    AccessibleNoteList list = accessibleNotes(scene, order, vp, scope, sel, nC4);
    CHECK(order.active == orderBefore.active && vp == vpBefore);  // inputs untouched
    // Oracle: brute-force rectangle scan over every note of every visible layer.
    std::vector<StableId> brute;
    for (const auto& t : scene.tracks())
        for (const auto& n : t.items)
            if (intersectsView(vp.noteRect(n), vp)) brute.push_back(n.noteId);
    std::vector<StableId> got;
    for (const auto& a : list.notes) got.push_back(a.noteId);
    std::vector<StableId> gotSorted = got, bruteSorted = brute;
    std::sort(gotSorted.begin(), gotSorted.end());
    std::sort(bruteSorted.begin(), bruteSorted.end());
    CHECK(gotSorted == bruteSorted);
    CHECK(list.inView == 5 && !list.capped);
    // Order: start, pitch descending, track, note ID.
    const std::vector<StableId> wantOrder = {nG4, nC4, nD2, nC2, nE4};
    CHECK(got == wantOrder);
    CHECK(list.notes[1].states.cursor && list.notes[1].states.selected && !list.notes[1].states.context);
    CHECK(list.notes[0].states.locked && !list.notes[0].states.selected);
    CHECK(list.notes[2].states.context && list.notes[3].states.context);  // drums and bass are context in focus mode
    CHECK(list.notes[1].rect == vp.noteRect(*c4));
    for (const auto& a : list.notes) CHECK(!a.states.outsideView);

    // Cursor outside the view: appended last, marked.
    AccessibleNoteList far = accessibleNotes(scene, order, vp, scope, {}, nFar);
    CHECK(far.notes.size() == 6 && far.inView == 5);
    CHECK(far.notes.back().noteId == nFar && far.notes.back().states.outsideView && far.notes.back().states.cursor);

    // Hidden layer: its notes are not items, even as cursor.
    LayerOrder hidden = order;
    for (auto& l : hidden.layers)
        if (l.trackId == tBass) l.visible = false;
    AccessibleNoteList h = accessibleNotes(scene, hidden, vp, scope, {}, nC2);
    CHECK(h.inView == 4);
    for (const auto& a : h.notes) CHECK(a.noteId != nC2);

    // Cap: 2 listed, earliest first; the cursor beyond the cap is appended (not marked outside the view).
    AccessibleNoteList cap = accessibleNotes(scene, order, vp, scope, {}, nE4, 2);
    CHECK(cap.capped && cap.inView == 5 && cap.notes.size() == 3);
    CHECK(cap.notes[0].noteId == nG4 && cap.notes[1].noteId == nC4 && cap.notes[2].noteId == nE4);
    CHECK(!cap.notes[2].states.outsideView && cap.notes[2].states.cursor);
    AccessibleNoteList cap2 = accessibleNotes(scene, order, vp, scope, {}, nC4, 2);
    CHECK(cap2.notes.size() == 2);  // cursor already listed: not duplicated

    // Multi-track scope: no context notes.
    EditScope multi;
    multi.mode = EditMode::MultiTrack;
    multi.tracks = {tPiano, tBass, tDrums};
    std::sort(multi.tracks.begin(), multi.tracks.end());
    for (const auto& a : accessibleNotes(scene, order, vp, multi, {}, 0).notes) CHECK(!a.states.context);

    // Empty view.
    Viewport empty = vp;
    empty.scrollX = 100000;
    AccessibleNoteList none = accessibleNotes(scene, order, empty, scope, {}, 0);
    CHECK(none.notes.empty() && none.inView == 0);

    // Summary.
    CHECK_EQ(accessibleSummary(list, "C4 (60), bar 1 beat 1", 1, "track 1 Piano"),
             "Note cursor: C4 (60), bar 1 beat 1. 1 note selected. Active track: track 1 Piano. 5 notes in view.");
    CHECK_EQ(accessibleSummary(none, "", 0, "track 1 Piano"),
             "No note cursor. 0 notes selected. Active track: track 1 Piano. 0 notes in view.");
    CHECK_EQ(accessibleSummary(cap, "", 2, "none"),
             "No note cursor. 2 notes selected. Active track: none. 5 notes in view; first 2 listed.");

    // Track switching: visible, editable, song order, wrapping.
    CHECK(nextEditableLayer(scene, order, tPiano, 1) == tBass);
    CHECK(nextEditableLayer(scene, order, tDrums, 1) == tPiano);
    CHECK(nextEditableLayer(scene, order, tPiano, -1) == tDrums);
    LayerOrder skip = order;
    for (auto& l : skip.layers)
        if (l.trackId == tBass) l.editable = false;
    CHECK(nextEditableLayer(scene, skip, tPiano, 1) == tDrums);
    CHECK(nextEditableLayer(scene, skip, tBass, 1) == tPiano);   // not a candidate: first
    CHECK(nextEditableLayer(scene, skip, tBass, -1) == tDrums);  // not a candidate: last
    LayerOrder noneEditable = order;
    for (auto& l : noneEditable.layers) l.visible = false;
    CHECK(nextEditableLayer(scene, noneEditable, tPiano, 1) == 0);

    std::printf("pianoroll_accessible_notes_check: OK\n");
    return 0;
}
