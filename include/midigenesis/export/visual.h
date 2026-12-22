#pragma once
// Visual interchange (MG-130) and audiovisual export (MG-131). Pure C++20, no Qt, no external visualizer.
// Exports MIDI-derived tempo, beat, section, onset and energy metadata as a versioned JSON document that a
// visualizer (e.g. a VisualCore or projectM adapter) can consume. No video is encoded and no real
// VisualCore/projectM integration is performed by this module.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

inline constexpr const char* kVisualSchema = "midigenesis.visual-events";
inline constexpr int kVisualSchemaVersion = 1;
inline constexpr const char* kAvManifestSchema = "midigenesis.av-manifest";
inline constexpr int kAvManifestVersion = 1;

// Builds the versioned interchange document. Every time value is derived from the composition TimeMap
// (tick -> seconds), i.e. the same conversion the offline audio renderer uses for note starts.
// Energy is one value per beat in [0, 1]: sum of onset velocities (audible tracks) normalized by the maximum.
Json visualEvents(const Composition& c);

struct VisualEventsSummary {
    int version = 0;
    int ppq = 0;
    double durationSeconds = 0.0;
    std::size_t tempoChanges = 0;
    std::size_t beats = 0;
    std::size_t sections = 0;
    std::size_t tracks = 0;
    std::size_t onsets = 0;
};
// Validates an interchange document: schema id, exact supported version (unknown versions refused),
// required fields, monotonic times, energy range and onset bounds.
Result<VisualEventsSummary> validateVisualEvents(const Json& doc);

struct AvOptions {
    audio::RenderOptions audio;
    std::string failAfterFile;  // test hook: simulate a failure after writing this file (output must not appear)
    // MG-2973 test hook: delay the rendered audio by this many silent frames (negative = 0) to plant a misalignment;
    // no command sets it, and 0 leaves every byte unchanged.
    int delayFramesForTest = 0;
};
struct AlignmentPoint {
    std::string kind;   // "first_onset" or "section_start"
    std::string label;
    Tick tick = 0;
    double seconds = 0.0;
    std::size_t sample = 0;  // round(seconds * sampleRate)
};
struct AvResult {
    std::string directory;
    std::vector<std::string> files;  // relative names, sorted
    std::vector<AlignmentPoint> alignment;
    double firstOnsetErrorSamples = 0.0;  // |first non-silent rendered frame - declared sample|
    std::string manifestSha256;
};
// Writes <parentDir>/<name>/{composition.mid, preview.wav, visual_events.json, av_manifest.json} atomically
// (staged directory renamed on success). Fails if the target exists or the name is not a plain file name.
Result<AvResult> exportAudiovisual(const Composition& c, const std::string& parentDir, const std::string& name, const AvOptions& opt = {});

}  // namespace mg::exporter
