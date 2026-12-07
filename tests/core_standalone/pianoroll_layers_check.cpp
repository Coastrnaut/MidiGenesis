// Qt-free track layer model check (MG-409): links only mg_core and runs in every preset incl. core-only.
// Random operations never change the song (byte-identical JSON) and keep invariants; failed operations leave the
// model unchanged; settings survive rename, song reorder and reopen (real project save/load plus the layer document);
// visibility is independent of mute/solo/lock; refusals carry typed errors; the render order drives MG-407.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/layers.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

Composition song(int tracks) {
    Composition c;
    c.title = "Layer fixture";
    for (int i = 0; i < tracks; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = "Track " + std::to_string(i);
        t.channel = i % 16;
        Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 480;
        n.pitch = 48 + i * 2;
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    if (tracks > 3) {
        c.tracks[1].muted = true;
        c.tracks[2].solo = true;
        c.tracks[3].locked = true;
    }
    return c;
}

bool invariants(const TrackLayerModel& m, const Composition& c) {
    std::set<StableId> ids;
    for (const auto& l : m.layers()) {
        if (!ids.insert(l.trackId).second) return false;
        if (l.color && !isHexColor(*l.color)) return false;
    }
    std::set<StableId> songIds;
    for (const auto& t : c.tracks) songIds.insert(t.id);
    if (ids != songIds) return false;
    if (m.active() != 0) {
        const TrackLayer* a = m.find(m.active());
        if (!a || !a->visible) return false;
    }
    return true;
}

int checkRandomOps() {
    Composition c = song(6);
    const std::string before = toJson(c).dump();
    auto mr = TrackLayerModel::fromSong(c);
    CHECK(mr.ok());
    TrackLayerModel m = mr.value();
    CHECK(m.layers().size() == 6 && m.active() == c.tracks[0].id);
    for (const auto& l : m.layers()) CHECK(l.visible && l.editable && !l.color);  // muted/solo/locked tracks too
    Lcg g{409};
    int failures = 0;
    const char* colors[] = {"#0055BB", "#ee5511", "red", "#12345", "#GGGGGG", "#ABCDEF"};
    for (int i = 0; i < 1000; ++i) {
        const StableId id = (g.next() % 8 == 0) ? StableId(9999) : c.tracks[std::size_t(g.range(0, 5))].id;
        const TrackLayerModel snapshot = m;
        Status st = okStatus();
        switch (g.range(0, 5)) {
            case 0: st = m.setVisible(id, g.next() % 2 == 0); break;
            case 1: st = m.setEditable(id, g.next() % 2 == 0); break;
            case 2: st = m.setActive(g.next() % 10 == 0 ? 0 : id); break;
            case 3: st = m.move(id, std::size_t(g.range(0, 9))); break;
            case 4: {
                const auto k = g.range(0, 6);
                st = m.setColor(id, k == 6 ? std::nullopt : std::optional<std::string>(colors[k]));
                break;
            }
            default: st = m.reconcile(c); break;
        }
        if (!st.ok()) {
            ++failures;
            CHECK(m == snapshot);  // failed operations change nothing
        }
        CHECK(invariants(m, c));
        CHECK(toJson(c).dump() == before);  // the song is never touched
    }
    CHECK(failures > 50);
    std::printf("random ops: OK (1000 operations, %d refused unchanged, song byte-identical)\n", failures);
    return 0;
}

int checkActiveRules() {
    Composition c = song(4);
    auto m = TrackLayerModel::fromSong(c).value();
    const StableId a = c.tracks[0].id, b = c.tracks[1].id, cc = c.tracks[2].id, d = c.tracks[3].id;
    CHECK(m.setActive(b).ok() && m.active() == b);
    CHECK(m.setVisible(b, false).ok() && m.active() == cc);  // next visible editable after
    CHECK(m.setEditable(d, false).ok());
    CHECK(m.setVisible(cc, false).ok() && m.active() == a);  // d not editable -> wraps to a
    CHECK(m.setVisible(a, false).ok() && m.active() == 0);   // only d visible, not editable
    Status st = m.setActive(a);
    CHECK(!st.ok() && st.error().code == "pianoroll.layer_hidden");
    st = m.setActive(4242);
    CHECK(!st.ok() && st.error().code == "pianoroll.unknown_track");
    CHECK(m.setActive(d).ok() && m.active() == d);  // visible but not editable may be active
    CHECK(m.setActive(0).ok() && m.active() == 0);
    // Move keeps the relative order of the others; index clamps.
    auto mv = TrackLayerModel::fromSong(c).value();
    CHECK(mv.move(d, 0).ok());
    CHECK(mv.layers()[0].trackId == d && mv.layers()[1].trackId == a && mv.layers()[2].trackId == b && mv.layers()[3].trackId == cc);
    CHECK(mv.move(d, 99).ok() && mv.layers()[3].trackId == d && mv.layers()[0].trackId == a);
    st = mv.setColor(a, std::string("blue"));
    CHECK(!st.ok() && st.error().code == "pianoroll.color_malformed");
    CHECK(mv.setColor(a, std::string("#0055bb")).ok() && mv.find(a)->color == std::string("#0055bb"));
    CHECK(mv.setColor(a, std::nullopt).ok() && !mv.find(a)->color);
    // Empty song.
    Composition empty;
    auto em = TrackLayerModel::fromSong(empty).value();
    CHECK(em.layers().empty() && em.active() == 0 && em.renderOrder().layers.empty());
    // Duplicate track IDs are refused and leave the model unchanged.
    Composition dup = c;
    dup.tracks.push_back(dup.tracks[0]);
    auto before = m;
    st = m.reconcile(dup);
    CHECK(!st.ok() && st.error().code == "pianoroll.duplicate_track_id" && m == before);
    CHECK(!TrackLayerModel::fromSong(dup).ok());
    std::puts("active rules: OK");
    return 0;
}

int checkVisibilityNotMute() {
    Composition c = song(4);
    auto m = TrackLayerModel::fromSong(c).value();
    // Muted (1), solo (2) and locked (3) tracks start visible.
    for (int i = 1; i <= 3; ++i) CHECK(m.find(c.tracks[std::size_t(i)].id)->visible);
    for (const auto& t : c.tracks) CHECK(m.setVisible(t.id, false).ok());
    CHECK(c.tracks[0].muted == false && c.tracks[1].muted == true && c.tracks[2].solo == true && c.tracks[3].locked == true);
    // Muting/unmuting in the song never changes visibility on reconcile.
    for (const auto& t : c.tracks) CHECK(m.setVisible(t.id, true).ok());
    for (auto& t : c.tracks) t.muted = !t.muted;
    CHECK(m.reconcile(c).ok());
    for (const auto& t : c.tracks) CHECK(m.find(t.id)->visible);
    // A locked track may be active; its notes are hit but not editable (MG-407).
    CHECK(m.setActive(c.tracks[3].id).ok());
    auto scene = Scene::build(c).value();
    Viewport vp;
    vp.scrollY = (127 - 54) * 8 - 100;  // track 3's note: pitch 54 at y = 100
    const HitResult h = hitTest(scene, m.renderOrder(), vp, vp.xOfTick(360) + 2, 102);
    CHECK(h.hit() && h.top.trackId == c.tracks[3].id && !h.top.editable);
    std::puts("visibility vs mute: OK (hiding keeps mute/solo/lock; muted tracks stay visible)");
    return 0;
}

int checkReopen() {
    Composition c = song(8);
    auto m = TrackLayerModel::fromSong(c).value();
    CHECK(m.setVisible(c.tracks[2].id, false).ok());
    CHECK(m.setEditable(c.tracks[5].id, false).ok());
    CHECK(m.move(c.tracks[7].id, 0).ok());
    CHECK(m.setColor(c.tracks[4].id, std::string("#773344")).ok());
    CHECK(m.setActive(c.tracks[6].id).ok());
    const TrackLayerModel configured = m;
    // Rename every track and reverse the song's track order.
    for (auto& t : c.tracks) t.name = "Renamed " + t.name;
    std::reverse(c.tracks.begin(), c.tracks.end());
    CHECK(m.reconcile(c).ok() && m == configured);
    // Save and reopen song and layer document.
    const auto dir = std::filesystem::temp_directory_path() / ("mg_layers_check_" + std::to_string(std::uint64_t(&c) & 0xffffff));
    const mgtest::TempGuard tempGuard(dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::filesystem::create_directories(dir);
    const std::string proj = pathToUtf8(dir / "song.mgproj"), doc = pathToUtf8(dir / "layers.json");
    CHECK(saveProject(proj, c).ok());
    CHECK(writeTextAtomic(doc, m.toJson().dump(2), false).ok());
    auto loadedSong = loadProject(proj);
    CHECK(loadedSong.ok());
    auto text = readText(doc);
    CHECK(text.ok());
    auto parsed = Json::parse(text.value());
    CHECK(parsed.ok());
    auto reopened = TrackLayerModel::fromJson(parsed.value());
    CHECK(reopened.ok());
    TrackLayerModel r = reopened.value();
    CHECK(r.reconcile(loadedSong.value()).ok());
    CHECK(r == configured);
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    // A track added to the song appends visible+editable; a removed track is dropped.
    Composition c2 = loadedSong.value();
    Track extra;
    extra.id = c2.allocateId();
    c2.tracks.insert(c2.tracks.begin(), extra);
    const StableId removed = c2.tracks.back().id;
    c2.tracks.pop_back();
    CHECK(r.reconcile(c2).ok());
    CHECK(r.layers().back().trackId == extra.id && r.layers().back().visible && r.layers().back().editable);
    CHECK(r.find(removed) == nullptr && r.layers().size() == 8);
    // The document carries IDs, flags and colours only (no names).
    CHECK(configured.toJson().dump().find("Track") == std::string::npos);
    std::puts("reopen: OK (rename, song reorder, project save/load and layer document keep every setting)");
    return 0;
}

int checkDocumentErrors() {
    Composition c = song(3);
    auto m = TrackLayerModel::fromSong(c).value();
    const Json good = m.toJson();
    CHECK(TrackLayerModel::fromJson(good).ok() && TrackLayerModel::fromJson(good).value() == m);
    auto mutate = [&](auto fn) { Json j = Json::parse(good.dump()).value(); fn(j); return TrackLayerModel::fromJson(j); };
    auto expect = [](const Result<TrackLayerModel>& r, const char* code) { return !r.ok() && r.error().code == code; };
    CHECK(expect(mutate([](Json& j) { j["version"] = Json(2); }), "pianoroll.layers_version"));
    CHECK(expect(mutate([](Json& j) { j["version"] = Json(0); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["kind"] = Json("other"); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"] = Json("x"); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"].mutArray().push_back(j["layers"].asArray()[0]); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"].mutArray()[0]["track"] = Json(0); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"].mutArray()[0]["visible"] = Json("yes"); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"].mutArray()[0]["color"] = Json("#12"); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["active"] = Json(std::int64_t(777)); }), "pianoroll.layers_malformed"));
    CHECK(expect(mutate([](Json& j) { j["layers"].mutArray()[0]["visible"] = Json(false); }), "pianoroll.layers_malformed"));  // active hidden
    CHECK(expect(mutate([](Json& j) {
              JsonArray big;
              for (std::int64_t i = 1; i <= std::int64_t(TrackLayerModel::kMaxLayers) + 1; ++i) {
                  Json l = Json::object();
                  l["track"] = Json(i);
                  l["visible"] = Json(true);
                  l["editable"] = Json(true);
                  big.push_back(l);
              }
              j["layers"] = Json(big);
              j["active"] = Json(0);
          }), "pianoroll.layers_malformed"));
    CHECK(TrackLayerModel::fromJson(mutate([](Json& j) { j["future"] = Json("ignored"); }).value().toJson()).ok());
    CHECK(expect(TrackLayerModel::fromJson(Json("not an object")), "pianoroll.layers_malformed"));
    std::puts("document errors: OK (12 refusals with typed errors; unknown fields ignored)");
    return 0;
}

int checkRenderIntegration() {
    Composition c = song(3);
    for (auto& t : c.tracks) {  // all three notes overlap at tick 0, pitch 60
        t.notes[0].start = 0;
        t.notes[0].pitch = 60;
    }
    auto scene = Scene::build(c).value();
    auto m = TrackLayerModel::fromSong(c).value();
    CHECK(m.setVisible(c.tracks[1].id, false).ok());
    CHECK(m.setEditable(c.tracks[2].id, false).ok());
    const LayerOrder o = m.renderOrder();
    CHECK(o.active == m.active() && o.layers.size() == 3 && o.layers[1].trackId == c.tracks[1].id && !o.layers[1].visible);
    Viewport vp;
    vp.scrollY = (127 - 60) * 8 - 100;
    RenderTheme th;
    th.trackColor = [](StableId) { return Rgba{10, 20, 30, 255}; };
    const DrawList dl = buildDrawList(scene, o, vp, th);
    std::set<StableId> drawn;
    for (const auto& b : dl.batches)
        for (const auto& r : b.rects) if (r.noteId) drawn.insert(r.noteId);
    CHECK(drawn.count(c.tracks[1].notes[0].id) == 0 && drawn.count(c.tracks[0].notes[0].id) == 1 && drawn.count(c.tracks[2].notes[0].id) == 1);
    const HitResult h = hitTest(scene, o, vp, 10, 102, HitPolicy::AllEditable);
    CHECK(h.candidates.size() == 1 && h.top.trackId == c.tracks[0].id);
    std::puts("render integration: OK (hidden not drawn; non-editable not hit under AllEditable)");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_layers_check) {
    if (checkRandomOps() || checkActiveRules() || checkVisibilityNotMute() || checkReopen() || checkDocumentErrors() ||
        checkRenderIntegration())
        return 1;
    std::puts("pianoroll_layers_check: OK");
    return 0;
}
