// MG-1140 T038: the G7 fade-in measurement (research answer 2) through both render paths of the packet: the MG-284
// oscillator and the MG-294 FluidSynth backend over the substitute library (never FluidSynth itself, never evidence),
// at 44.1 and 48 kHz. Source: one sustained note at t = 0, MIDI 83 (987.77 Hz, the nearest note to 1 kHz), scaled to
// -12 dBFS peak before the excerpt stage; then blind::cutExcerpt (15 ms fade-in, RMS gain) as the packet does.
// Checks: (a) |first sample| <= 1e-3 FS; (b) the 1 ms-block abs-max envelope rises monotonically over the first 15 ms
// (one block of tolerance) and reaches >= 0.95 of steady state (blocks 100-109) by 16 ms; (c) the largest
// sample-to-sample step in the first 15 ms is <= the steady-state largest step; (c') the fade adds no step the same
// excerpt cut without a fade does not have. Amendment 001 (research rulings §125): (c) is asserted on the FluidSynth
// path (the path of record); on the oscillator path (c') replaces (c) and (c) is logged as "not applicable
// (self-decaying tone)", never as a pass. (c) and (c') are logged for both paths. The 15 ms fade-in is a documented
// default, length not verified against a primary source. Every number is logged.
//   listening_g7_render_check
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

#include "midigenesis/analysis/blind_listening.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "mg_test_main.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}
void logv(const std::string& k, double v) { std::printf("%s = %.6g\n", k.c_str(), v); }

