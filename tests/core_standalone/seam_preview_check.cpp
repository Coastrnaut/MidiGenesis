// MG-3021 core.seam_edit_preview: the four takes of one seam (untouched, tension, texture, combined) on a planted
// four-track song, each changing only its own dimension inside the window, all with the same audition window; the
// checker accepts the real preview and refuses five planted faults; refusals; byte-identical reruns. With a folder
// argument it also writes the planted song there (seam.mgproj, plus one-section.mgproj) for tests/cli/seam_preview.cmake.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/arrange/seam_preview.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"

using namespace mg;
using namespace mg::arrange;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

Note note(Composition& c, Tick start, Tick dur, int pitch, int vel) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

Track& track(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = channel * 8;
    c.tracks.push_back(t);
    return c.tracks.back();
}

// 4/4 at 480 ppq: verse bars 0-3, chorus bars 4-5; the seam is at bar 4 (tick 7680), the window bar 3 [5760, 7680).
Composition planted() {
    Composition c;
    c.title = "seam";
    Section verse, chorus;
    verse.label = "verse";
    verse.startBar = 0;
    verse.bars = 4;
    chorus.label = "chorus";
    chorus.startBar = 4;
    chorus.bars = 2;
    c.sections = {verse, chorus};
    ChordEvent g;
    g.start = 7680;
    g.duration = 1920;
    g.symbol = "G";
    g.root = 7;
    g.pitchClasses = {7, 11, 2};
    c.chords = {g};
    Track& lead = track(c, "Lead", TrackRole::Lead, 0);
    lead.notes = {note(c, 0, 480, 60, 80), note(c, 5760, 480, 64, 80), note(c, 6720, 480, 67, 80), note(c, 7680, 960, 67, 90)};
    Track& bass = track(c, "Bass", TrackRole::Bass, 1);
    bass.notes = {note(c, 0, 1920, 43, 90), note(c, 5760, 1920, 43, 90), note(c, 7680, 1920, 43, 90)};
    Track& pad = track(c, "Pad", TrackRole::Pad, 2);
    pad.locked = true;
    pad.notes = {note(c, 5760, 1920, 60, 70)};
    Track& drums = track(c, "Drums", TrackRole::Drums, 9);
    drums.notes = {note(c, 5760, 240, 36, 100), note(c, 6720, 240, 36, 96), note(c, 7200, 240, 42, 64), note(c, 7680, 240, 36, 100)};
    return c;
}

const TrackChange& changeOf(const Take& t, const std::string& name) {
    for (const auto& c : t.tracks)
        if (c.name == name) return c;
    return t.totals;
}

const Note& noteAt(const Composition& c, std::size_t track, Tick start) {
    for (const auto& n : c.tracks[track].notes)
        if (n.start == start) return n;
    return c.tracks[track].notes.front();
}

}  // namespace

