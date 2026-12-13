// MG-1427: a loop audition plays its lead-in on the first pass only, and can be shifted without changing the song (CTest
// core.loop_region.lead_in_first_pass_and_transpose). Links only mg_core. The song: 4/4 at 120 BPM for bars 1-8, then a
// tempo of 500000 -> 750000 microseconds per quarter (80 BPM) from bar 9, 3/4 from bar 11, 480 ticks per quarter; one
// short note per bar, so a bar's sound has ended before the next bar. Ticks and seconds are written here by hand.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/loop_audition.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::transport;

constexpr int kRate = 8000;

void addNote(Composition& c, Track& t, Tick start, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = 240;
    n.pitch = pitch;
    t.notes.push_back(n);
}

Composition song() {
    Composition c;
    c.title = "Passes";
    c.timeMap.setTempoMicros(15360, 750000);  // bar 9
    c.timeMap.setMeter(10, 3, 4);             // bar 11
    Track keys, drums;
    keys.id = c.allocateId();
    keys.name = "Keys";
    drums.id = c.allocateId();
    drums.name = "Kit";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    const Tick bars[14] = {0, 1920, 3840, 5760, 7680, 9600, 11520, 13440, 15360, 17280, 19200, 20640, 22080, 23520};
    for (int i = 0; i < 14; ++i) {
        addNote(c, keys, bars[i], 60 + i);
        addNote(c, drums, bars[i] + 480, 36);
    }
    c.tracks = {keys, drums};
    return c;
}

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

// Frames [from, to) of `b`, in stereo samples.
std::vector<float> cut(const audio::Buffer& b, std::size_t from, std::size_t to) {
    return {b.samples.begin() + static_cast<std::ptrdiff_t>(from * 2), b.samples.begin() + static_cast<std::ptrdiff_t>(to * 2)};
}
}  // namespace

