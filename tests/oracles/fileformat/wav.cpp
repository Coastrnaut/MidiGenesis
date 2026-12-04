// RIFF/WAVE reader (MG-861, R6-286). Standard C++20 only; see wav.h.
#include "wav.h"

#include <stdexcept>

namespace oracle {
namespace {

std::uint32_t le32(const std::string& b, std::size_t i) {
    auto c = [&](std::size_t k) { return std::uint32_t(static_cast<unsigned char>(b[i + k])); };
    return c(0) | (c(1) << 8) | (c(2) << 16) | (c(3) << 24);
}
std::uint32_t le16(const std::string& b, std::size_t i) {
    return std::uint32_t(static_cast<unsigned char>(b[i])) | (std::uint32_t(static_cast<unsigned char>(b[i + 1])) << 8);
}

}  // namespace

WavInfo readWavHeader(const std::string& b) {
    if (b.size() < 12 || b.compare(0, 4, "RIFF") != 0 || b.compare(8, 4, "WAVE") != 0)
        throw std::runtime_error("not a RIFF/WAVE file");
    WavInfo w;
    std::size_t pos = 12;
    while (pos + 8 <= b.size()) {
        std::string cid = b.substr(pos, 4);
        std::uint32_t clen = le32(b, pos + 4);
        if (cid == "fmt ") {
            if (clen < 16 || pos + 8 + 16 > b.size()) throw std::runtime_error("unpack requires a buffer of 16 bytes");
            std::size_t p = pos + 8;
            w.formatTag = static_cast<int>(le16(b, p));
            w.channels = static_cast<int>(le16(b, p + 2));
            w.rate = le32(b, p + 4);
            w.blockAlign = static_cast<int>(le16(b, p + 12));
            w.bits = static_cast<int>(le16(b, p + 14));
            w.hasFmt = true;
        } else if (cid == "data") {
            w.dataOffset = pos + 8;
            w.dataSize = clen;
            w.hasData = true;
        }
        pos += 8 + std::size_t(clen) + (clen & 1);
    }
    return w;
}

WaveModuleView waveModuleView(const std::string& b) {
    WavInfo w = readWavHeader(b);
    if (!w.hasFmt) throw std::runtime_error("fmt chunk and/or data chunk missing");
    if (w.formatTag != 1 && w.formatTag != 0xFFFE) throw std::runtime_error("unknown format: " + std::to_string(w.formatTag));
    if (!w.hasData) throw std::runtime_error("fmt chunk and/or data chunk missing");
    WaveModuleView v;
    v.channels = w.channels;
    v.sampleWidth = (w.bits + 7) / 8;
    v.rate = w.rate;
    if (v.channels <= 0 || v.sampleWidth <= 0) throw std::runtime_error("bad # of channels or sample width");
    v.frames = w.dataSize / (static_cast<std::int64_t>(v.channels) * v.sampleWidth);
    v.dataOffset = w.dataOffset;
    return v;
}

}  // namespace oracle
