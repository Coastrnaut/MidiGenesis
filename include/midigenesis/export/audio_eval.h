#pragma once
// MG-2313 (extends MG-092): per-track render report and a labelled, loudness-matched A/B. The report renders each
// unmuted track alone with the caller's options and the same instrument set and names every silent and clipped track;
// the A/B lowers the louder of two renders to the quieter one's RMS and shows both labels. Measurements only: the
// comparison is labelled (not blind) and equal loudness is no quality judgement. render() and describe() are unchanged.
// See specs/2313-mg-2313-extends-mg-092-audio-evaluation. Pure C++20, no Qt.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::audio {

inline constexpr double kSilentDbfs = -60.0;  // peak (track report) or RMS (A/B) at or below this is silent

struct TrackRenderLine {
    StableId track = 0;
    std::string name;
    std::string status;  // "ok" | "silent" | "clipped" | "muted"
    double peakDbfs = -120.0, rmsDbfs = -120.0;
    std::size_t clippedSamples = 0;
};
// One line per track in song order. Errors from render() pass through.
Result<std::vector<TrackRenderLine>> trackRenderReport(const Composition& song, const RenderOptions& opt = {});
// "<name>: <status> (peak <p> dBFS, RMS <r> dBFS[, <n> clipped samples])" per line, then
// "silent: <names|none>; clipped: <names|none>".
std::vector<std::string> trackRenderReportText(const std::vector<TrackRenderLine>& lines);

struct AbSide {
    std::string label;
    double gainDb = 0.0;  // <= 0: only the louder side is lowered
    double rmsBeforeDbfs = -120.0, rmsAfterDbfs = -120.0;
    Buffer audio;
};
struct LabelledAB {
    AbSide a, b;
    double matchedRmsDbfs = -120.0;
    std::vector<std::string> text;  // the no-claim line, then one line per side
};
inline constexpr const char* kAbNotice = "labelled comparison, not blind; equal loudness is not a quality judgement";
// Errors: ab.bad_label (empty or equal labels), ab.format_mismatch (sample rate or channels differ), ab.silent (RMS at
// or below kSilentDbfs; names the side).
Result<LabelledAB> matchLoudnessAB(const Buffer& a, const std::string& labelA, const Buffer& b, const std::string& labelB);

}  // namespace mg::audio
