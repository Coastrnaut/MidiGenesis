// Qt-free MG-500 A/B playback plan check (mg_core only; every preset including core-only). The candidate's channel,
// program, mute, solo, tick-0 volume and pan are replaced by the original's for every shared track (each replacement
// reported), a track only in the candidate keeps its own settings and is reported, the same preview mix (trim, preview
// mute) reaches both copies, the inputs are never modified, content keys name side, material and mix; a switch keeps
// the same tick through each side's own tempo map, clamps to the other side's end and resumes only when playing.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/export/ab_audition.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

Track track(StableId id, const char* name, int channel, int program, int firstPitch, int notes) {
    Track t;
    t.id = id;
    t.name = name;
    t.channel = channel;
    t.program = program;
    for (int i = 0; i < notes; ++i) {
        Note n;
        n.id = id * 100 + StableId(i);
        n.start = Tick(i) * 480;
        n.duration = 480;
        n.pitch = firstPitch + i % 5;
        n.velocity = 80;
        t.notes.push_back(n);
    }
    return t;
}

Composition original() {
    Composition c;
    c.title = "AB";
    Track bass = track(1, "Bass", 1, 33, 40, 16);
    bass.controls = {ControlEvent{0, ControlType::ControlChange, kCcVolume, 100}, ControlEvent{0, ControlType::ControlChange, kCcPan, 40}};
    c.tracks = {bass, track(2, "Lead", 0, 80, 72, 16)};
    return c;
}

}  // namespace

MG_TEST_MAIN(ab_audition_check) {
    const Composition a0 = original();
    Composition cand = a0;
    cand.tracks[0].program = 34;                                                      // instrument change in the candidate
    cand.tracks[0].controls = {ControlEvent{0, ControlType::ControlChange, kCcVolume, 90}};  // other volume, no pan
    cand.tracks[1].muted = true;                                                      // muted lead
    cand.tracks[1].channel = 2;
    for (auto& n : cand.tracks[1].notes) n.pitch += 12;                               // the musical change
    cand.tracks.push_back(track(3, "Pad", 3, 89, 60, 4));                             // only in the candidate
    const Composition candCopy = cand;

    PreviewMix mix;
    mix.strips[1] = PreviewStrip{-6.0, false};
    mix.strips[3] = PreviewStrip{0.0, true};
    const AbPair p = prepareAbPair(a0, cand, mix, "tokA", "candB");
    // Inputs untouched.
    CHECK(cand.tracks == candCopy.tracks && a0.tracks == original().tracks);
    // Shared tracks now carry A's settings; notes are still B's.
    CHECK(p.b.tracks[0].program == 33 && p.b.tracks[0].channel == 1);
    CHECK(midiVolumeOf(p.b.tracks[0]) == 100 && midiPanOf(p.b.tracks[0]) == 40);
    CHECK(!p.b.tracks[1].muted && p.b.tracks[1].channel == 0 && p.b.tracks[1].program == 80);
    CHECK(p.b.tracks[1].notes.front().pitch == 84 && p.a.tracks[1].notes.front().pitch == 72);
    // Every replacement is reported once; the extra track is reported and keeps its settings (then preview-muted by the mix).
    CHECK(p.aligned.size() == 5);  // Bass program, volume, pan; Lead channel, mute
    bool program = false, volume = false, pan = false, channel = false, mute = false;
    for (const auto& l : p.aligned) {
        program |= l == "Bass: program 34 -> 33 (A's)";
        volume |= l == "Bass: volume 90 -> 100 (A's)";
        pan |= l == "Bass: pan none -> 40 (A's)";
        channel |= l == "Lead: channel 2 -> 0 (A's)";
        mute |= l == "Lead: mute on -> off (A's)";
    }
    CHECK(program && volume && pan && channel && mute);
    CHECK(p.onlyInB.size() == 1 && p.onlyInB[0].find("Pad") != std::string::npos);
    CHECK(p.b.tracks[2].program == 89 && p.b.tracks[2].muted);  // its own program; preview mute from the shared mix
    // The same mix on both sides: identical trimmed velocities on the shared Bass (same notes).
    CHECK(p.a.tracks[0].notes == p.b.tracks[0].notes);
    CHECK(p.a.tracks[0].notes.front().velocity < 80);
    CHECK(p.a.tracks == applyPreviewMix(a0, mix).tracks);
    // Keys: side, material and mix; deterministic.
    CHECK(p.keyA == "ab|A|tokA|" + mix.key() && p.keyB == "ab|B|candB|" + mix.key() && p.keyA != p.keyB);
    CHECK(prepareAbPair(a0, cand, mix, "tokA", "candB").keyB == p.keyB);
    CHECK(prepareAbPair(a0, cand, PreviewMix{}, "tokA", "candB").keyB != p.keyB);
    CHECK(prepareAbPair(a0, cand, mix, "tokA", "candC").keyB != p.keyB);
    // Identical pair: nothing aligned, both copies equal.
    const AbPair same = prepareAbPair(a0, a0, PreviewMix{}, "x", "y");
    CHECK(same.aligned.empty() && same.onlyInB.empty() && same.a.tracks == same.b.tracks);

    // Switching: same tick through each tempo map.
    Composition slow = p.b;
    slow.timeMap = TimeMap(480);
    slow.timeMap.setTempo(0, 60.0);  // half the speed of A (120 BPM default)
    const AbSwitch s1 = planAbSwitch(p.a, slow, 2.0, true, AbSide::B);  // 2 s at 120 BPM = tick 1920 = bar 2
    CHECK(std::abs(s1.toSeconds - 4.0) < 1e-9 && s1.resume);
    CHECK(s1.text == "Switched to B at bar 2 beat 1 (playing)");
    const AbSwitch s2 = planAbSwitch(slow, p.a, 4.0, false, AbSide::A);
    CHECK(std::abs(s2.toSeconds - 2.0) < 1e-9 && !s2.resume && s2.text.find("(paused)") != std::string::npos);
    const AbSwitch s3 = planAbSwitch(p.a, p.b, 1000.0, true, AbSide::B);  // beyond the end: clamped to B's end
    CHECK(std::abs(s3.toSeconds - p.b.timeMap.tickToSeconds(16 * 480)) < 1e-9);
    const AbSwitch s4 = planAbSwitch(p.a, p.b, -3.0, false, AbSide::B);
    CHECK(s4.toSeconds == 0.0);
    std::printf("ab_audition_check: %zu settings aligned, keys %s / %s\n", p.aligned.size(), p.keyA.c_str(), p.keyB.c_str());
    std::printf("ab_audition_check: OK\n");
    return 0;
}
