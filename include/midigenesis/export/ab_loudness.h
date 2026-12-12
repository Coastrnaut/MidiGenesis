#pragma once
// MG-1387: two versions rendered for a fair A/B comparison. Contract:
// specs/1387-mg-1387-a-b-player-musician-measure-part-3/contracts/render-ab.md. Loudness is the integrated loudness of
// ITU-R BS.1770-5 (loudness_bs1770.h), measured on the 16-bit samples a file holds. Matching turns the louder side down,
// never a side up, so it cannot clip. Part of mg_core: no Qt, no network, no audio device.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

inline constexpr double kAbLoudnessToleranceLu = 0.5;  // largest difference of a matched pair

struct AbLoudnessSide {
    std::optional<double> lufsBefore;  // none: no measurable loudness (silent or shorter than 0.4 s)
    double gainDb = 0.0;               // 0 or below
    std::optional<double> lufsAfter;
};
struct AbLoudness {
    bool matched = false;
    AbLoudnessSide a, b;
    std::optional<double> differenceLu;  // |A - B| after the gain; none when a side has no measurable loudness
    std::vector<std::string> notes;      // renderAbPair: earlier files that could not be deleted, with their place
};

// Integrated loudness of the 16-bit samples audio::encodeWav16 writes for `buffer`.
std::optional<double> loudnessAsWritten(const audio::Buffer& buffer);

// Measures both sides. With `match` the louder side is turned down until both measure the same, and both are measured
// again afterwards; at most one gain differs from 0. Without `match` neither buffer changes.
// Errors, with both buffers unchanged: audio.ab_loudness_unmeasurable (names the side), audio.ab_loudness_not_reached
// (still more than kAbLoudnessToleranceLu apart after the gain).
Result<AbLoudness> matchAbLoudness(audio::Buffer& a, audio::Buffer& b, bool match);

// Renders both songs with the built-in instruments and writes two WAV files: both, or none and any file that was there
// before is kept. Without `match` each file equals renderWav of that song byte for byte. The songs are only read.
// While the files change places an earlier file waits as "<path>.old-part". When it cannot be put back, the error
// message says where it is. `beforeSecond` is a test hook, called when the first file is in place and the second is not.
// Errors before rendering: audio.ab_same_file (both paths name one file), audio.ab_target (a folder, a link or a working
// ending), audio.ab_leftover (a working name is taken; never overwritten), io.* (a folder cannot be written). Later:
// those of audio::render, of matchAbLoudness and of writing a file (io.*).
Result<AbLoudness> renderAbPair(const Composition& a, const Composition& b, const std::string& pathA, const std::string& pathB, bool match,
                                const std::function<void()>& beforeSecond = {});

}  // namespace mg::exporter
