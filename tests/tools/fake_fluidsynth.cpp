// MG-294 substitute library for tests: original code that exports the FluidSynth C entry points MidiGenesis uses,
// so the real run-time loader (LoadLibraryExW + GetProcAddress) is exercised without FluidSynth installed.
// It is NOT FluidSynth and never counts as a real render: its version string ends in "-mgfake".
// Variants: MG_FAKE_INCOMPLETE omits fluid_synth_write_float; MG_FAKE_OLD reports version 1.1.11; MG_FAKE_NO_PRESSURE
// (MG-4125) omits fluid_synth_channel_pressure and fluid_synth_key_pressure.
// sfload fails for files containing the marker "FAILLOAD" (exercises the soundfont.load_failed path).
// MG-4125: channel pressure and key pressure scale the level of the channel's (or the key's) voices by (1 + value) / 128,
// so 127 sounds as before and 0 about 42 dB softer; a new synth starts at 127 everywhere.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>

#if defined(_WIN32)
#define MGFAKE_API extern "C" __declspec(dllexport)
#else
#define MGFAKE_API extern "C" __attribute__((visibility("default")))
#endif

namespace {
struct Settings { std::map<std::string, double> num; };
struct Voice { double phase = 0; double amp = 0; double step = 0; int program = 0; };
struct Synth {
    double rate = 44100;
    double gain = 0.2;
    int programs[16] = {};
    std::map<std::pair<int, int>, Voice> voices;
    int channelPressure[16] = {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127};
    std::map<std::pair<int, int>, int> keyPressure;  // (channel, key) -> value; absent = 127
};
#ifndef MG_FAKE_INCOMPLETE  // only fluid_synth_write_float uses it
double pressureFactor(const Synth& s, int ch, int key) {
    const auto it = s.keyPressure.find({ch, key});
    const int k = it == s.keyPressure.end() ? 127 : it->second;
    return (1.0 + s.channelPressure[ch]) / 128.0 * (1.0 + k) / 128.0;
}
#endif
}  // namespace

MGFAKE_API void* new_fluid_settings(void) { return new Settings(); }
MGFAKE_API void delete_fluid_settings(void* s) { delete static_cast<Settings*>(s); }
MGFAKE_API int fluid_settings_setnum(void* s, const char* name, double v) {
    if (!s || !name) return -1;
    static_cast<Settings*>(s)->num[name] = v;
    return 0;
}
MGFAKE_API int fluid_settings_setint(void* s, const char* name, int v) {
    if (!s || !name) return -1;
    static_cast<Settings*>(s)->num[name] = v;
    return 0;
}
MGFAKE_API void* new_fluid_synth(void* settings) {
    if (!settings) return nullptr;
    auto* st = static_cast<Settings*>(settings);
    auto* s = new Synth();
    if (st->num.count("synth.sample-rate")) s->rate = st->num["synth.sample-rate"];
    if (st->num.count("synth.gain")) s->gain = st->num["synth.gain"];
    return s;
}
MGFAKE_API void delete_fluid_synth(void* s) { delete static_cast<Synth*>(s); }
MGFAKE_API int fluid_synth_sfload(void* s, const char* path, int) {
    if (!s || !path) return -1;
    std::FILE* f = nullptr;
#if defined(_WIN32)
    if (fopen_s(&f, path, "rb") != 0 || !f) return -1;
#else
    f = std::fopen(path, "rb");
    if (!f) return -1;
#endif
    std::string data;
    char buf[4096];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.append(buf, n);
    std::fclose(f);
    if (data.size() < 12 || data.compare(0, 4, "RIFF") != 0 || data.find("FAILLOAD") != std::string::npos) return -1;
    return 1;
}
MGFAKE_API int fluid_synth_program_change(void* s, int ch, int p) {
    if (!s || ch < 0 || ch > 15 || p < 0 || p > 127) return -1;
    static_cast<Synth*>(s)->programs[ch] = p;
    return 0;
}
MGFAKE_API int fluid_synth_bank_select(void* s, int ch, int) { return (s && ch >= 0 && ch < 16) ? 0 : -1; }
MGFAKE_API int fluid_synth_noteon(void* s, int ch, int key, int vel) {
    if (!s || ch < 0 || ch > 15 || key < 0 || key > 127) return -1;
    auto* sy = static_cast<Synth*>(s);
    if (vel == 0) { sy->voices.erase({ch, key}); return 0; }
    Voice v;
    v.amp = 0.2 * vel / 127.0;
    v.step = 440.0 * std::pow(2.0, (key - 69) / 12.0) / sy->rate;
    v.program = sy->programs[ch];
    sy->voices[{ch, key}] = v;
    return 0;
}
MGFAKE_API int fluid_synth_noteoff(void* s, int ch, int key) {
    if (!s) return -1;
    return static_cast<Synth*>(s)->voices.erase({ch, key}) ? 0 : -1;
}
MGFAKE_API int fluid_synth_cc(void* s, int, int, int) { return s ? 0 : -1; }
MGFAKE_API int fluid_synth_pitch_bend(void* s, int, int) { return s ? 0 : -1; }
#ifndef MG_FAKE_NO_PRESSURE
MGFAKE_API int fluid_synth_channel_pressure(void* s, int ch, int v) {
    if (!s || ch < 0 || ch > 15 || v < 0 || v > 127) return -1;
    static_cast<Synth*>(s)->channelPressure[ch] = v;
    return 0;
}
MGFAKE_API int fluid_synth_key_pressure(void* s, int ch, int key, int v) {
    if (!s || ch < 0 || ch > 15 || key < 0 || key > 127 || v < 0 || v > 127) return -1;
    static_cast<Synth*>(s)->keyPressure[{ch, key}] = v;
    return 0;
}
#endif
#ifndef MG_FAKE_INCOMPLETE
MGFAKE_API int fluid_synth_write_float(void* s, int len, void* l, int loff, int lincr, void* r, int roff, int rincr) {
    if (!s || len < 0) return -1;
    auto* sy = static_cast<Synth*>(s);
    auto* lo = static_cast<float*>(l);
    auto* ro = static_cast<float*>(r);
    const double twoPi = 6.283185307179586;
    for (int i = 0; i < len; ++i) {
        double x = 0;
        for (auto& [k, v] : sy->voices) {
            double w = std::sin(twoPi * v.phase);
            if (v.program % 2 == 1) w = w >= 0 ? 0.6 : -0.6;  // odd programs: a different timbre
            x += v.amp * pressureFactor(*sy, k.first, k.second) * w;
            v.phase += v.step;
            if (v.phase >= 1.0) v.phase -= 1.0;
        }
        float out = static_cast<float>(x * sy->gain);
        lo[loff + i * lincr] = out;
        ro[roff + i * rincr] = out;
    }
    return 0;
}
#endif
MGFAKE_API const char* fluid_version_str(void) {
#ifdef MG_FAKE_OLD
    return "1.1.11-mgfake";
#else
    return "2.9.0-mgfake";
#endif
}
