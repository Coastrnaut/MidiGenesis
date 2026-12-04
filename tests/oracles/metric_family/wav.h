// 16-bit PCM WAV reading and writing of the independent metric-family oracle (MG-843, R6-267). Standard C++20 only.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace oracle {

struct Pcm16 {
    int rate = 0;
    int channels = 0;
    std::vector<int> samples;  // interleaved
};

// Writes a canonical RIFF/WAVE file (fmt chunk PCM, 16 bits, little endian); throws on I/O failure.
void writeWav16(const std::string& path, const Pcm16& clip);
// Reads a 16-bit PCM RIFF/WAVE file (skips unknown chunks); throws naming the file on any problem.
Pcm16 readWav16(const std::string& path);

}  // namespace oracle
