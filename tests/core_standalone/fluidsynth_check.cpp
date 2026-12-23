// MG-294 Qt-free check (core-only preset): the sampled backend renders through a mock entry-point table, the
// preview builder keeps the instrument identity, and SoundFont approval binds to the fingerprint. No FluidSynth.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "fluid_mock.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {
// MG-4125: a made-up song. LEAD holds C4 and E4 on channel 0 for two bars, with channel pressure 0 at bar 2 and key pressure
// 10 on E4 at bar 2. PAD (program 2, also channel 0) plays at the same time, so it gets a channel of its own (MG-3544),
// and has channel pressure 30 at bar 2. SWELL has no notes and channel pressure 50 at bar 1 on channel 5. MUTED has
// pressure that is not heard. BELL (program 1 like LEAD, channel 0) holds G4 with channel pressure 90 at bar 2: LEAD wants 0
// then, so BELL gets a channel of its own as for a controller both set differently.
Composition pressureSong() {
    Composition c;
    auto track = [&](const char* name, int channel, int program, std::vector<int> keys) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = channel;
        t.program = program;
        for (int k : keys) {
            Note n;
            n.id = c.allocateId();
            n.duration = 3840;
            n.pitch = k;
            n.velocity = 100;
            t.notes.push_back(n);
        }
        return t;
    };
    Track lead = track("LEAD", 0, 1, {60, 64});
    lead.controls.push_back({1920, ControlType::ChannelPressure, 0, 0});
    lead.controls.push_back({1920, ControlType::PolyPressure, 64, 10});
    Track pad = track("PAD", 0, 2, {48});
    pad.controls.push_back({1920, ControlType::ChannelPressure, 0, 30});
    Track swell = track("SWELL", 5, 0, {});
    swell.controls.push_back({0, ControlType::ChannelPressure, 0, 50});
    Track bell = track("BELL", 0, 1, {67});
    bell.controls.push_back({1920, ControlType::ChannelPressure, 0, 90});
    Track muted = track("MUTED", 6, 0, {72});
    muted.muted = true;
    muted.controls.push_back({960, ControlType::ChannelPressure, 0, 99});
    c.tracks = {lead, pad, swell, bell, muted};
    return c;
}
Composition withoutPressure(Composition c) {
    for (auto& t : c.tracks)
        std::erase_if(t.controls, [](const ControlEvent& e) {
            return e.type == ControlType::ChannelPressure || e.type == ControlType::PolyPressure;
        });
    return c;
}
struct Heard { std::vector<mgtest::FluidMockState::Pressed> pressure; std::vector<mgtest::FluidMockState::Told> told; int ccs, bends, ons, offs; };
Heard play(const std::shared_ptr<const FluidApi>& api, const Composition& c) {
    mgtest::resetMock();
    FluidSynthConfig cfg;
    cfg.libraryPath = "C:/x/libfluidsynth-3.dll";
    cfg.soundFontPath = "C:/x/gm.sf2";
    FluidSynthBackend b(api, cfg, std::string(64, 'f'));
    (void)b.render(c, {});
    const auto& s = mgtest::mockState();
    return {s.pressure, s.told, s.ccs, s.bends, s.noteOns, s.noteOffs};
}
bool sameOtherCalls(const Heard& a, const Heard& b) {
    if (a.told.size() != b.told.size() || a.ccs != b.ccs || a.bends != b.bends || a.ons != b.ons || a.offs != b.offs) return false;
    for (std::size_t i = 0; i < a.told.size(); ++i)
        if (a.told[i].what != b.told[i].what || a.told[i].channel != b.told[i].channel || a.told[i].value != b.told[i].value ||
            a.told[i].frame != b.told[i].frame)
            return false;
    return true;
}
// PF-2: a check that treats the pressure calls as optional.
std::vector<std::string> plantedMissing(const FluidApi& api) {
    auto m = api.missing();
    std::erase_if(m, [](const std::string& n) { return n == "fluid_synth_channel_pressure" || n == "fluid_synth_key_pressure"; });
    return m;
}

