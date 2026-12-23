#pragma once
// MG-294 in-process mock of the FluidSynth entry-point table (original test code, no FluidSynth needed).
// Records calls and produces a deterministic signal: every sounding (channel, key) adds a square wave whose
// period depends on the key, so active notes are audible as non-silent output and silence means no voices.
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/export/fluidsynth.h"

namespace mgtest {

struct FluidMockState {
    std::map<std::string, double> num;
    std::map<std::string, int> ints;
    std::vector<std::pair<int, int>> programs;  // (channel, program)
    std::vector<std::pair<int, int>> banks;     // (channel, bank)
    std::vector<std::pair<int, int>> channelTypes;  // (channel, type)
    std::vector<std::string> sfloaded;
    // MG-1992: what the synthesizer was told about programs, banks, drum channels and note starts, in the order of the calls.
    struct Told { char what; int channel, value; long long frame; };  // what: p program, b bank, t channel type, n key of a note
    std::vector<Told> told;
    int noteOns = 0, noteOffs = 0, ccs = 0, bends = 0;
    // MG-4125: pressure the synthesizer was told, in call order (key -1 for channel pressure). The signal does not change,
    // so renders of songs with pressure keep their mock output.
    struct Pressed { int channel, key, value; long long frame; };
    std::vector<Pressed> pressure;
    std::set<std::pair<int, int>> sounding;
    std::set<int> channelsWithNotes;
    long long frame = 0;
    int liveSynths = 0, liveSettings = 0;
    bool failSfload = false, failSynth = false;
    bool refuseNonAscii = false;  // MG-1429: like an old build that opens the path with the ANSI code page
    std::string version = "2.6.3-mock";
};
inline FluidMockState& mockState() { static FluidMockState s; return s; }
inline void resetMock() { mockState() = FluidMockState{}; }

namespace detail {
inline int g_settingsToken = 0, g_synthToken = 0;
inline void* newSettings() { ++mockState().liveSettings; return &g_settingsToken; }
inline void deleteSettings(void*) { --mockState().liveSettings; }
inline int setnum(void*, const char* k, double v) { mockState().num[k] = v; return 0; }
inline int setint(void*, const char* k, int v) { mockState().ints[k] = v; return 0; }
inline void* newSynth(void*) {
    if (mockState().failSynth) return nullptr;
    ++mockState().liveSynths;
    return &g_synthToken;
}
inline void deleteSynth(void*) { --mockState().liveSynths; }
inline int sfload(void*, const char* path, int) {
    if (mockState().failSfload) return -1;
    if (mockState().refuseNonAscii)
        for (const char* p = path; *p; ++p)
            if (static_cast<unsigned char>(*p) > 127) return -1;
    mockState().sfloaded.push_back(path);
    return 1;
}
inline int programChange(void*, int ch, int p) { mockState().programs.push_back({ch, p}); mockState().told.push_back({'p', ch, p, mockState().frame}); return 0; }
inline int bankSelect(void*, int ch, int b) { mockState().banks.push_back({ch, b}); mockState().told.push_back({'b', ch, b, mockState().frame}); return 0; }
inline int setChannelType(void*, int ch, int type) { mockState().channelTypes.push_back({ch, type}); mockState().told.push_back({'t', ch, type, mockState().frame}); return 0; }
inline int noteon(void*, int ch, int key, int vel) {
    ++mockState().noteOns;
    mockState().channelsWithNotes.insert(ch);
    if (vel > 0) mockState().told.push_back({'n', ch, key, mockState().frame});
    if (vel > 0) mockState().sounding.insert({ch, key}); else mockState().sounding.erase({ch, key});
    return 0;
}
inline int noteoff(void*, int ch, int key) { ++mockState().noteOffs; mockState().sounding.erase({ch, key}); return 0; }
inline int cc(void*, int, int, int) { ++mockState().ccs; return 0; }
inline int pitchBend(void*, int, int) { ++mockState().bends; return 0; }
inline int channelPressure(void*, int ch, int v) { mockState().pressure.push_back({ch, -1, v, mockState().frame}); return 0; }
inline int keyPressure(void*, int ch, int key, int v) { mockState().pressure.push_back({ch, key, v, mockState().frame}); return 0; }
inline int writeFloat(void*, int len, void* l, int loff, int lincr, void* r, int roff, int rincr) {
    auto* lo = static_cast<float*>(l);
    auto* ro = static_cast<float*>(r);
    auto& s = mockState();
    for (int i = 0; i < len; ++i) {
        float v = 0.0f;
        for (const auto& [ch, key] : s.sounding) {
            long long period = 20 + key;
            v += ((s.frame / (period / 2)) % 2 == 0) ? 0.05f : -0.05f;
        }
        lo[loff + i * lincr] = v;
        ro[roff + i * rincr] = v;
        ++s.frame;
    }
    return 0;
}
inline const char* versionStr() { return mockState().version.c_str(); }
}  // namespace detail

// Resolver used with exporter::bindFluidApi; `omit` drops one symbol to simulate an incomplete library.
inline void* mockResolve(const char* name, const std::string& omit = {}) {
    if (!omit.empty() && omit == name) return nullptr;
    using namespace detail;
    const std::map<std::string, void*> table = {
        {"new_fluid_settings", reinterpret_cast<void*>(&newSettings)},
        {"delete_fluid_settings", reinterpret_cast<void*>(&deleteSettings)},
        {"fluid_settings_setnum", reinterpret_cast<void*>(&setnum)},
        {"fluid_settings_setint", reinterpret_cast<void*>(&setint)},
        {"new_fluid_synth", reinterpret_cast<void*>(&newSynth)},
        {"delete_fluid_synth", reinterpret_cast<void*>(&deleteSynth)},
        {"fluid_synth_sfload", reinterpret_cast<void*>(&sfload)},
        {"fluid_synth_program_change", reinterpret_cast<void*>(&programChange)},
        {"fluid_synth_bank_select", reinterpret_cast<void*>(&bankSelect)},
        {"fluid_synth_noteon", reinterpret_cast<void*>(&noteon)},
        {"fluid_synth_noteoff", reinterpret_cast<void*>(&noteoff)},
        {"fluid_synth_cc", reinterpret_cast<void*>(&cc)},
        {"fluid_synth_pitch_bend", reinterpret_cast<void*>(&pitchBend)},
        {"fluid_synth_write_float", reinterpret_cast<void*>(&writeFloat)},
        {"fluid_synth_set_channel_type", reinterpret_cast<void*>(&setChannelType)},
        {"fluid_version_str", reinterpret_cast<void*>(&versionStr)},
        {"fluid_synth_channel_pressure", reinterpret_cast<void*>(&channelPressure)},
        {"fluid_synth_key_pressure", reinterpret_cast<void*>(&keyPressure)},
    };
    auto it = table.find(name);
    return it == table.end() ? nullptr : it->second;
}

inline std::shared_ptr<const mg::exporter::FluidApi> mockApi(const std::string& omit = {}) {
    auto api = std::make_shared<mg::exporter::FluidApi>();
    mg::exporter::bindFluidApi(*api, [&](const char* n) { return mockResolve(n, omit); });
    return api;
}

}  // namespace mgtest
