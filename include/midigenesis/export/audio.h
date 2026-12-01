#pragma once
// Original offline synthesizer, WAV I/O and audio descriptors (used by MG-092, formalized in MG-097/MG-100).
// The synth is a deliberately simple, fully original oscillator engine: no samples, SoundFonts or third-party code.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::audio {

struct RenderOptions {
    int sampleRate = 44100;
    double tailSeconds = 1.0;     // release tail after the last note
    double masterGain = 0.25;
    bool limiter = true;          // soft limiter prevents clipping
    double maxSeconds = 1800.0;   // render bound
    bool respectMute = true;      // muted tracks silent; solo respected
};
struct Buffer {
    int sampleRate = 44100;
    int channels = 2;
    std::vector<float> samples;   // interleaved
    std::size_t frames() const { return channels ? samples.size() / static_cast<std::size_t>(channels) : 0; }
    double seconds() const { return sampleRate ? double(frames()) / sampleRate : 0.0; }
};
// Instrument set identifier recorded with every render so comparisons use the same sounds.
inline constexpr const char* kInstrumentSetId = "midigenesis-osc-v1";

Result<Buffer> render(const Composition& c, const RenderOptions& opt = {});
// MG-519: total frames of render() (errors audio.bad_rate, audio.too_long) and an exact slice of it: frames
// [first, first + count) are sample-identical to the same frames of render(). count = kToEnd renders to the end.
inline constexpr std::size_t kToEnd = static_cast<std::size_t>(-1);
Result<std::size_t> renderFrames(const Composition& c, const RenderOptions& opt = {});
Result<Buffer> renderRegion(const Composition& c, const RenderOptions& opt, std::size_t first, std::size_t count);

// 16-bit PCM WAV (RIFF) writer/reader.
std::vector<std::uint8_t> encodeWav16(const Buffer& b);
struct WavInfo { int sampleRate; int channels; int bitsPerSample; std::size_t frames; double seconds; };
Result<WavInfo> parseWav(const std::vector<std::uint8_t>& bytes);

struct Descriptors {
    std::vector<double> onsetsSeconds;  // spectral-flux-free energy-rise onset detection
    double rmsDbfs = -120.0;
    double peakDbfs = -120.0;
    std::size_t clippedSamples = 0;     // |x| >= 0.999
    std::vector<double> loudnessDbfs;   // RMS per 100 ms window
    std::string instrumentSet = kInstrumentSetId;
};
Descriptors describe(const Buffer& b);

}  // namespace mg::audio
