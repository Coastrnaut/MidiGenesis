// Qt-free MG-499 side-by-side synchronization check (mg_core only; every preset including core-only). syncViewport
// copies exactly scroll x/y, zoom and row height and keeps the target's size, so both views show the same first tick and
// top pitch; mapSelection keeps the IDs present on the other side (unique, input order) and lists the others; the
// read-only sink refuses note moves, deletes, creations and controller edits with pianoroll.read_only and counts them.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/compare_sync.h"
#include "midigenesis/pianoroll/expression.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

namespace {
Composition song(bool withExtra) {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "Keys";
    for (StableId i = 0; i < 4; ++i) {
        Note n;
        n.id = 10 + i;
        n.start = Tick(i) * 480;
        n.duration = 480;
        n.pitch = 60 + int(i);
        t.notes.push_back(n);
    }
    if (withExtra) {
        Note n;
        n.id = 99;
        n.start = 1920;
        n.duration = 240;
        n.pitch = 72;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
}  // namespace

MG_TEST_MAIN(compare_sync_check) {
    Viewport a;
    a.width = 900;
    a.height = 300;
    a.scrollX = 1234;
    a.scrollY = 456;
    a.rowHeight = 11;
    a.zoom = Zoom{3, 8};
    Viewport b;
    b.width = 640;
    b.height = 200;
    const Viewport s = syncViewport(a, b);
    CHECK(s.scrollX == 1234 && s.scrollY == 456 && s.rowHeight == 11 && s.zoom == (Zoom{3, 8}));
    CHECK(s.width == 640 && s.height == 200);
    CHECK(s.visibleTicks().begin == a.visibleTicks().begin);
    CHECK(s.pitchAtY(0) == a.pitchAtY(0));
    const Viewport back = syncViewport(s, a);
    CHECK(back.width == 900 && back.height == 300 && back.scrollX == a.scrollX && back.zoom == a.zoom);

    const auto base = Scene::build(song(false)).take();
    const auto cand = Scene::build(song(true)).take();
    const MappedSelection m1 = mapSelection({11, 99, 12, 11}, base);
    CHECK((m1.ids == std::vector<StableId>{11, 12}));
    CHECK((m1.withoutMatch == std::vector<StableId>{99}));
    const MappedSelection m2 = mapSelection({13, 99}, cand);
    CHECK((m2.ids == std::vector<StableId>{13, 99}) && m2.withoutMatch.empty());
    const MappedSelection m3 = mapSelection({}, cand);
    CHECK(m3.ids.empty() && m3.withoutMatch.empty());

    ReadOnlyEditSink sink;
    NoteEdit move;
    move.kind = EditKind::Move;
    move.targets = {NoteTarget{11, 1}};
    EditScope scope;
    scope.tracks = {1};
    auto r1 = sink.submit(move, scope);
    CHECK(!r1.ok() && r1.error().code == "pianoroll.read_only" && r1.error().message == kReadOnlyCompareMessage);
    NoteEdit del;
    del.kind = EditKind::Delete;
    del.targets = {NoteTarget{12, 1}};
    CHECK(sink.submit(del, scope).error().code == "pianoroll.read_only");
    NoteEdit create;
    create.kind = EditKind::Create;
    CHECK(sink.submit(create, scope).error().code == "pianoroll.read_only");
    CHECK(sink.submitExpression(ExpressionEdit{}, scope).error().code == "pianoroll.read_only");
    CHECK(sink.refused() == 4);
    std::printf("compare_sync_check: OK\n");
    return 0;
}
