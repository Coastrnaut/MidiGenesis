#pragma once
// MG-294 runtime-loaded FluidSynth backend and instrument preview (pure C++20, no OS loader, no Qt, no network).
// The core only knows a table of C function pointers with the FluidSynth 2.x signatures; a platform loader outside
// the core (mg_qtsupport) fills it from a user-installed library. MidiGenesis never links, bundles or downloads
// FluidSynth or any SoundFont; the original oscillator remains the default (MG-098 fallback).
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"

namespace mg::exporter {

// Opaque FluidSynth handles are passed as void*; signatures match fluidsynth/settings.h, synth.h and misc.h (v2.x).
struct FluidApi {
    void* (*newSettings)() = nullptr;
    void (*deleteSettings)(void*) = nullptr;
    int (*settingsSetnum)(void*, const char*, double) = nullptr;
    int (*settingsSetint)(void*, const char*, int) = nullptr;
    void* (*newSynth)(void*) = nullptr;
    void (*deleteSynth)(void*) = nullptr;
    int (*sfload)(void*, const char*, int) = nullptr;
    int (*programChange)(void*, int, int) = nullptr;
    int (*bankSelect)(void*, int, int) = nullptr;
    int (*noteon)(void*, int, int, int) = nullptr;
    int (*noteoff)(void*, int, int) = nullptr;
    int (*cc)(void*, int, int, int) = nullptr;
    int (*pitchBend)(void*, int, int) = nullptr;
    int (*writeFloat)(void*, int, void*, int, int, void*, int, int) = nullptr;
    const char* (*versionStr)() = nullptr;
    // MG-4125: channel pressure (synth, channel, value) and key pressure (synth, channel, key, value). Required: every
    // FluidSynth 2 library has them, and a song's pressure is heard rather than dropped without a word.
    int (*channelPressure)(void*, int, int) = nullptr;
    int (*keyPressure)(void*, int, int, int) = nullptr;
    // MG-3544, optional: makes a channel a drum channel, so that a kit the SoundFont lacks becomes its standard kit. Without it
    // the drum bank is chosen all the same.
    int (*setChannelType)(void*, int, int) = nullptr;
    // Names of required entry points that are not bound (empty = complete).
    std::vector<std::string> missing() const;
};
// Exported symbol names the table binds, in table order.
const std::vector<std::string>& requiredFluidSymbols();
// Fills `api` from a symbol resolver (GetProcAddress in the loader, a map in tests). Unresolved entries stay null.
void bindFluidApi(FluidApi& api, const std::function<void*(const char*)>& resolve);
// Leading integer of a version string ("2.6.3" -> 2); -1 when absent.
int fluidMajorVersion(const std::string& version);
inline constexpr int kMinFluidMajor = 2;
inline constexpr int kFluidDrumChannelType = 1;  // CHANNEL_TYPE_DRUM of the FluidSynth API

struct FluidSynthConfig {
    std::string libraryPath;    // absolute path of the user-installed library (informational in the core)
    std::string soundFontPath;  // absolute path of the approved SoundFont
    double gain = 0.6;          // synth.gain, clamped to 0.05..2.0
    std::string soundFontLicence;  // MG-3522: the licence text of the approval that admitted the SoundFont; "" = unknown
};

struct SoundFontInfo { std::string path; std::uint64_t bytes = 0; std::string sha256; };
inline constexpr std::uint64_t kMaxSoundFontBytes = 1ull << 30;  // 1 GiB
// Checks existence, regular file, size 12..maxBytes and the RIFF "sfbk" header, then fingerprints the file.
// Errors: soundfont.missing, soundfont.invalid.
Result<SoundFontInfo> inspectSoundFont(const std::string& path, std::uint64_t maxBytes = kMaxSoundFontBytes);
// MG-3483: the SoundFont file's format version "<major>.<minor, two digits>" from the ifil field of its INFO list (read
// from the first 4096 bytes only), or "unknown" when the file cannot be read or has no such field. Never fails.
std::string soundFontFileVersion(const std::string& path);
// The approved manifest entry whose sha256 equals `sha256` (case-insensitive), or nullptr.
const SoundFontEntry* findApproval(const std::vector<SoundFontEntry>& manifest, const std::string& sha256);
// Loads the SoundFont into a throw-away synth (used before selecting the backend). Error: soundfont.load_failed.
Status probeSoundFont(const FluidApi& api, const std::string& soundFontPath);

class FluidSynthBackend : public SynthBackend {
public:
    FluidSynthBackend(std::shared_ptr<const FluidApi> api, FluidSynthConfig cfg, std::string soundFontSha256);
    // "fluidsynth-<version>/<SoundFont file name>#<first 12 hex of the SoundFont SHA-256>"
    std::string name() const override;
    // name() + "+own-channels" for a song whose tracks would change each other's sound on a shared channel: its render differs
    // from those made before MG-3544.
    std::string nameFor(const Composition& c, const audio::RenderOptions& opt) const override;
    bool available(std::string* why = nullptr) const override;
    // Same schedule as the oscillator (MG-097), mute/solo, channel program/bank, CC and pitch bend; reverb and chorus
    // off, one CPU core. MG-3544: tracks that would change each other's sound on one channel are played on channels
    // of their own, up to 256 in one synthesizer, and such a mix is turned down as a whole when it is too loud. Errors:
    // fluidsynth.unavailable, fluidsynth.settings_failed, fluidsynth.synth_failed, fluidsynth.too_many_sounds,
    // soundfont.load_failed, audio.bad_rate, audio.too_long.
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override;
    std::string version() const;
    std::string rendererVersion() const override { return version(); }  // MG-3483
    // MG-3522: the SoundFont's file name (no folder), its SHA-256 and the configured licence text; MG-3483: and the
    // file's format version (soundFontFileVersion).
    std::optional<SoundFontUse> soundFont() const override;
    const FluidSynthConfig& config() const { return cfg_; }

private:
    std::shared_ptr<const FluidApi> api_;
    FluidSynthConfig cfg_;
    std::string sha_;
};

// ---------------- instrument identity and preview ----------------
struct InstrumentIdentity {
    std::string instrumentSet;
    int channel = 0;
    int bank = 0;  // 128 on the GM percussion channel (index 9), else 0
    int program = 0;
    std::string str() const;
    bool operator==(const InstrumentIdentity&) const = default;
};
InstrumentIdentity instrumentIdentity(const SynthBackend& backend, const Track& track);

// Channels shared by tracks with different programs: a synthesizer that plays the MIDI file has one program per channel, so the
// last program change wins there. Reported (render report, studio) rather than silently ignored.
struct ChannelConflict { int channel = 0; std::vector<std::pair<StableId, int>> tracks; };  // (track id, program)
std::vector<ChannelConflict> channelProgramConflicts(const Composition& c);
// One sentence for the person about such tracks on a channel with notes; "" when there are none (MG-3546 amendment 001). The exported MIDI
// file is meant: render() gives every track its own sound (MG-3544).
std::string channelConflictText(const Composition& c);

enum class PreviewMode { Phrase, Excerpt };
struct PreviewRequest {
    StableId trackId = 0;
    PreviewMode mode = PreviewMode::Phrase;
    int programOverride = -1;  // -1 = the track's program
    double tempoBpm = 100.0;   // phrase mode
    int bars = 4;              // excerpt mode: the track's first N bars
};
// A one-track composition that auditions the track's instrument (same channel and program). Phrase: two bars, an
// ascending arpeggio (root, +4, +7, +12) then a held triad around the track's median pitch (role default when
// empty), velocity 90; drum channel: up to four of the track's most used keys (36/38/42 when empty). Excerpt: the
// track's own notes in its first `bars` bars at the composition tempo (phrase when that range is empty).
// Errors: preview.no_track, preview.bad_program.
Result<Composition> makeInstrumentPreview(const Composition& c, const PreviewRequest& r);

}  // namespace mg::exporter
