// RIFF/WAVE reader of the independent file-format oracles (MG-861, R6-286). Standard C++20 only; written from the
// RIFF chunk structure, not from the product's WAV writer (independence rule).
#pragma once

#include <cstdint>
#include <string>

namespace oracle {

struct WavInfo {
    int formatTag = 0;
    int channels = 0;
    std::int64_t rate = 0;
    int blockAlign = 0;
    int bits = 0;
    std::size_t dataOffset = 0;
    std::int64_t dataSize = 0;
    bool hasFmt = false;
    bool hasData = false;
};

// Walks the chunks (odd sizes padded); throws std::runtime_error("not a RIFF/WAVE file") on a bad header.
WavInfo readWavHeader(const std::string& bytes);

// The Python `wave` module view: PCM (or extensible) format required, sample width (bits + 7) / 8,
// frames = data size / (channels x sample width). Throws std::runtime_error on an unsupported or incomplete file.
struct WaveModuleView {
    int channels = 0;
    int sampleWidth = 0;
    std::int64_t rate = 0;
    std::int64_t frames = 0;
    std::size_t dataOffset = 0;
};
WaveModuleView waveModuleView(const std::string& bytes);

}  // namespace oracle
