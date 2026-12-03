// Qt-free external MIDI output schedule and safe reset check (MG-523): links only mg_core, runs in every preset.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>

#include "midigenesis/midi/live.h"
#include "midigenesis/midi/output_schedule.h"

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::midi;

static_assert(output::kResetControllersPerChannel == 4, "sustain off, All Sound Off, Reset All Controllers, All Notes Off");

MG_TEST_MAIN(midi_output_core_check) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.channel = 0;
    a.program = 5;
    a.notes.push_back({c.allocateId(), 0, 480, 60, 100});
    a.notes.push_back({c.allocateId(), 480, 480, 60, 90});  // same pitch back to back
    c.tracks.push_back(a);
    Track muted = a;
    muted.id = c.allocateId();
    muted.channel = 1;
    muted.muted = true;
    for (auto& n : muted.notes) n.id = c.allocateId();
    c.tracks.push_back(muted);
    Track b;
    b.id = c.allocateId();
    b.channel = 2;
    b.program = 40;
    b.controls.push_back({0, ControlType::ControlChange, 7, 100});
    b.controls.push_back({240, ControlType::PitchBend, 0, 0});
    b.notes.push_back({c.allocateId(), 960, 240, 67, 80});
    c.tracks.push_back(b);

    const auto s = output::scheduleComposition(c);
    // 2 program changes + 2 controls + 3 note-ons + 3 note-offs; the muted track sends nothing.
    CHECK(s.size() == 10);
    for (const auto& m : s) CHECK((m.packed & 0x0Fu) != 1u);
    for (std::size_t i = 1; i < s.size(); ++i) CHECK(s[i - 1].seconds <= s[i].seconds);
    // Program changes first at time 0, then the controller, then the first note-on.
    CHECK(s[0].packed == live::packShort(0xC0, 5, 0));
    CHECK(s[1].packed == live::packShort(0xC2, 40, 0));
    CHECK(s[2].packed == live::packShort(0xB2, 7, 100));
    CHECK(s[3].packed == live::packShort(0x90, 60, 100) && near(s[3].seconds, 0.0));
    // Pitch bend centre (0) is 0x2000: LSB 0, MSB 0x40, at 0.25 s.
    CHECK(s[4].packed == live::packShort(0xE2, 0x00, 0x40) && near(s[4].seconds, 0.25));
    // At 0.5 s the note-off precedes the repeated note-on.
    CHECK(near(s[5].seconds, 0.5) && s[5].packed == live::packShort(0x80, 60, 0));
    CHECK(near(s[6].seconds, 0.5) && s[6].packed == live::packShort(0x90, 60, 90));
    // From 0.75 s: program changes and controls are chased to 0, notes before the start are not struck.
    const auto later = output::scheduleComposition(c, 0.75);
    int ons = 0;
    for (const auto& m : later) {
        CHECK(m.seconds >= 0.0);
        if ((m.packed & 0xF0u) == 0x90u) ++ons;
    }
    CHECK(ons == 1);  // only the note at 1.0 s
    // Solo: only the soloed track sounds.
    Composition solo = c;
    solo.tracks[2].solo = true;
    for (const auto& m : output::scheduleComposition(solo)) CHECK((m.packed & 0x0Fu) == 2u);

    // Safe reset: note-offs for sounding notes, then 4 controllers on each of 16 channels.
    const auto reset = output::safeResetMessages({{0, 60}, {2, 67}});
    CHECK(reset.size() == 2 + 16 * output::kResetControllersPerChannel);
    CHECK(reset[0] == live::packShort(0x80, 60, 0));
    CHECK(reset[1] == live::packShort(0x82, 67, 0));
    for (int ch = 0; ch < 16; ++ch) {
        const std::size_t base = 2 + static_cast<std::size_t>(ch) * 4;
        CHECK(reset[base + 0] == live::packShort(0xB0 | ch, 64, 0));
        CHECK(reset[base + 1] == live::packShort(0xB0 | ch, 120, 0));
        CHECK(reset[base + 2] == live::packShort(0xB0 | ch, 121, 0));
        CHECK(reset[base + 3] == live::packShort(0xB0 | ch, 123, 0));
    }
    CHECK(output::safeResetMessages({}).size() == 64);
    std::printf("midi_output_check: OK\n");
    return 0;
}
