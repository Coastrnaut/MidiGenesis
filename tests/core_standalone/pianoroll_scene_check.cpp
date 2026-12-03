// Qt-free layered piano roll scene check (MG-407): links only mg_core and runs in every preset incl. core-only.
// Scene build and typed errors, interval-index queries against a brute-force oracle (1,000 random windows over a
// 100,000-note song), bounded examination for one-screen windows, hit testing under both policies, draw-list
// determinism, ordering, batching and clipping, and the recording backend as oracle for every backend.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

namespace {

struct Lcg {  // portable deterministic generator (no implementation-defined distributions)
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

Note mk(Composition& c, Tick start, Tick dur, int pitch, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    n.locked = locked;
    return n;
}

Track& addTrack(Composition& c, const std::string& name) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    c.tracks.push_back(t);
    return c.tracks.back();
}

RenderTheme testTheme() {  // test fixture colours only; the product palette comes from design tokens (MG-410)
    RenderTheme th;
    th.trackColor = [](StableId id) { return Rgba{std::uint8_t(id * 37), std::uint8_t(id * 91), std::uint8_t(200 - id), 255}; };
    return th;
}

std::vector<StableId> bruteVisible(const Scene& s, const LayerOrder& o, const Viewport& vp) {
    std::vector<StableId> ids;
    for (const auto& t : s.tracks()) {
        const LayerView* lv = o.find(t.trackId);
        if (!lv || !lv->visible) continue;
        for (const auto& n : t.items) {
            PixelRect r = vp.noteRect(n);
            if (r.x < vp.width && r.x + r.w > 0 && r.y < vp.height && r.y + r.h > 0) ids.push_back(n.noteId);
        }
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<StableId> drawnNotes(const DrawList& dl, DrawLayer only, bool any) {
    std::vector<StableId> ids;
    for (const auto& b : dl.batches)
        if (any ? (b.layer == DrawLayer::Ghost || b.layer == DrawLayer::Active) : b.layer == only)
            for (const auto& r : b.rects) if (r.noteId) ids.push_back(r.noteId);
    std::sort(ids.begin(), ids.end());
    return ids;
}

int checkBuild() {
    Composition c;
    Track& a = addTrack(c, "A");
    a.notes = {mk(c, 0, 480, 60), mk(c, 480, 240, 64)};
    Track& b = addTrack(c, "B");
    b.locked = true;
    b.notes = {mk(c, 0, 960, 48)};
    addTrack(c, "C");  // empty track
    const std::string before = toJson(c).dump();
    auto s = Scene::build(c);
    CHECK(s.ok());
    CHECK(toJson(c).dump() == before);  // read-only
    CHECK(s->tracks().size() == 3);
    CHECK(s->noteCount() == 3);
    CHECK(s->rejected() == 0);
    CHECK(s->endTick() == 960);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            const NoteItem* it = s->findNote(n.id);
            CHECK(it && it->trackId == t.id && it->start == n.start && it->pitch == n.pitch);
        }
    CHECK(s->findNote(c.tracks[1].notes[0].id)->locked);  // track lock propagates
    CHECK(!s->findNote(c.tracks[0].notes[0].id)->locked);
    CHECK(s->track(c.tracks[2].id) && s->track(c.tracks[2].id)->items.empty());
    CHECK(s->track(9999) == nullptr);

    // Rejected notes are skipped and counted.
    Composition bad = c;
    bad.tracks[0].notes.push_back(mk(bad, 10, 0, 60));
    bad.tracks[0].notes.push_back(mk(bad, 10, 10, 128));
    bad.tracks[0].notes.push_back(mk(bad, 10, -5, 60));
    auto sb = Scene::build(bad);
    CHECK(sb.ok() && sb->rejected() == 3 && sb->noteCount() == 3);

    // Duplicate IDs are typed errors.
    Composition dupN = c;
    dupN.tracks[1].notes.push_back(dupN.tracks[0].notes[0]);
    auto e1 = Scene::build(dupN);
    CHECK(!e1.ok() && e1.error().code == "pianoroll.duplicate_note_id");
    Composition dupT = c;
    dupT.tracks.push_back(dupT.tracks[0]);
    dupT.tracks.back().notes.clear();
    auto e2 = Scene::build(dupT);
    CHECK(!e2.ok() && e2.error().code == "pianoroll.duplicate_track_id");
    // Scene bound (FR-013): exceeding it is a typed error; the default bound is kMaxSceneNotes.
    auto e3 = Scene::build(c, 2);
    CHECK(!e3.ok() && e3.error().code == "pianoroll.too_many_notes");
    CHECK(Scene::build(c, 3).ok());
    static_assert(kMaxSceneNotes == 2'000'000, "default scene bound (FR-013)");

    // Rebuild after a change reflects only the new snapshot.
    Composition c2 = c;
    c2.tracks.erase(c2.tracks.begin());
    auto s2 = Scene::build(c2);
    CHECK(s2.ok() && s2->noteCount() == 1 && s2->findNote(c.tracks[0].notes[0].id) == nullptr);
    std::puts("build: OK");
    return 0;
}

int checkQueries() {
    Composition c;
    c.timeMap = TimeMap(480);
    Lcg g{20261130};
    const Tick bar = 1920, songBars = 2000;
    for (int t = 0; t < 3; ++t) addTrack(c, "T" + std::to_string(t));
    for (int i = 0; i < 100'000; ++i) {
        Track& tr = c.tracks[std::size_t(i % 3)];
        Tick start = g.range(0, songBars * bar);
        Tick dur = (i % 5000 == 0) ? 100 * bar : g.range(30, 1920);
        tr.notes.push_back(mk(c, start, dur, int(g.range(24, 100))));
    }
    auto s = Scene::build(c);
    CHECK(s.ok() && s->noteCount() == 100'000);
    for (int w = 0; w < 1000; ++w) {
        TickRange r;
        r.begin = g.range(-bar, songBars * bar);
        r.end = r.begin + g.range(0, 64 * bar);
        PitchRange p;
        p.low = int(g.range(0, 127));
        p.high = int(g.range(p.low, 127));
        for (const auto& t : s->tracks()) {
            std::vector<std::uint32_t> got;
            t.query(r, p, got);
            std::vector<std::uint32_t> want;
            for (std::uint32_t i = 0; i < t.items.size(); ++i) {
                const auto& n = t.items[i];
                if (n.start < r.end && n.end() > r.begin && n.pitch >= p.low && n.pitch <= p.high) want.push_back(i);
            }
            CHECK(got == want);
        }
    }
    // One-screen window: 4 bars x 24 pitches examines < 10% of all notes.
    std::size_t worst = 0;
    for (int w = 0; w < 200; ++w) {
        TickRange r{g.range(0, (songBars - 4) * bar), 0};
        r.end = r.begin + 4 * bar;
        PitchRange p{48, 71};
        std::size_t examined = 0;
        for (const auto& t : s->tracks()) {
            std::vector<std::uint32_t> out;
            std::size_t ex = 0;
            t.query(r, p, out, &ex);
            examined += ex;
        }
        worst = std::max(worst, examined);
    }
    std::printf("queries: OK (1000 random windows match brute force; worst one-screen examined %zu of 100000)\n", worst);
    CHECK(worst * 10 < 100'000);
    return 0;
}

struct HitFixture {
    Composition c;
    StableId a = 0, b = 0, n1 = 0, n2 = 0, n3 = 0;
};

HitFixture hitFixture() {
    HitFixture f;
    Track& ta = addTrack(f.c, "A");
    ta.notes = {mk(f.c, 0, 480, 60), mk(f.c, 960, 480, 62, true)};
    Track& tb = addTrack(f.c, "B");
    tb.notes = {mk(f.c, 240, 480, 60)};
    f.a = f.c.tracks[0].id;
    f.b = f.c.tracks[1].id;
    f.n1 = f.c.tracks[0].notes[0].id;
    f.n3 = f.c.tracks[0].notes[1].id;
    f.n2 = f.c.tracks[1].notes[0].id;
    return f;
}

int checkHits() {
    HitFixture f = hitFixture();
    auto s = Scene::build(f.c);
    CHECK(s.ok());
    Viewport vp;
    vp.zoom = {1, 4};
    vp.rowHeight = 8;
    vp.scrollY = 400;  // pitch 60 row at y = 536 - 400 = 136
    LayerOrder o = LayerOrder::fromScene(s.value());
    CHECK(o.layers.size() == 2 && o.active == f.a);
    // Overlap at tick 320 (x = 80), pitch 60 (y = 140).
    HitResult h = hitTest(s.value(), o, vp, 80, 140);
    CHECK(h.hit() && h.top.noteId == f.n1 && h.top.trackId == f.a && h.top.part == HitPart::Body && h.top.editable);
    CHECK(h.candidates.size() == 1);
    o.active = f.b;
    h = hitTest(s.value(), o, vp, 80, 140);
    CHECK(h.top.noteId == f.n2);
    o.active = f.a;
    h = hitTest(s.value(), o, vp, 80, 140, HitPolicy::AllEditable);
    CHECK(h.candidates.size() == 2 && h.top.noteId == f.n1 && h.candidates[1].noteId == f.n2);
    o.active = 0;  // no active: front-most layer (B, last) first
    h = hitTest(s.value(), o, vp, 80, 140, HitPolicy::AllEditable);
    CHECK(h.candidates.size() == 2 && h.top.noteId == f.n2);
    CHECK(!hitTest(s.value(), o, vp, 80, 140).hit());  // ActiveTrackOnly with no active layer hits nothing
    o.active = f.a;
    // Resize handle: n1 spans x 0..119; handle = last 4 pixels.
    CHECK(hitTest(s.value(), o, vp, 116, 140).top.part == HitPart::ResizeEnd);
    CHECK(hitTest(s.value(), o, vp, 115, 140).top.part == HitPart::Body);
    CHECK(!hitTest(s.value(), o, vp, 120, 140).hit());  // n1 ends; B not active
    // Row height 8 draws 7 pixels: y 136..142 hits, 143 does not.
    CHECK(hitTest(s.value(), o, vp, 10, 142).hit());
    CHECK(!hitTest(s.value(), o, vp, 10, 143).hit());
    // Locked note: hit but not editable.
    h = hitTest(s.value(), o, vp, 250, 136 - 16);
    CHECK(h.hit() && h.top.noteId == f.n3 && !h.top.editable);
    // Hidden layers are never hit; non-editable layers are not candidates under AllEditable.
    LayerOrder hidden = o;
    hidden.layers[1].visible = false;
    h = hitTest(s.value(), hidden, vp, 80, 140, HitPolicy::AllEditable);
    CHECK(h.candidates.size() == 1 && h.top.noteId == f.n1);
    hidden.layers[0].visible = false;
    CHECK(!hitTest(s.value(), hidden, vp, 80, 140).hit());
    LayerOrder ro = o;
    ro.layers[1].editable = false;
    h = hitTest(s.value(), ro, vp, 80, 140, HitPolicy::AllEditable);
    CHECK(h.candidates.size() == 1);
    ro.active = f.b;  // active but not editable: reported, not editable
    h = hitTest(s.value(), ro, vp, 80, 140);
    CHECK(h.hit() && h.top.noteId == f.n2 && !h.top.editable);

    // FR-011: the legacy single-track view (editors.cpp: pxPerTick 0.1, noteH 8, topPitch 108, 4 px edge) is one
    // active visible layer with the others hidden; note identity and part agree at pixel centres away from the
    // legacy hit-only bottom pixel row.
    Composition lc;
    Track& lt = addTrack(lc, "legacy");
    for (int i = 0; i < 12; ++i) lt.notes.push_back(mk(lc, Tick(i) * 960, 480 + Tick(i) * 40, 60 + i));
    addTrack(lc, "other").notes = {mk(lc, 0, 4000, 61)};
    auto ls = Scene::build(lc);
    CHECK(ls.ok());
    LayerOrder lo = LayerOrder::fromScene(ls.value());
    lo.layers[1].visible = false;
    Viewport lv;
    lv.zoom = {1, 10};
    lv.rowHeight = 8;
    lv.scrollY = (127 - 108) * 8;
    int compared = 0;
    for (std::int64_t y = 0; y < 400; ++y) {
        if (y % 8 == 7) continue;
        for (std::int64_t x = 0; x < 1200; ++x) {
            const double cx = double(x) + 0.5, cy = double(y) + 0.5;
            StableId want = 0;
            bool edge = false;
            for (const auto& n : lc.tracks[0].notes) {
                double x0 = double(n.start) * 0.1, y0 = double(108 - n.pitch) * 8, w = double(n.duration) * 0.1;
                if (cx >= x0 && cx < x0 + w && cy >= y0 && cy < y0 + 8) { want = n.id; edge = cx > x0 + w - 4; break; }
            }
            HitResult lh = hitTest(ls.value(), lo, lv, x, y);
            CHECK(lh.top.noteId == want);
            if (want) CHECK((lh.top.part == HitPart::ResizeEnd) == edge);
            ++compared;
        }
    }
    std::printf("hits: OK (legacy single-track equivalence over %d pixels)\n", compared);
    return 0;
}

int checkDrawList() {
    HitFixture f = hitFixture();
    auto s = Scene::build(f.c);
    CHECK(s.ok());
    Viewport vp;
    vp.width = 640;
    vp.height = 300;
    vp.scrollY = 400;
    LayerOrder o = LayerOrder::fromScene(s.value());
    RenderTheme th = testTheme();
    TimeMap tm(480);
    DrawList d1 = buildDrawList(s.value(), o, vp, th, &tm, {f.n1});
    DrawList d2 = buildDrawList(s.value(), o, vp, th, &tm, {f.n1});
    CHECK(d1.digest() == d2.digest());
    CHECK(!d1.digest().empty());
    // Layer order non-decreasing; one batch per (layer, kind, style).
    std::set<std::tuple<int, int, std::uint32_t>> seen;
    int lastLayer = -1;
    for (const auto& b : d1.batches) {
        CHECK(int(b.layer) >= lastLayer);
        lastLayer = int(b.layer);
        CHECK(seen.insert({int(b.layer), int(b.kind), b.style}).second);
        CHECK(b.style < d1.styles.size());
    }
    CHECK(d1.batches.front().layer == DrawLayer::Background);
    CHECK(drawnNotes(d1, DrawLayer::Active, false) == std::vector<StableId>({f.n1, f.n3}));
    CHECK(drawnNotes(d1, DrawLayer::Ghost, false) == std::vector<StableId>({f.n2}));
    CHECK(drawnNotes(d1, DrawLayer::Selection, false) == std::vector<StableId>({f.n1}));
    // Hidden layers are not drawn.
    LayerOrder h = o;
    h.layers[1].visible = false;
    CHECK(drawnNotes(buildDrawList(s.value(), h, vp, th, &tm), DrawLayer::Ghost, true) == std::vector<StableId>({f.n1, f.n3}));
    // Recording backend is the oracle.
    RecordingBackend rec;
    execute(d1, rec);
    CHECK(rec.log() == d1.digest());
    CHECK(rec.commands() == d1.commandCount());

    // Empty song: background + grid only, nothing hit.
    Composition empty;
    auto es = Scene::build(empty);
    CHECK(es.ok());
    DrawList ed = buildDrawList(es.value(), LayerOrder::fromScene(es.value()), vp, th, &tm);
    CHECK(ed.noteRectCount() == 0);
    for (const auto& b : ed.batches) CHECK(b.layer == DrawLayer::Background || b.layer == DrawLayer::Grid);
    CHECK(!hitTest(es.value(), LayerOrder::fromScene(es.value()), vp, 10, 10).hit());

    // Culling equals brute force over the 100k song at several scroll positions; coordinates bounded.
    Composition c;
    Lcg g{7};
    for (int t = 0; t < 4; ++t) addTrack(c, "T");
    for (int i = 0; i < 20'000; ++i)
        c.tracks[std::size_t(i % 4)].notes.push_back(mk(c, g.range(0, 400 * 1920), g.range(10, 4000), int(g.range(0, 127))));
    c.tracks[0].notes.push_back(mk(c, 0, Tick(1) << 39, 64));  // one enormous note (long song)
    auto big = Scene::build(c);
    CHECK(big.ok());
    LayerOrder bo = LayerOrder::fromScene(big.value());
    for (int k = 0; k < 40; ++k) {
        Viewport v;
        v.width = 1000;
        v.height = 600;
        v.zoom = {std::int64_t(1 + k % 5), std::int64_t(1 + (k * 7) % 40)};
        v.rowHeight = 4 + k % 9;
        v.scrollX = g.range(-200, v.absX(400 * 1920));
        if (k == 39) v.scrollX = v.absX(Tick(1) << 38);
        v.scrollY = g.range(-100, 127 * v.rowHeight);
        DrawList dl = buildDrawList(big.value(), bo, v, th, &tm);
        CHECK(drawnNotes(dl, DrawLayer::Active, true) == bruteVisible(big.value(), bo, v));
        for (const auto& b : dl.batches) {
            for (const auto& r : b.rects) {
                CHECK(r.x >= -kClipGuardPx && r.y >= -kClipGuardPx && r.w > 0 && r.h > 0);
                CHECK(r.x + r.w <= v.width + kClipGuardPx && r.y + r.h <= v.height + kClipGuardPx);
            }
            for (const auto& l : b.lines) {
                CHECK(l.x1 >= -kClipGuardPx && l.x2 <= v.width + kClipGuardPx);
                CHECK(l.y1 >= -kClipGuardPx && l.y2 <= v.height + kClipGuardPx);
            }
        }
    }
    std::puts("drawlist: OK");
    return 0;
}

// MG-551 follow-up: Scene::rebuild(song, previous) equals Scene::build(song) in every observable (tracks, items, sorted
// order, interval-index answers, identity lookups, counts, skipped notes, end tick, errors) after random edits, and
// reuses exactly the tracks whose source did not change.
bool sameScene(const Scene& a, const Scene& b) {
    if (a.tracks().size() != b.tracks().size() || a.noteCount() != b.noteCount() || a.rejected() != b.rejected() ||
        a.endTick() != b.endTick())
        return false;
    for (std::size_t t = 0; t < a.tracks().size(); ++t) {
        const TrackItems& x = a.tracks()[t];
        const TrackItems& y = b.tracks()[t];
        if (x.trackId != y.trackId || x.trackLocked != y.trackLocked || x.channel != y.channel || x.role != y.role ||
            x.items != y.items || x.sourceOrder != y.sourceOrder || x.skipped != y.skipped || x.endTick != y.endTick)
            return false;
        for (Tick b0 : {Tick(0), Tick(1000), Tick(50000)}) {
            std::vector<std::uint32_t> qa, qb;
            x.query({b0, b0 + 7000}, {30, 90}, qa);
            y.query({b0, b0 + 7000}, {30, 90}, qb);
            if (qa != qb) return false;
        }
        for (const NoteItem& n : x.items) {
            const NoteItem* fa = a.findNote(n.noteId);
            const NoteItem* fb = b.findNote(n.noteId);
            if (!fa || !fb || !(*fa == *fb) || !(*fa == n)) return false;
        }
    }
    return true;
}

int checkRebuild() {
    Lcg g{551};
    Composition c;
    for (int t = 0; t < 6; ++t) {
        Track& tr = addTrack(c, "T" + std::to_string(t));
        tr.channel = t;
        for (int i = 0; i < 400; ++i) tr.notes.push_back(mk(c, g.range(0, 60000), g.range(1, 900), int(g.range(20, 100))));
    }
    c.tracks[1].notes.push_back(mk(c, 10, 0, 60));  // a skipped note
    auto first = Scene::build(c);
    CHECK(first.ok() && first->reusedTracks() == 0);
    Scene shown = std::move(first).take();
    for (int round = 0; round < 60; ++round) {
        Composition next = c;
        Track& tr = next.tracks[std::size_t(g.range(0, 5))];
        std::size_t touched = 1;
        if (round != 21) switch (round % 8) {
            case 0: tr.notes[std::size_t(g.range(0, 399))].start += g.range(1, 500); break;     // move
            case 1: tr.notes[std::size_t(g.range(0, 399))].pitch = int(g.range(0, 127)); break;  // transpose
            case 2: tr.notes[std::size_t(g.range(0, 399))].velocity = int(g.range(1, 127)); break;
            case 3: tr.notes[std::size_t(g.range(0, 399))].locked = !tr.notes[0].locked; break;
            case 4: tr.notes.push_back(mk(next, g.range(0, 60000), 120, 64)); break;           // add
            case 5: tr.notes.pop_back(); break;                                                  // delete
            case 6: tr.locked = !tr.locked; break;                                               // track lock
            case 7: tr.notes[0].duration = round % 16 == 7 ? 0 : 33; break;                      // becomes skipped / not
        }
        if (round == 13) {  // reorder notes only: same content, different song order -> rebuilt, same items
            std::reverse(tr.notes.begin(), tr.notes.end());
        }
        if (round == 21) {  // a change no scene field keeps (motif id) -> the track is reused
            tr.notes[3].motifId = "m1";
            touched = 0;
        }
        if (round == 33 || round == 34) {  // notes exchanged between two tracks: same counts, ids moved across tracks
            std::swap(next.tracks[0].notes[1], next.tracks[1].notes[2]);
            touched = 2;
        }
        if (round == 35) {  // two notes of one track exchange their ids (same id set, other positions)
            auto& v = next.tracks[2].notes;
            std::swap(v[4].id, v[9].id);
        }
        auto fresh = Scene::build(next);
        auto inc = Scene::rebuild(next, shown);
        CHECK(fresh.ok() && inc.ok());
        CHECK(sameScene(fresh.value(), inc.value()));
        const std::size_t edited = (round == 33 || round == 34) ? 3 : round == 35 ? 2 : 1;  // the switch edit + the extra edit
        if (touched) CHECK(inc->reusedTracks() >= next.tracks.size() - edited);  // only edited tracks are rebuilt
        else CHECK(inc->reusedTracks() == next.tracks.size());
        c = next;
        shown = std::move(inc).take();
    }
    // Errors stay the same: a duplicated note id across tracks (smallest id named), a duplicated track id, the bound.
    Composition dup = c;
    dup.tracks[4].notes.push_back(dup.tracks[2].notes[5]);
    dup.tracks[3].notes.push_back(dup.tracks[0].notes[1]);
    auto e1 = Scene::build(dup), e2 = Scene::rebuild(dup, shown);
    CHECK(!e1.ok() && !e2.ok() && e1.error().code == "pianoroll.duplicate_note_id" && e1.error().message == e2.error().message);
    const StableId smallest = std::min(dup.tracks[2].notes[5].id, dup.tracks[0].notes[1].id);
    CHECK(e1.error().message == "note id " + std::to_string(smallest) + " appears twice");
    Composition dupT = c;
    dupT.tracks.push_back(dupT.tracks[0]);
    auto e3 = Scene::rebuild(dupT, shown);
    CHECK(!e3.ok() && e3.error().code == "pianoroll.duplicate_track_id");
    auto e4 = Scene::rebuild(c, shown, 10);
    CHECK(!e4.ok() && e4.error().code == "pianoroll.too_many_notes");
    // A removed track and a new track id are handled (no stale track survives).
    Composition fewer = c;
    fewer.tracks.erase(fewer.tracks.begin() + 2);
    Track extra;
    extra.id = fewer.allocateId();
    extra.notes.push_back(mk(fewer, 0, 10, 60));
    fewer.tracks.push_back(extra);
    auto f1 = Scene::build(fewer), f2 = Scene::rebuild(fewer, shown);
    CHECK(f1.ok() && f2.ok() && sameScene(f1.value(), f2.value()) && f2->reusedTracks() == fewer.tracks.size() - 1);
    CHECK(f2->findNote(c.tracks[2].notes[0].id) == nullptr && f2->track(c.tracks[2].id) == nullptr);
    // Note id 0 (never written by the editor) is still found and still reported once repeated.
    Composition zero;
    Track& z = addTrack(zero, "Z");
    Note n0 = mk(zero, 0, 10, 60);
    n0.id = 0;
    z.notes.push_back(n0);
    auto zs = Scene::build(zero);
    CHECK(zs.ok() && zs->findNote(0) && zs->findNote(0)->pitch == 60);
    z.notes.push_back(n0);
    CHECK(!Scene::build(zero).ok());
    std::puts("rebuild: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_scene_check) {
    if (checkBuild() || checkQueries() || checkHits() || checkDrawList() || checkRebuild()) return 1;
    std::puts("pianoroll_scene_check: OK");
    return 0;
}
