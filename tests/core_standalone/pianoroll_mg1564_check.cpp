// MG-1564, without a window: the note cursor walks every note of a dense passage, the locked ones as stops to read, and a move
// drag keeps the axis of its first six pixels.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/select.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;
using Kind = GestureResult::Kind;

namespace {

// Four bars of five-note chords, one chord a bar; the second chord is locked, the last one comes late in its bar.
Composition denseChords() {
    Composition c;
    Track& t = fxTrack(c, "Keys");
    for (int bar = 0; bar < 4; ++bar)
        for (const int step : {12, 0, 7, 4, 10}) {  // not in the order of the walk
            Note n = fxNote(c, bar * 1920 + (bar == 3 ? 1680 : 0), 240, 60 + bar + step);
            n.locked = bar == 1;
            t.notes.push_back(n);
        }
    fxTrack(c, "Other").notes = {fxNote(c, 0, 480, 50)};
    return c;
}

int denseWalk() {
    const Composition c = denseChords();
    const Scene scene = Scene::build(c).value();
    RollGesture g;
    g.setScope(focusScope(c, LayerOrder::fromScene(scene)));
    std::vector<StableId> visited;
    std::vector<const NoteItem*> stops;
    for (;;) {
        g.stepCursor(scene, CursorStep::Next, false);
        if (!visited.empty() && visited.back() == g.cursor()) break;  // the end: the cursor stays
        visited.push_back(g.cursor());
        stops.push_back(scene.findNote(g.cursor()));
        CHECK(visited.size() <= 20);
        CHECK(g.selectedIds() == (stops.back()->locked ? std::vector<StableId>{} : std::vector<StableId>{g.cursor()}));
        if (stops.back()->locked) {
            CHECK(g.deleteSelection().code == "pianoroll.empty_selection");
            CHECK(g.nudge(scene, 480, 0).code == "pianoroll.empty_selection");
        }
    }
    CHECK(visited.size() == 20 && std::set<StableId>(visited.begin(), visited.end()).size() == 20);  // "locked skipped" fails here: 15
    for (std::size_t i = 1; i < stops.size(); ++i)
        CHECK(stops[i - 1]->start < stops[i]->start || (stops[i - 1]->start == stops[i]->start && stops[i - 1]->pitch < stops[i]->pitch));

    // Extending back from the last note walks over the locked chord and takes none of it; from inside it, to the end takes
    // what follows.
    g.clearSelection();
    for (int i = 0; i < 20; ++i) g.stepCursor(scene, CursorStep::Prev, true);
    CHECK(g.selectedIds().size() == 14 && g.cursor() == visited.front());
    g.clearSelection();
    for (int i = 0; i < 7; ++i) g.stepCursor(scene, CursorStep::Next, false);
    CHECK(g.cursor() == visited[7] && scene.findNote(g.cursor())->locked && g.selection().empty());
    g.extendCursorTo(scene, false);
    CHECK(g.selectedIds().size() == 10);
    CHECK(g.toggleCursor(scene).kind == Kind::SelectionChanged);  // the last note, which is editable
    // Up and down inside the locked chord.
    CHECK(stepCursor(scene, g.scope(), visited[5], CursorStep::Up) == visited[6]);
    CHECK(stepCursor(scene, g.scope(), visited[6], CursorStep::Down) == visited[5]);

    // Every note locked: the cursor still walks.
    Composition all = c;
    for (Note& n : all.tracks[0].notes) n.locked = true;
    const Scene locked = Scene::build(all).value();
    RollGesture w;
    w.setScope(focusScope(all, LayerOrder::fromScene(locked)));
    w.stepCursor(locked, CursorStep::Prev, false);
    CHECK(w.cursor() == visited.back() && w.selection().empty());
    return 0;
}

// One drag from the middle of the first note over `path` (offsets in pixels); the edit of the release.
NoteEdit dragged(RollGesture& g, const Scene& scene, const std::vector<std::pair<int, int>>& path) {
    const Viewport vp = multiTrackView();  // 8 ticks a pixel, 8 pixels a row
    const LayerOrder order = LayerOrder::fromScene(scene);
    const NoteItem& n = scene.tracks()[0].items[0];
    const std::int64_t x = vp.xOfTick(n.start) + 30, y = vp.yOfPitch(n.pitch) + 4;
    g.press(scene, order, vp, x, y);
    for (const auto& [dx, dy] : path) g.move(scene, vp, x + dx, y + dy);
    return g.release(scene, vp, x + path.back().first, y + path.back().second).edit;
}

int firstAxis() {
    Composition c;
    fxTrack(c, "A").notes = {fxNote(c, 960, 480, 65)};
    const Scene scene = Scene::build(c).value();
    RollGesture g;
    g.setScope(focusScope(c, LayerOrder::fromScene(scene)));
    const std::vector<std::pair<int, int>> rightThenDown = {{4, 1}, {7, 1}, {40, 5}, {40, 60}}, downThenRight = {{1, 8}, {60, 8}};

    NoteEdit e = dragged(g, scene, rightThenDown);  // off at first: as before
    CHECK(e.deltaTick == 320 && e.deltaPitch < 0);
    g.setFirstAxisLock(true);
    e = dragged(g, scene, rightThenDown);
    CHECK(e.deltaTick == 320 && e.deltaPitch == 0);  // "axis from the whole path" fails here: down 60 is more than right 40
    e = dragged(g, scene, downThenRight);
    CHECK(e.deltaTick == 0 && e.deltaPitch == -1);  // and here
    CHECK(dragged(g, scene, {{6, 6}, {16, 40}}).deltaPitch == 0);  // a tie is time; each drag decides anew

    // Shift does not decide again.
    const Viewport vp = multiTrackView();
    const std::int64_t x = vp.xOfTick(960) + 30, y = vp.yOfPitch(65) + 4;
    g.press(scene, LayerOrder::fromScene(scene), vp, x, y);
    g.move(scene, vp, x + 10, y);
    g.setConstrain(true);
    g.move(scene, vp, x + 10, y + 40);
    CHECK(g.preview().axis == Axis::Time && g.preview().deltaTick == 80 && g.preview().deltaPitch == 0);
    CHECK(describePreview(g.preview()).find("time only") != std::string::npos);
    g.cancel();

    // Resizing the end is as before.
    g.press(scene, LayerOrder::fromScene(scene), vp, vp.xOfTick(1440) - 1, y);
    g.move(scene, vp, vp.xOfTick(1440) - 1, y + 20);
    g.move(scene, vp, vp.xOfTick(1440) + 15, y + 20);
    CHECK(g.preview().kind == EditKind::Resize && g.preview().deltaDuration > 0);
    g.cancel();
    return 0;
}
}  // namespace

MG_TEST_MAIN(pianoroll_mg1564_check) {
    if (denseWalk() != 0 || firstAxis() != 0) return 1;
    std::printf("pianoroll_mg1564_check: OK\n");
    return 0;
}
