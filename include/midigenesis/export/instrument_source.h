#pragma once
// MG-514 instrument preview selector (Qt-free decision logic). The musician chooses the instrument source used for
// previews and playback: automatic (FluidSynth when it is configured AND usable, else the original oscillator), the
// original oscillator (built in, no SoundFont), or FluidSynth with a user-installed, explicitly approved SoundFont
// (MG-294). Missing or unapproved assets never block playback: the decision falls back to the oscillator and says so
// in a visible banner. Nothing here loads, downloads or contacts anything.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

enum class InstrumentSource { Automatic, Oscillator, FluidSynth };
const char* instrumentSourceName(InstrumentSource s);                    // automatic, oscillator, fluidsynth
Result<InstrumentSource> instrumentSourceFromName(std::string_view name);  // instrument.bad_source

// Rights of an approved SoundFont as recorded by the musician (license reviewed + approver), never inferred.
struct SoundFontRights {
    std::string name, file, sha256, license, approver;
    bool operator==(const SoundFontRights&) const = default;
};
// Approved manifest entries only, deduplicated by SHA-256 (case-insensitive, first entry wins), sorted by name.
std::vector<SoundFontRights> approvedSoundFonts(const std::vector<SoundFontEntry>& manifest);
// One line for the UI, e.g. "gm.sf2 - license MIT, approved by owner (SHA-256 0123456789ab...)".
std::string describeRights(const SoundFontRights& r);

// What the platform layer found out about FluidSynth for the configured paths (MG-294 resolution).
struct FluidAvailability {
    bool configured = false;  // a library or SoundFont path is set
    bool usable = false;      // library loaded, SoundFont present, approved and loadable
    std::string code;         // fluidsynth.ok or the cause (fluidsynth.not_configured, soundfont.unapproved, ...)
    std::string reason;       // human readable cause
};

struct InstrumentSourceDecision {
    InstrumentSource requested = InstrumentSource::Automatic;
    bool useFluidSynth = false;
    bool fellBack = false;  // the musician's choice (explicit FluidSynth, or a configured automatic) could not be honoured
    std::string code;       // instrument.oscillator_selected, fluidsynth.ok, or the FluidSynth cause
    std::string banner;     // always set; shown next to the selector
};
InstrumentSourceDecision decideInstrumentSource(InstrumentSource requested, const FluidAvailability& fluid);

}  // namespace mg::exporter
