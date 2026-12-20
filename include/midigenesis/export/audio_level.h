#pragma once
// MG-1658 (CAP-0237 AC-1): audio level per bar, the only audio energy measure research defined. RMS of the offline
// FluidSynth render (approved SoundFont) per bar in dBFS, floored at -96, with the SoundFont and render settings it
// came from. It describes this render's loudness: "audio level of this render, not listener energy". Qt-free (mg_core).
// Contract: specs/1658-mg-1658-studio-window-musician-create-part-1-of-2/contracts/audio-level.md.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

inline constexpr const char* kAudioLevelCaption = "audio level of this render, not listener energy";
inline constexpr double kAudioLevelFloorDbfs = -96.0;

struct BarAudioLevel {
    int bar = 0;  // 0-based
    double dbfs = kAudioLevelFloorDbfs;
    bool silent = true;
};

struct AudioLevelMeasurement {
    std::string backend;
    SoundFontUse soundFont;
    audio::RenderOptions options;
    std::vector<BarAudioLevel> bars;
    // "Render: <backend>; SoundFont <name> (<sha256 first 12>); <rate> Hz; master gain <g>; limiter on|off; tail <t> s;
    // all tracks"
    std::string settingsText() const;
};

// The song's bars: 0 .. max(last bar holding a note, end of the last section) - 1.
int audioLevelBarCount(const Composition& song);
// Per-bar RMS over all channels between the bar's start and end time on the song's tempo map.
std::vector<BarAudioLevel> barAudioLevels(const Composition& song, const audio::Buffer& render);
// Errors: audio_level.no_soundfont (backend unavailable or plays no SoundFont; nothing rendered),
// audio_level.render_failed. Renders with respectMute = false (all tracks).
Result<AudioLevelMeasurement> measureAudioLevel(const Composition& song, const SynthBackend& backend, audio::RenderOptions options = {});

}  // namespace mg::exporter
