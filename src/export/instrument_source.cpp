// MG-514 instrument preview selector decision (Qt-free, no I/O).
#include "midigenesis/export/instrument_source.h"

#include <algorithm>
#include <cctype>
#include <set>

namespace mg::exporter {

const char* instrumentSourceName(InstrumentSource s) {
    switch (s) {
        case InstrumentSource::Automatic: return "automatic";
        case InstrumentSource::Oscillator: return "oscillator";
        case InstrumentSource::FluidSynth: return "fluidsynth";
    }
    return "automatic";
}

Result<InstrumentSource> instrumentSourceFromName(std::string_view name) {
    if (name == "automatic") return InstrumentSource::Automatic;
    if (name == "oscillator") return InstrumentSource::Oscillator;
    if (name == "fluidsynth") return InstrumentSource::FluidSynth;
    return Result<InstrumentSource>::fail("instrument.bad_source", "unknown instrument source (automatic, oscillator or fluidsynth)");
}

std::vector<SoundFontRights> approvedSoundFonts(const std::vector<SoundFontEntry>& manifest) {
    std::vector<SoundFontRights> out;
    std::set<std::string> seen;
    for (const auto& e : manifest) {
        if (!e.approved || e.sha256.empty() || e.license.empty() || e.approver.empty()) continue;
        std::string key = e.sha256;
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        if (!seen.insert(key).second) continue;
        out.push_back({e.name.empty() ? e.file : e.name, e.file, key, e.license, e.approver});
    }
    std::stable_sort(out.begin(), out.end(), [](const SoundFontRights& a, const SoundFontRights& b) { return a.name < b.name; });
    return out;
}

std::string describeRights(const SoundFontRights& r) {
    return r.name + " - license " + r.license + ", approved by " + r.approver + " (SHA-256 " + r.sha256.substr(0, 12) + "...)";
}

InstrumentSourceDecision decideInstrumentSource(InstrumentSource requested, const FluidAvailability& fluid) {
    InstrumentSourceDecision d;
    d.requested = requested;
    const std::string cause = fluid.reason.empty() ? std::string("FluidSynth is not configured") : fluid.reason;
    const std::string code = fluid.code.empty() ? std::string("fluidsynth.not_configured") : fluid.code;
    switch (requested) {
        case InstrumentSource::Oscillator:
            d.code = "instrument.oscillator_selected";
            d.banner = "Original oscillator instruments (built in, no SoundFont).";
            return d;
        case InstrumentSource::FluidSynth:
            if (fluid.usable) {
                d.useFluidSynth = true;
                d.code = "fluidsynth.ok";
                d.banner = "FluidSynth with an approved SoundFont.";
            } else {
                d.fellBack = true;
                d.code = code;
                d.banner = "FluidSynth was selected but cannot be used (" + cause + "). Playing with the original oscillator instead.";
            }
            return d;
        case InstrumentSource::Automatic:
            break;
    }
    if (fluid.usable) {
        d.useFluidSynth = true;
        d.code = "fluidsynth.ok";
        d.banner = "Automatic: FluidSynth with an approved SoundFont.";
    } else if (!fluid.configured) {
        d.code = code;
        d.banner = "Automatic: original oscillator instruments (FluidSynth is not configured).";
    } else {
        d.fellBack = true;
        d.code = code;
        d.banner = "Automatic: FluidSynth is configured but cannot be used (" + cause + "). Playing with the original oscillator instead.";
    }
    return d;
}

}  // namespace mg::exporter
