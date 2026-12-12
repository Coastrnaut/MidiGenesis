// MG-1387: see ab_loudness.h.
#include "midigenesis/export/ab_loudness.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/loudness_bs1770.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace {
namespace fs = std::filesystem;

constexpr std::size_t kWavHeaderBytes = 44;  // audio::encodeWav16
constexpr double kCloseEnoughLu = 0.05;
constexpr int kRounds = 3;  // a gain moves quiet blocks over the standard's gates, so one step may miss a little

audio::Buffer turnedDown(const audio::Buffer& in, double gainDb) {
    audio::Buffer out = in;
    const double factor = std::pow(10.0, gainDb / 20.0);
    for (float& s : out.samples) s = static_cast<float>(double(s) * factor);
    return out;
}

// The finished file waits beside its target; `previous` holds the file that was there before.
struct Staged {
    fs::path target, fresh, previous;
    bool hadPrevious = false, placed = false;
};

Staged staged(const std::string& path) {
    Staged s;
    s.target = pathFromUtf8(path);
    s.fresh = pathFromUtf8(path + ".new-part");
    s.previous = pathFromUtf8(path + ".old-part");
    return s;
}

bool place(Staged& s) {
    std::error_code ec;
    if (fs::exists(s.target, ec)) {
        fs::rename(s.target, s.previous, ec);
        if (ec) return false;
        s.hadPrevious = true;
    }
    fs::rename(s.fresh, s.target, ec);
    s.placed = !ec;
    return s.placed;
}

void undo(const Staged& s) {
    std::error_code ec;
    if (s.placed) fs::remove(s.target, ec);
    if (s.hadPrevious) fs::rename(s.previous, s.target, ec);
    fs::remove(s.fresh, ec);
}
}  // namespace

std::optional<double> loudnessAsWritten(const audio::Buffer& buffer) {
    const std::vector<std::uint8_t> wav = audio::encodeWav16(buffer);
    std::vector<std::int16_t> pcm(buffer.samples.size());
    for (std::size_t i = 0; i < pcm.size(); ++i) {
        const std::size_t at = kWavHeaderBytes + 2 * i;
        pcm[i] = static_cast<std::int16_t>(static_cast<std::uint16_t>(wav[at] | (wav[at + 1] << 8)));
    }
    return audio::bs1770::integratedLoudnessPcm16(pcm.data(), buffer.frames(), buffer.channels, buffer.sampleRate).lufs;
}

Result<AbLoudness> matchAbLoudness(audio::Buffer& a, audio::Buffer& b, bool match) {
    using R = Result<AbLoudness>;
    AbLoudness out;
    out.a.lufsBefore = out.a.lufsAfter = loudnessAsWritten(a);
    out.b.lufsBefore = out.b.lufsAfter = loudnessAsWritten(b);
    const auto measureDifference = [&] {
        out.differenceLu.reset();
        if (out.a.lufsAfter && out.b.lufsAfter) out.differenceLu = std::abs(*out.a.lufsAfter - *out.b.lufsAfter);
    };
    measureDifference();
    if (!match) return out;
    if (!out.differenceLu)
        return R::fail("audio.ab_loudness_unmeasurable", std::string("side ") + (!out.a.lufsBefore ? "A" : "B") +
                                                             " has no measurable loudness (silent or shorter than 0.4 s); nothing to match");
    const bool aLouder = *out.a.lufsBefore > *out.b.lufsBefore;
    AbLoudnessSide& loud = aLouder ? out.a : out.b;
    const double target = aLouder ? *out.b.lufsBefore : *out.a.lufsBefore;
    const audio::Buffer& original = aLouder ? a : b;
    audio::Buffer adjusted = original;
    for (int round = 0; round < kRounds && out.differenceLu && *out.differenceLu > kCloseEnoughLu; ++round) {
        loud.gainDb = std::min(0.0, loud.gainDb - (*loud.lufsAfter - target));
        adjusted = turnedDown(original, loud.gainDb);
        loud.lufsAfter = loudnessAsWritten(adjusted);
        measureDifference();
    }
    if (!out.differenceLu || *out.differenceLu > kAbLoudnessToleranceLu)
        return R::fail("audio.ab_loudness_not_reached", std::string("side ") + (aLouder ? "A" : "B") +
                                                            " could not be brought within 0.5 LU of the other side; nothing was changed");
    if (loud.gainDb < 0.0) (aLouder ? a : b) = std::move(adjusted);
    out.matched = true;
    return out;
}

Result<AbLoudness> renderAbPair(const Composition& a, const Composition& b, const std::string& pathA, const std::string& pathB, bool match) {
    auto bufferA = audio::render(a);
    if (!bufferA) return bufferA.error();
    auto bufferB = audio::render(b);
    if (!bufferB) return bufferB.error();
    auto pair = matchAbLoudness(bufferA.value(), bufferB.value(), match);
    if (!pair) return pair.error();

    Staged first = staged(pathA), second = staged(pathB);
    Status written = midi::writeFileAtomic(pathToUtf8(first.fresh), audio::encodeWav16(bufferA.value()));
    if (written) written = midi::writeFileAtomic(pathToUtf8(second.fresh), audio::encodeWav16(bufferB.value()));
    if (written && (!place(first) || !place(second)))
        written = Status::fail("io.write", "cannot write " + (first.placed ? pathB : pathA) + "; neither file was changed");
    if (!written) {
        undo(second);
        undo(first);
        return written.error();
    }
    std::error_code ec;
    fs::remove(first.previous, ec);
    fs::remove(second.previous, ec);
    return pair;
}

}  // namespace mg::exporter
