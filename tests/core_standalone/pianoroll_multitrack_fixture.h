#pragma once
// MG-411 shared multi-track fixture (Qt-free): used by core.pianoroll_multitrack (scene fixture) and by
// test_layered_roll_raster (pixel fixture) so both check the same song, layers, view and theme.
// Four tracks: A, B (active), C context; D hidden. Notes overlap across tracks at pitches 60, 62 and 64.
#include <cstdint>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"

namespace mg::roll::mtfx {

struct MultiTrack {
    Composition song;
    StableId a = 0, b = 0, c = 0, d = 0;
};

inline Note fxNote(Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

inline Track& fxTrack(Composition& c, const std::string& name) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    c.tracks.push_back(t);
    return c.tracks.back();
}

inline MultiTrack multiTrack() {
    MultiTrack f;
    Composition& c = f.song;
    {
        Track& t = fxTrack(c, "A");
        f.a = t.id;
        t.notes = {fxNote(c, 0, 480, 60), fxNote(c, 960, 480, 60), fxNote(c, 0, 1920, 62), fxNote(c, 1440, 480, 66)};
    }
    {
        Track& t = fxTrack(c, "B");
        f.b = t.id;
        t.notes = {fxNote(c, 240, 480, 60), fxNote(c, 0, 960, 64), fxNote(c, 1200, 600, 62)};
    }
    {
        Track& t = fxTrack(c, "C");
        f.c = t.id;
        t.notes = {fxNote(c, 360, 240, 60), fxNote(c, 480, 480, 62), fxNote(c, 720, 960, 64), fxNote(c, 2400, 480, 70)};
    }
    {
        Track& t = fxTrack(c, "D");
        f.d = t.id;
        t.notes = {fxNote(c, 0, 1920, 60), fxNote(c, 600, 300, 66)};
    }
    return f;
}

// Layer order back to front A, B, C, D; D hidden; B active.
inline LayerOrder multiTrackOrder(const MultiTrack& f) {
    LayerOrder o;
    o.layers = {{f.a, true, true}, {f.b, true, true}, {f.c, true, true}, {f.d, false, true}};
    o.active = f.b;
    return o;
}

// 1 px per 8 ticks, 8 px rows, pitches 72 (top) .. 58 visible; note at tick 2400 starts at x = 300.
inline Viewport multiTrackView() {
    Viewport vp;
    vp.width = 320;
    vp.height = 120;
    vp.rowHeight = 8;
    vp.zoom = {1, 8};
    vp.scrollY = (127 - 72) * 8;
    return vp;
}

// Fixture colours only (product colours come from the MG-312 tokens, MG-410).
inline RenderTheme multiTrackTheme(const MultiTrack& f) {
    RenderTheme th;
    th.trackColor = [f](StableId id) {
        if (id == f.a) return Rgba{200, 40, 40, 255};
        if (id == f.b) return Rgba{30, 110, 220, 255};
        if (id == f.c) return Rgba{40, 160, 60, 255};
        return Rgba{120, 60, 160, 255};
    };
    return th;
}

}  // namespace mg::roll::mtfx