int checkPressure() {
    const Composition song = pressureSong();
    const long long bar2 = std::llround(song.timeMap.tickToSeconds(1920) * audio::RenderOptions{}.sampleRate);
    const Heard real = play(mgtest::mockApi(), song);
    // The channel PAD's notes went to (not 0: it shares channel 0 with LEAD and has another program).
    int padChannel = -1, bellChannel = -1;
    for (const auto& t : real.told) {
        if (t.what == 'n' && t.value == 48) padChannel = t.channel;
        if (t.what == 'n' && t.value == 67) bellChannel = t.channel;
    }
    CHECK(padChannel > 0);
    CHECK(bellChannel > 0 && bellChannel != padChannel);
    auto hasIn = [](const Heard& h, int ch, int key, int value, long long frame) {
        return std::count_if(h.pressure.begin(), h.pressure.end(), [&](const auto& p) {
                   return p.channel == ch && p.key == key && p.value == value && p.frame == frame;
               }) == 1;
    };
    auto has = [&](int ch, int key, int value, long long frame) { return hasIn(real, ch, key, value, frame); };
    CHECK(real.pressure.size() == 5);  // LEAD x2, PAD, SWELL, BELL; MUTED is not heard
    CHECK(has(0, -1, 0, bar2));        // FR-001: channel pressure at its time on its track's channel
    CHECK(has(0, 64, 10, bar2));       // FR-002: key pressure with its key
    CHECK(has(padChannel, -1, 30, bar2));  // on the channel the player gave the track
    CHECK(has(5, -1, 50, 0));          // from a track without notes, like its controllers
    CHECK(has(bellChannel, -1, 90, bar2));
    for (const auto& p : real.pressure) CHECK(p.value != 99);
    // PF-1: today's player skipped pressure; it plays the song as if it had none and makes no pressure call.
    const Heard planted = play(mgtest::mockApi(), withoutPressure(song));
    CHECK(planted.pressure.empty());
    CHECK(!hasIn(planted, 0, -1, 0, bar2) && !hasIn(planted, 0, 64, 10, bar2));  // the checks above fail on it
    // FR-004 on a song where pressure moves no track (BELL left out): the real player and PF-1 make the same other calls.
    Composition three = song;
    std::erase_if(three.tracks, [](const Track& t) { return t.name == "BELL"; });
    const Heard realThree = play(mgtest::mockApi(), three);
    const Heard plantedThree = play(mgtest::mockApi(), withoutPressure(three));
    CHECK(realThree.pressure.size() == 4 && plantedThree.pressure.empty());
    CHECK(sameOtherCalls(realThree, plantedThree));
    // PF-4 (FR-004): a player that also told the synthesizer a pressure for a song without any (a reset at the start, say).
    auto unchanged = [](const Heard& noPressure, const Heard& reference) { return noPressure.pressure.empty() && sameOtherCalls(noPressure, reference); };
    CHECK(unchanged(plantedThree, plantedThree));
    Heard pf4 = plantedThree;
    pf4.pressure.push_back({0, -1, 127, 0});
    CHECK(!unchanged(pf4, plantedThree));
    // Deterministic: the same song twice gives the same calls.
    const Heard again = play(mgtest::mockApi(), song);
    CHECK(sameOtherCalls(real, again) && again.pressure.size() == real.pressure.size());
    // FR-003: a library without either call is refused, by name; PF-2 (the calls optional) would accept it.
    FluidSynthConfig cfg;
    cfg.libraryPath = "C:/x/libfluidsynth-3.dll";
    cfg.soundFontPath = "C:/x/gm.sf2";
    for (const char* name : {"fluid_synth_channel_pressure", "fluid_synth_key_pressure"}) {
        const auto api = mgtest::mockApi(name);
        CHECK(api->missing() == std::vector<std::string>{name});
        std::string why;
        CHECK(!FluidSynthBackend(api, cfg, std::string(64, 'f')).available(&why));
        CHECK(why.find(name) != std::string::npos);
        CHECK(plantedMissing(*api).empty());  // the planted check lets it play
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(fluidsynth_core_check) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2";
    r.seed = 5;
    auto c = gen::composeSong(r);
    CHECK(c.ok());
    FluidSynthConfig cfg;
    cfg.libraryPath = "C:/x/libfluidsynth-3.dll";
    cfg.soundFontPath = "C:/x/gm.sf2";
    FluidSynthBackend b(mgtest::mockApi(), cfg, std::string(64, 'f'));
    CHECK(b.available());
    auto buf = b.render(c.value(), {});
    CHECK(buf.ok());
    double peak = 0;
    for (float v : buf.value().samples) peak = std::fmax(peak, std::fabs(double(v)));
    CHECK(peak > 0.001);
    CHECK(mgtest::mockState().noteOns == mgtest::mockState().noteOffs);
    for (const auto& t : c.value().tracks) {
        PreviewRequest pr;
        pr.trackId = t.id;
        auto p = makeInstrumentPreview(c.value(), pr);
        CHECK(p.ok());
        CHECK(instrumentIdentity(b, p.value().tracks[0]) == instrumentIdentity(b, t));
    }
    CHECK(!FluidSynthBackend(mgtest::mockApi("fluid_version_str"), cfg, std::string(64, 'f')).available());
    std::vector<SoundFontEntry> m = {{"gm", "gm.sf2", "MIT", std::string(64, 'f'), true, "owner"}};
    CHECK(findApproval(m, std::string(64, 'F')) != nullptr);
    CHECK(findApproval(m, std::string(64, 'e')) == nullptr);
    CHECK(checkPressure() == 0);
    std::printf("fluidsynth_check: OK\n");
    return 0;
}
