// MG-1992: tracks that share a MIDI channel each sound with their own program. The SoundFont renderer plays into a stand-in that keeps
// what it was told; every note is compared with the program that its channel has then. The built-in sounds: the mix is the sum of the
// tracks. Prints "shared_channel_programs_check: OK", or the first wrong note.
#include "mg_test_main.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "fluid_mock.h"
#include "midigenesis/export/audio.h"

using namespace mg;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return false; } } while (0)

namespace {
Composition song(const std::vector<Track>& tracks) {
    Composition c;
    StableId id = 1;
    for (Track t : tracks) {
        for (Note& n : t.notes) n.id = id++;
        c.tracks.push_back(std::move(t));
    }
    return c;
}

// `count` notes with rising keys from `key`, one each `step` ticks from `start`. No key belongs to two tracks.
Track part(const std::string& name, int channel, int program, int key, Tick start, Tick step, Tick length, int count = 8) {
    Track t;
    t.name = name;
    t.channel = channel;
    t.program = program;
    for (int i = 0; i < count; ++i) {
        Note n;
        n.start = start + step * i;
        n.duration = length;
        n.pitch = key + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    return t;
}

ControlEvent programAt(Tick tick, int program) { return {tick, ControlType::ProgramChange, program, 0}; }

int programOf(const Track& t, Tick at) {
    int program = t.program;
    for (const ControlEvent& e : t.controls)
        if (e.type == ControlType::ProgramChange && e.tick <= at) program = e.a;
    return program;
}

bool rendered(const char* label, const Composition& c, std::size_t channels) {
    mgtest::resetMock();
    const exporter::FluidSynthBackend synth(mgtest::mockApi(), {"C:/sf/libfluidsynth-3.dll", "C:/sf/test.sf2"}, std::string(64, 'a'));
    const auto sound = synth.render(c, {});
    if (!sound.ok()) std::fprintf(stderr, "%s: %s\n", label, sound.error().message.c_str());
    CHECK(sound.ok());
    std::array<int, 256> program{}, bank{}, type{};
    std::size_t starts = 0, expected = 0;
    for (const Track& t : c.tracks) expected += t.muted ? 0 : t.notes.size();
    for (const auto& told : mgtest::mockState().told) {
        const auto ch = static_cast<std::size_t>(told.channel);
        if (told.what == 'p') program[ch] = told.value;
        if (told.what == 'b') bank[ch] = told.value;
        if (told.what == 't') type[ch] = told.value;
        if (told.what != 'n') continue;
        ++starts;
        const Track* owner = nullptr;
        const Note* note = nullptr;
        for (const Track& t : c.tracks)
            for (const Note& n : t.notes)
                if (!t.muted && n.pitch == told.value) { owner = &t; note = &n; }
        CHECK(owner);
        CHECK(std::llabs(std::llround(c.timeMap.tickToSeconds(note->start) * 44100) - told.frame) <= 1);
        const int want = programOf(*owner, note->start);
        if (program[ch] != want) {
            std::fprintf(stderr, "%s: track '%s' key %d at %.3f s sounds with program %d, not %d\n", label, owner->name.c_str(), told.value,
                         static_cast<double>(told.frame) / 44100, program[ch], want);
            return false;
        }
        const bool drums = owner->channel == kPercussionChannel;
        CHECK(drums == (told.channel == kPercussionChannel || (type[ch] != 0 && bank[ch] == 128)));
    }
    CHECK(starts == expected);
    CHECK(mgtest::mockState().channelsWithNotes.size() == channels);
    return true;
}

// The mix is what the tracks give one by one; the limiter is off because it works on the sum.
bool builtInSum(const Composition& c) {
    audio::RenderOptions opt;
    opt.limiter = false;
    const auto mix = audio::render(c, opt);
    CHECK(mix.ok());
    std::vector<double> sum(mix->samples.size(), 0.0);
    std::vector<std::vector<float>> alone;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        Composition one = c;
        for (std::size_t j = 0; j < c.tracks.size(); ++j)
            if (j != i) one.tracks[j].muted = true;
        auto r = audio::render(one, opt);
        CHECK(r.ok() && r->samples.size() == sum.size());
        for (std::size_t k = 0; k < sum.size(); ++k) sum[k] += r->samples[k];
        // Alone on another channel the track sounds the same.
        one.tracks[i].channel = 5 + static_cast<int>(i);
        CHECK(audio::render(one, opt)->samples == r->samples);
        alone.push_back(std::move(r->samples));
    }
    for (std::size_t k = 0; k < sum.size(); ++k) CHECK(std::abs(sum[k] - mix->samples[k]) < 1e-5);
    // Different programs are different sounds, so the comparison above would see a wrong one.
    Composition wrong = c;
    wrong.tracks[1].program = c.tracks[0].program;
    CHECK(audio::render(wrong, opt)->samples != mix->samples);
    return true;
}

bool all() {
    const Track piano = part("Piano", 0, 0, 40, 0, 960, 480), violin = part("Violin", 0, 40, 70, 480, 960, 480);
    CHECK(rendered("alternating", song({piano, violin}), 2));
    CHECK(rendered("overlapping", song({part("Piano", 0, 0, 40, 0, 480, 960), part("Violin", 0, 40, 70, 240, 480, 960)}), 2));
    Track changing = piano;
    changing.controls = {programAt(960 * 4, 19)};  // at the start of the fifth note
    CHECK(rendered("a change at a note", song({changing, violin}), 2));
    changing.controls = {programAt(960 * 4 + 600, 19)};
    CHECK(rendered("a change between notes", song({violin, changing}), 2));
    CHECK(rendered("two drum kits", song({part("Kit", 9, 0, 36, 0, 480, 240), part("Brushes", 9, 40, 50, 0, 480, 240)}), 2));
    Track silent = part("Silent", 0, 73, 100, 0, 480, 240, 0), muted = part("Muted", 0, 56, 100, 0, 480, 240);
    muted.muted = true;
    CHECK(rendered("a silent and a muted track", song({piano, silent, muted}), 1));
    CHECK(rendered("equal programs", song({piano, part("Left hand", 0, 0, 20, 0, 960, 480)}), 1));
    CHECK(builtInSum(song({piano, violin})));
    return true;
}
}  // namespace

MG_TEST_MAIN(shared_channel_programs_check) {
    if (!all()) return 1;
    std::printf("shared_channel_programs_check: OK\n");
    return 0;
}