MG_TEST_MAIN_ARGS(seam_preview_check, int argc, char** argv) {
    const Composition song = planted();
    auto p = seamEditPreview(song, {});
    CHECK(p.ok());
    const SeamPreview& v = p.value();
    CHECK(v.takes.size() == 4 && v.seamTick == 7680 && v.windowStart == 5760);
    CHECK(v.fromSection == "verse" && v.toSection == "chorus" && v.arrivalRoot == 7);
    CHECK(v.auditionStart == 3840 && v.auditionEnd == 9600);
    for (const auto& t : v.takes) CHECK(t.auditionStart == v.auditionStart && t.auditionEnd == v.auditionEnd);
    CHECK(checkSeamPreview(song, v).empty());

    // Untouched: the song itself.
    CHECK(toJson(v.takes[0].song).dump() == toJson(song).dump());
    // Tension: the lead's G (67) goes to F# (66) held to the seam; the bass G (43) to F# (42); the locked pad and the
    // drums stay; no velocity, onset, added or removed note.
    const Take& tension = v.takes[1];
    CHECK(noteAt(tension.song, 0, 6720).pitch == 66 && noteAt(tension.song, 0, 6720).duration == 960);
    CHECK(noteAt(tension.song, 1, 5760).pitch == 42 && noteAt(tension.song, 1, 5760).duration == 1920);
    CHECK(tension.totals.pitch == 2 && tension.totals.length == 1 && tension.totals.velocity == 0 && tension.totals.onset == 0);
    CHECK(tension.totals.added == 0 && tension.totals.removed == 0);
    CHECK(changeOf(tension, "Lead").approachPitch == 66 && changeOf(tension, "Bass").approachPitch == 42);
    CHECK(changeOf(tension, "Pad").locked && changeOf(tension, "Pad").pitch == 0 && changeOf(tension, "Drums").approachPitch == -1);
    // Texture: velocities rise toward the seam (80 at the window start stays 80; 80 at 6720 -> 90); the drums get one
    // snare on the free eighth 7440 (7200 is taken); no pitch, onset or length change.
    const Take& texture = v.takes[2];
    CHECK(noteAt(texture.song, 0, 5760).velocity == 80 && noteAt(texture.song, 0, 6720).velocity == 90);
    CHECK(noteAt(texture.song, 3, 6720).velocity == 108 && noteAt(texture.song, 3, 7200).velocity == 76);
    CHECK(noteAt(texture.song, 3, 7440).pitch == kSeamFillPitch && noteAt(texture.song, 3, 7440).velocity == kSeamFillVelocity);
    CHECK(texture.totals.pitch == 0 && texture.totals.length == 0 && texture.totals.onset == 0 && texture.totals.removed == 0);
    CHECK(texture.totals.added == 1 && texture.totals.velocity == 3);
    CHECK(changeOf(texture, "Pad").velocity == 0);
    // Combined: both.
    const Take& combined = v.takes[3];
    CHECK(combined.totals.pitch == 2 && combined.totals.velocity == 3 && combined.totals.added == 1);
    CHECK(noteAt(combined.song, 0, 6720).pitch == 66 && noteAt(combined.song, 0, 6720).velocity == 90);
    // Audition copy: only notes sounding in [3840, 9600), cut to it.
    const Composition a = auditionCopy(combined.song, v.auditionStart, v.auditionEnd);
    CHECK(a.tracks[0].notes.size() == 3 && a.tracks[1].notes.size() == 2 && a.tracks[1].notes[1].duration == 1920);
    // Report.
    const Json j = seamPreviewToJson(v);
    CHECK(j["schema"].asString() == kSeamPreviewSchema && j["takes"].size() == 4);
    CHECK(j["takes"].asArray()[0]["change"].asString() == "no change" && j["takes"].asArray()[1]["change"].asString() == "changed");
    CHECK(j["audition"]["start_tick"].asInt() == 3840 && j["takes"].asArray()[1]["tracks"].asArray()[0]["approach_pitch"].asInt() == 66);

    // Planted faults: each refused with its rule.
    {
        SeamPreview f = v;
        f.takes[1].song.tracks[0].notes[2].velocity = 81;
        CHECK(checkSeamPreview(song, f) == "take tension: tension_dimension");
    }
    {
        SeamPreview f = v;
        f.takes[2].song.tracks[0].notes[1].pitch = 65;
        CHECK(checkSeamPreview(song, f) == "take texture: texture_dimension");
    }
    {
        SeamPreview f = v;
        f.takes[2].auditionEnd += 1;
        CHECK(checkSeamPreview(song, f) == "take texture: audition_window");
    }
    {
        SeamPreview f = v;
        auto& drums = f.takes[3].song.tracks[3].notes;
        for (auto it = drums.begin(); it != drums.end(); ++it)
            if (it->start == 7440) {
                drums.erase(it);
                break;
            }
        CHECK(checkSeamPreview(song, f) == "take combined: combined");
    }
    {
        SeamPreview f = v;
        f.takes[0].song.tracks[1].notes[0].velocity = 91;
        CHECK(checkSeamPreview(song, f) == "take untouched: untouched");
    }
    {
        SeamPreview f = v;  // a note outside the window changed
        f.takes[2].song.tracks[0].notes[0].velocity = 99;
        CHECK(checkSeamPreview(song, f) == "take texture: outside_window");
    }
    {
        SeamPreview f = v;  // the locked pad changed
        f.takes[1].song.tracks[2].notes[0].pitch = 61;
        CHECK(checkSeamPreview(song, f) == "take tension: locks");
    }

    // A notes region lock over the window holds the lead in every take.
    {
        Composition held = song;
        RegionLock l;
        l.id = "rl1";
        l.start = 5760;
        l.end = 7680;
        l.tracks = {held.tracks[0].id};
        l.kinds = kRegionNotes;
        l.reason = "approved melody";
        CHECK(setRegionLocks(held, {l}).ok());
        auto h = seamEditPreview(held, {});
        CHECK(h.ok() && checkSeamPreview(held, h.value()).empty());
        CHECK(changeOf(h.value().takes[3], "Lead").locked && changeOf(h.value().takes[3], "Lead").pitch == 0);
        CHECK(changeOf(h.value().takes[3], "Lead").velocity == 0 && changeOf(h.value().takes[3], "Bass").pitch == 1);
    }
    // Refusals.
    {
        Composition one = song;
        one.sections.pop_back();
        CHECK(seamEditPreview(one, {}).error().code == "seam.no_seam");
        CHECK(seamEditPreview(song, {2, 1}).error().code == "seam.range");
        CHECK(seamEditPreview(song, {0, 1}).error().code == "seam.range");
        CHECK(seamEditPreview(song, {1, 5}).error().code == "seam.window");
        Composition locked = song;
        locked.sections[0].locked = true;
        CHECK(seamEditPreview(locked, {}).error().code == "seam.locked");
        auto two = seamEditPreview(song, {1, 2});
        CHECK(two.ok() && two.value().windowStart == 3840 && two.value().auditionStart == 1920 && checkSeamPreview(song, two.value()).empty());
    }
    // The same song and seam give the same bytes.
    {
        auto again = seamEditPreview(song, {});
        CHECK(again.ok() && seamPreviewToJson(again.value()).dump() == j.dump());
        for (std::size_t i = 0; i < 4; ++i) CHECK(toJson(again.value().takes[i].song).dump() == toJson(v.takes[i].song).dump());
    }

    if (argc > 1) {
        const std::string dir = argv[1];
        CHECK(saveProject(dir + "/seam.mgproj", song).ok());
        Composition one = song;
        one.sections.pop_back();
        CHECK(saveProject(dir + "/one-section.mgproj", one).ok());
    }
    std::printf("seam_preview_check: OK\n");
    return 0;
}
