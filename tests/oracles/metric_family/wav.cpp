// 16-bit PCM WAV reading and writing of the independent metric-family oracle (MG-843, R6-267). Standard C++20 only.
#include "wav.h"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace oracle {

namespace {
void put16(std::string& b, unsigned v) {
    b += static_cast<char>(v & 0xFF);
    b += static_cast<char>((v >> 8) & 0xFF);
}
void put32(std::string& b, std::uint32_t v) {
    for (int k = 0; k < 4; ++k) b += static_cast<char>((v >> (8 * k)) & 0xFF);
}
std::uint32_t get32(const std::vector<unsigned char>& b, std::size_t p) {
    return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p + 1]) << 8) |
           (static_cast<std::uint32_t>(b[p + 2]) << 16) | (static_cast<std::uint32_t>(b[p + 3]) << 24);
}
unsigned get16(const std::vector<unsigned char>& b, std::size_t p) {
    return static_cast<unsigned>(b[p]) | (static_cast<unsigned>(b[p + 1]) << 8);
}
}  // namespace

void writeWav16(const std::string& path, const Pcm16& clip) {
    std::string data;
    data.reserve(clip.samples.size() * 2);
    for (int s : clip.samples) put16(data, static_cast<unsigned>(static_cast<std::uint16_t>(static_cast<std::int16_t>(s))));
    std::string b = "RIFF";
    put32(b, static_cast<std::uint32_t>(36 + data.size()));
    b += "WAVEfmt ";
    put32(b, 16);
    put16(b, 1);
    put16(b, static_cast<unsigned>(clip.channels));
    put32(b, static_cast<std::uint32_t>(clip.rate));
    put32(b, static_cast<std::uint32_t>(clip.rate * clip.channels * 2));
    put16(b, static_cast<unsigned>(clip.channels * 2));
    put16(b, 16);
    b += "data";
    put32(b, static_cast<std::uint32_t>(data.size()));
    b += data;
    std::ofstream out(path, std::ios::binary);
    out << b;
    if (!out) throw std::runtime_error("cannot write " + path);
}

Pcm16 readWav16(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + path);
    std::vector<unsigned char> b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto bad = [&](const char* why) { return std::runtime_error(path + ": " + why); };
    if (b.size() < 12 || std::string(b.begin(), b.begin() + 4) != "RIFF" || std::string(b.begin() + 8, b.begin() + 12) != "WAVE")
        throw bad("not a RIFF/WAVE file");
    Pcm16 clip;
    bool fmt = false;
    std::size_t p = 12;
    while (p + 8 <= b.size()) {
        std::string id(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + 4));
        std::uint32_t len = get32(b, p + 4);
        std::size_t body = p + 8;
        if (body + len > b.size()) throw bad("truncated chunk");
        if (id == "fmt ") {
            if (len < 16 || get16(b, body) != 1 || get16(b, body + 14) != 16) throw bad("not 16-bit PCM");
            clip.channels = static_cast<int>(get16(b, body + 2));
            clip.rate = static_cast<int>(get32(b, body + 4));
            fmt = true;
        } else if (id == "data") {
            if (!fmt) throw bad("data before fmt");
            clip.samples.reserve(len / 2);
            for (std::size_t k = 0; k + 1 < len; k += 2)
                clip.samples.push_back(static_cast<std::int16_t>(static_cast<std::uint16_t>(get16(b, body + k))));
            return clip;
        }
        p = body + len + (len & 1u);
    }
    throw bad("no data chunk");
}

}  // namespace oracle