MG_TEST_MAIN(loop_region_passes_check) {
    const Composition c = song();
    const std::string bytes = projectText(c);
    audio::RenderOptions o;
    o.sampleRate = kRate;

    // Bars 9-10, one bar before (bar 8) and one after (bar 11): the lead-in crosses the tempo change, the lead-out the
    // metre change. Bar 8 starts at 14 s, bar 9 at 16 s, bar 11 at 16 + 8 * 0.75 = 22 s, bar 12 at 22 + 3 * 0.75 = 24.25 s.
    const auto region = planLoopRegion(c, 9, 10, 1, 1);
    CHECK(region.ok());
    const auto passes = planLoopPasses(region.value(), 3);
    CHECK(passes.ok() && passes->size() == 3);
    const Tick starts[3] = {13440, 15360, 15360};
    const double seconds[3] = {14.0, 16.0, 16.0};
    for (std::size_t i = 0; i < 3; ++i) {
        const LoopPass& p = passes.value()[i];
        CHECK(p.number == static_cast<int>(i) + 1 && p.start == starts[i] && p.end == 20640);
        CHECK(near(p.startSeconds, seconds[i]) && near(p.endSeconds, 24.25));
    }
    // Without a lead-in all passes are equal; at the start of the song the lead-in is cut to nothing.
    const auto same = planLoopPasses(planLoopRegion(c, 3, 4, 0, 0).value(), 2);
    CHECK(same.ok() && same.value()[0].start == 3840 && same.value()[1].start == 3840 && same.value()[1].end == 7680);
    const auto atStart = planLoopPasses(planLoopRegion(c, 1, 2, 2, 0).value(), 2);
    CHECK(atStart.ok() && atStart.value()[0].start == 0 && atStart.value()[1].start == 0);
    for (int bad : {0, -1, 65}) CHECK(CODE(planLoopPasses(region.value(), bad), "transport.loop_passes"));
    CHECK(planLoopPasses(region.value(), 1).ok() && planLoopPasses(region.value(), 64).ok());

    // The sound: 10.25 s, then twice 8.25 s; each pass equals that stretch of the whole song's render.
    const auto whole = audio::render(c, o);
    CHECK(whole.ok());
    const auto loop = exporter::renderLoopAudition(c, region.value(), 3, 0, o);
    CHECK(loop.ok() && loop->passes.size() == 3);
    const std::size_t f14 = 14 * kRate, f16 = 16 * kRate, f24 = 194000;  // 24.25 s
    const std::size_t one = f24 - f14, later = f24 - f16;
    CHECK(loop->audio.sampleRate == kRate && loop->audio.frames() == one + 2 * later);
    CHECK(cut(loop->audio, 0, one) == cut(whole.value(), f14, f24));
    CHECK(cut(loop->audio, one, one + later) == cut(whole.value(), f16, f24));
    CHECK(cut(loop->audio, one + later, one + 2 * later) == cut(whole.value(), f16, f24));
    // Bars 13-14, the last of the song: the last pass ends with the bar, filled with silence where no note sounds.
    const auto last = exporter::renderLoopAudition(c, planLoopRegion(c, 13, 14, 0, 0).value(), 1, 0, o);
    CHECK(last.ok() && last->audio.frames() == static_cast<std::size_t>(4.5 * kRate));

    // Shifted by three semitones: bars 9 and 10 only, not the bars around them and not the drums.
    const auto up = transposedAudition(c, region.value(), 3);
    CHECK(up.ok());
    Composition expected = c;
    expected.tracks[0].notes[8].pitch = 68 + 3;
    expected.tracks[0].notes[9].pitch = 69 + 3;
    CHECK(projectText(up.value()) == projectText(expected));
    const auto loopUp = exporter::renderLoopAudition(c, region.value(), 2, 3, o);
    const auto loopPlain = exporter::renderLoopAudition(c, region.value(), 2, 0, o);
    const auto wholeUp = audio::render(expected, o);
    CHECK(loopUp.ok() && loopPlain.ok() && wholeUp.ok());
    CHECK(cut(loopUp->audio, 0, one) == cut(wholeUp.value(), f14, f24));
    CHECK(cut(loopUp->audio, 0, f16 - f14) == cut(loopPlain->audio, 0, f16 - f14));  // the lead-in as written
    CHECK(loopUp->audio.samples != loopPlain->audio.samples);
    CHECK(projectText(transposedAudition(c, region.value(), 0).value()) == bytes);

    // Limits: 24 semitones, and no note may leave 0..127; the message names the track, the bar and the note.
    CHECK(transposedAudition(c, region.value(), 24).ok() && transposedAudition(c, region.value(), -24).ok());
    CHECK(CODE(transposedAudition(c, region.value(), 25), "transport.loop_transpose"));
    CHECK(CODE(transposedAudition(c, region.value(), -25), "transport.loop_transpose"));
    Composition high = c;
    high.tracks[0].notes[9].pitch = 120;
    const auto out = transposedAudition(high, region.value(), 8);
    CHECK(CODE(out, "transport.loop_transpose_range"));
    const std::string& why = out.error().message;
    CHECK(why.find("'Keys'") != std::string::npos && why.find("bar 10") != std::string::npos && why.find("note 120") != std::string::npos);
    CHECK(CODE(exporter::renderLoopAudition(high, region.value(), 2, 8, o), "transport.loop_transpose_range"));
    high.tracks[0].notes[9].pitch = 69;
    high.tracks[0].notes[7].pitch = 120;  // bar 8, outside the region
    CHECK(transposedAudition(high, region.value(), 8).ok());

    audio::RenderOptions tooShort = o;
    tooShort.maxSeconds = 26.0;  // three passes last 26.75 s
    CHECK(CODE(exporter::renderLoopAudition(c, region.value(), 3, 0, tooShort), "audio.too_long"));

    CHECK(projectText(c) == bytes);  // no audition changed the song
    std::printf("loop_region_passes_check: OK\n");
    return 0;
}