mg::Composition tone() {
    mg::Composition c;
    c.timeMap.setTempo(0, 120.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "tone";
    mg::Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = c.timeMap.ticksPerBar(0) * 2;  // 4 s
    n.pitch = 83;
    n.velocity = 100;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

void measure(const std::string& path, const mg::exporter::SynthBackend& backend, int rate, bool pathOfRecord) {
    const std::string tag = "G7 " + path + " " + std::to_string(rate) + " Hz";
    mg::audio::RenderOptions ro;
    ro.sampleRate = rate;
    auto r = backend.render(tone(), ro);
    expect(r.ok(), tag + " render");
    if (!r.ok()) return;
    mg::audio::Buffer b = std::move(r).take();
    float peak = 0;
    for (float x : b.samples) peak = std::max(peak, std::fabs(x));
    expect(peak > 0, tag + " the render is not silent");
    if (peak <= 0) return;
    const float scale = static_cast<float>(std::pow(10.0, -12.0 / 20.0) / peak);
    for (auto& x : b.samples) x *= scale;  // -12 dBFS peak source
    auto ex = mg::blind::cutExcerpt(b);
    expect(ex.ok(), tag + " cut");
    if (!ex.ok()) return;
    const auto& s = ex->audio.samples;
    const double first = std::fabs(s[0]);
    logv(tag + " fade-in frames", static_cast<double>(ex->fadeInFrames));
    logv(tag + " (a) |first sample|", first);
    expect(first <= 1e-3, tag + " (a)");
    const std::size_t blk = static_cast<std::size_t>(rate) / 1000;
    auto env = [&](std::size_t k) {
        double m = 0;
        for (std::size_t i = k * blk; i < (k + 1) * blk; ++i) m = std::max(m, static_cast<double>(std::fabs(s[2 * i])));
        return m;
    };
    double steady = 0;
    for (std::size_t k = 100; k < 110; ++k) steady = std::max(steady, env(k));
    int drops = 0;
    for (std::size_t k = 1; k < 16; ++k) {
        logv(tag + " (b) env block " + std::to_string(k - 1), env(k - 1) / steady);
        if (env(k) < env(k - 1)) ++drops;
    }
    const double at16 = env(15) / steady;
    logv(tag + " (b) envelope drops in the first 15 ms", drops);
    logv(tag + " (b) env at 16 ms / steady", at16);
    expect(drops <= 1, tag + " (b) monotonic envelope (one block of tolerance)");
    expect(at16 >= 0.95, tag + " (b) >= 0.95 of steady state by 16 ms");
    auto maxStep = [&](std::size_t from, std::size_t to) {
        double m = 0;
        for (std::size_t i = from + 1; i < to; ++i) m = std::max(m, static_cast<double>(std::fabs(s[2 * i] - s[2 * i - 2])));
        return m;
    };
    const double fadeStep = maxStep(0, 15 * blk), steadyStep = maxStep(100 * blk, 110 * blk);
    logv(tag + " (c) max step first 15 ms", fadeStep);
    logv(tag + " (c) max step steady", steadyStep);
    // Amendment 001 (rulings §125): a tone that decays by itself (the MG-284 oscillator, envelope 1.12 of steady at
    // 16 ms) makes the steady-state reference of (c) meaningless, so on that path (c') replaces (c). The FluidSynth path
    // of record keeps (c) as written and also reports (c').
    mg::blind::ExcerptOptions nofade;
    nofade.fadeInSeconds = 0.0;
    auto raw = mg::blind::cutExcerpt(b, nofade);
    expect(raw.ok(), tag + " cut without fade");
    if (!raw.ok()) return;
    const auto& u = raw->audio.samples;
    double rawStep = 0;
    for (std::size_t i = 1; i < 15 * blk; ++i) rawStep = std::max(rawStep, static_cast<double>(std::fabs(u[2 * i] - u[2 * i - 2])));
    logv(tag + " (c') max step first 15 ms without the fade", rawStep);
    expect(fadeStep <= rawStep * 1.001 + 1e-6, tag + " (c') the fade adds no step the source does not have");
    if (pathOfRecord) {
        expect(fadeStep <= steadyStep, tag + " (c) no step larger than steady state");
        std::printf("%s (c) %s, (c') %s\n", tag.c_str(), fadeStep <= steadyStep ? "pass" : "FAIL",
                    fadeStep <= rawStep * 1.001 + 1e-6 ? "pass" : "FAIL");
    } else {
        logv(tag + " env at 16 ms / steady", at16);
        std::printf("%s (c) not applicable (self-decaying tone), measured %s steady; (c') %s (replaces (c), amendment 001)\n",
                    tag.c_str(), fadeStep <= steadyStep ? "within" : "above", fadeStep <= rawStep * 1.001 + 1e-6 ? "pass" : "FAIL");
    }
}

struct Lib {
    mg::exporter::FluidApi api;
    void* h = nullptr;
    ~Lib() {
#ifdef _WIN32
        if (h) FreeLibrary(static_cast<HMODULE>(h));
#else
        if (h) dlclose(h);
#endif
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(listening_g7_render_check, int argc, char** argv) {
    const mg::exporter::OscillatorBackend osc;
    measure("osc", osc, 44100, false);
    measure("osc", osc, 48000, false);
    const std::string fake = argc > 1 ? argv[1] : "";
    if (fake.empty()) {
        std::cerr << "listening_g7_render_check: no substitute FluidSynth library given\n";
        ++g_failures;
    } else {
        auto lib = std::make_shared<Lib>();
#ifdef _WIN32
        lib->h = LoadLibraryW(std::filesystem::path(fake).wstring().c_str());
        if (lib->h) mg::exporter::bindFluidApi(lib->api, [&](const char* n) { return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(lib->h), n)); });
#else
        lib->h = dlopen(fake.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (lib->h) mg::exporter::bindFluidApi(lib->api, [&](const char* n) { return dlsym(lib->h, n); });
#endif
        expect(lib->h != nullptr && lib->api.missing().empty(), "substitute FluidSynth loads");
        if (lib->h && lib->api.missing().empty()) {
            const auto sf = std::filesystem::temp_directory_path() / "mg1140_g7_planted.sf2";
            std::ofstream(sf, std::ios::binary) << "RIFF0000sfbk planted test SoundFont header";
            mg::exporter::FluidSynthConfig cfg;
            cfg.libraryPath = fake;
            cfg.soundFontPath = sf.string();
            const std::shared_ptr<const mg::exporter::FluidApi> api(lib, &lib->api);
            const mg::exporter::FluidSynthBackend fs(api, cfg, std::string(64, '0'));
            measure("fluidsynth-substitute", fs, 44100, true);
            measure("fluidsynth-substitute", fs, 48000, true);
            std::error_code ec;
            std::filesystem::remove(sf, ec);
        }
    }
    if (g_failures) {
        std::cerr << "listening_g7_render_check: " << g_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "listening_g7_render_check: OK\n";
    return 0;
}
