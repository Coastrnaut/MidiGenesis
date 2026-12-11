#pragma once
// MG-1140 (Round 8, b5 sections 5.1-5.4): ITU-R BS.1770-5 Annex 1 integrated loudness, logged per listening excerpt.
// K-weighting: two biquads per channel (high shelf, then RLB high-pass) in double precision with zero initial state;
// coefficients re-designed at the given rate from libebur128's published prototype constants (MIT, constants and the
// standard bilinear formula only, no code copied). 400 ms blocks every 100 ms (whole blocks only), absolute gate
// l > -70 LKFS, relative gate 10 LU below the mean energy of the absolutely gated blocks (both strict), energies
// averaged, -0.691 offset. Channel weights 1.0 (mono or stereo front channels only). Qt-free, no I/O.
// Scope (BS.1770-5 p. 7): not a measure of the subjective loudness of pure tones; the tone tests are mechanical checks.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace mg::audio::bs1770 {

struct Biquad {
    double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0;  // a0 normalised to 1
};
struct KWeighting {
    Biquad shelf;     // stage 1
    Biquad highpass;  // stage 2
};

// Prototype constants (b5 section 5.3, libebur128 ebur128.c).
inline constexpr double kShelfF0 = 1681.974450955533;
inline constexpr double kShelfGainDb = 3.999843853973347;
inline constexpr double kShelfQ = 0.7071752369554196;
inline constexpr double kShelfVbExponent = 0.4996667741545416;
inline constexpr double kHighpassF0 = 38.13547087602444;
inline constexpr double kHighpassQ = 0.5003270373238773;

KWeighting kWeighting(double sampleRate);

struct Loudness {
    std::optional<double> lufs;  // none when no block passes the gates (or no whole block exists)
    std::size_t blocksTotal = 0;
    std::size_t blocksKept = 0;
};

// Interleaved samples in [-1, 1]; channels 1 or 2 (weights 1.0).
Loudness integratedLoudness(const float* interleaved, std::size_t frames, int channels, int sampleRate);
Loudness integratedLoudness(const std::vector<float>& interleaved, int channels, int sampleRate);
// Decoded 16-bit PCM, each sample read as sample / 32768.0 (b5 5.1: what the listener hears).
Loudness integratedLoudnessPcm16(const std::int16_t* interleaved, std::size_t frames, int channels, int sampleRate);

// b5 5.1 / FR-013: |a - b| (none when either side is undefined) and the pair flag (difference > 1.0 LU strictly,
// or either side undefined).
struct PairLoudness {
    std::optional<double> diffLu;
    bool flag = false;
};
PairLoudness pairLoudness(const std::optional<double>& a, const std::optional<double>& b, double thresholdLu = 1.0);

}  // namespace mg::audio::bs1770
