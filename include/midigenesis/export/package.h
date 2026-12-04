#pragma once
// Rendering and production export (MG-097, MG-098, MG-100..MG-104, MG-106). Pure C++20.
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/generators/song.h"

namespace mg::exporter {

// ---------------- MG-097 synth abstraction ----------------
struct ScheduledEvent { std::size_t sample; bool noteOn; int channel; int pitch; int velocity; StableId note; };
// Sample-accurate schedule of note on/off events (note-off before note-on at equal samples; every on has an off).
std::vector<ScheduledEvent> schedule(const Composition& c, int sampleRate);
class SynthBackend {
public:
    virtual ~SynthBackend() = default;
    virtual std::string name() const = 0;
    virtual bool available(std::string* why = nullptr) const = 0;
    virtual Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const = 0;
};
class OscillatorBackend : public SynthBackend {
public:
    std::string name() const override { return audio::kInstrumentSetId; }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override { return audio::render(c, opt); }
};

// ---------------- MG-098 SoundFont / FluidSynth gate ----------------
struct SoundFontEntry { std::string name, file, license, sha256; bool approved = false; std::string approver; };
Result<std::vector<SoundFontEntry>> parseSoundFontManifest(const std::string& json);
// FluidSynth backend is only constructible when the library is present AND an approved SoundFont exists.
// MidiGenesis does not bundle or download FluidSynth or any SoundFont. The real selection with a run-time loaded
// library is qt::resolveBackend (MG-294, midigenesis/export/fluidsynth.h); this core-only helper always falls back.
struct BackendChoice { std::unique_ptr<SynthBackend> backend; std::string reason; };
BackendChoice chooseBackend(const std::vector<SoundFontEntry>& soundfonts, bool fluidsynthLibraryPresent);

// ---------------- MG-100 WAV render ----------------
struct WavReport { std::string path; int sampleRate; double seconds; double peakDbfs; std::size_t clippedSamples; std::string instrumentSet; };
Result<WavReport> renderWav(const Composition& c, const std::string& path, const audio::RenderOptions& opt = {}, const SynthBackend* backend = nullptr);

// ---------------- MG-101 MIDI package ----------------
struct Variation { std::string name; TrackRole role; std::string strategy; };
std::vector<Variation> defaultVariations();
// Alternative versions regenerate one role with a different strategy and seed (other tracks unchanged).
Result<Composition> makeVariation(const Composition& base, const Variation& v, std::uint64_t seed);
std::string safeFileName(const std::string& raw);  // no path separators, reserved names or traversal

// ---------------- MG-102 MusicXML ----------------
struct MusicXmlReport { std::string xml; std::vector<std::string> unsupported; int parts = 0; int measures = 0; };
Result<MusicXmlReport> toMusicXml(const Composition& c);
// Structural check against the MusicXML partwise element order this exporter relies on (not a substitute for XSD).
std::vector<std::string> checkMusicXmlStructure(const std::string& xml);

// ---------------- MG-103 production bundle ----------------
struct BundleOptions { bool renderAudio = true; bool includeVariations = true; bool includeMusicXml = true; audio::RenderOptions audio; std::uint64_t variationSeed = 99;
                       std::string failAfterFile;  // test hook: simulate a failure after writing this file
                       analysis::WeightProfile weights;
                       const SynthBackend* audioBackend = nullptr; };  // MG-294: nullptr = original oscillator
// musicXmlUnsupported: the MusicXML fidelity report (MusicXmlReport::unsupported) of score.musicxml, also written to
// quality_report.json as musicxmlUnsupported; empty when no MusicXML was written. midiRewritten: SmfExportReport::describe()
// of full_composition.mid, one line per same-key overlap the SMF v2 writer rewrote (research mismatch item 10, never
// silent; the per-track files carry the same notes). Callers show or log both.
struct BundleResult { std::string directory; std::vector<std::string> files; std::string manifestSha256; std::vector<std::string> musicXmlUnsupported;
                      std::vector<std::string> midiRewritten; };
Result<BundleResult> exportBundle(const Composition& c, const gen::ComposeRequest* request, const std::string& parentDir, const std::string& name, const BundleOptions& opt);

// ---------------- MG-106 reproducibility ----------------
Json requestToJson(const gen::ComposeRequest& r);
gen::ComposeRequest requestFromJson(const Json& j);
Json reproducibilityManifest(const Composition& c, const gen::ComposeRequest* request, const std::map<std::string, std::string>& environment = {});
struct ReproCheck { bool deterministic = false; bool identical = false; std::string reason; std::vector<std::string> missingAssets; };
ReproCheck reproduce(const Json& manifest, const std::string& expectedMidiSha256);

}  // namespace mg::exporter
