// MG-919 (Round 7 G3): the E59 trivial controls (header midigenesis/generators/lab_controls.h), following
// scripts/experiments/e59/analysis.py shape, triad and make_control line for line.
#include "midigenesis/generators/lab_controls.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "midigenesis/core/random.h"

namespace mg::gen::lab {

namespace {

constexpr std::int64_t kPpq = 480;
constexpr std::array<int, 7> kScale = {0, 2, 4, 5, 7, 9, 11};  // C major

std::array<std::int64_t, 3> triad(std::int64_t degree, std::int64_t base = 60) {
    std::array<std::int64_t, 3> out{};
    for (int k = 0; k < 3; ++k) {
        const std::int64_t d = degree + 2 * k;
        out[static_cast<std::size_t>(k)] = base + kScale[static_cast<std::size_t>(d % 7)] + 12 * (d / 7);
    }
    return out;
}

}  // namespace

std::optional<ControlKind> controlKindFromName(const std::string& n) {
    if (n == "constant") return ControlKind::Constant;
    if (n == "arpeggio") return ControlKind::Arpeggio;
    if (n == "random") return ControlKind::Random;
    return std::nullopt;
}

const char* controlKindName(ControlKind k) {
    switch (k) {
        case ControlKind::Constant: return "constant";
        case ControlKind::Arpeggio: return "arpeggio";
        case ControlKind::Random: return "random";
    }
    return "constant";
}

ControlShape controlShape(const midi::doc::Doc& song) {
    ControlShape s;
    std::int64_t maxEnd = 0;
    bool any = false;
    for (const auto& n : midi::doc::notes(song)) {
        const std::int64_t end = n[1] + n[3];
        maxEnd = any ? std::max(maxEnd, end) : end;
        any = true;
    }
    const auto tm = midi::doc::tempoMap(song);
    if (!tm.empty()) s.tempoUsec = tm[0][1];
    const auto mm = midi::doc::metreMap(song);
    if (!mm.empty()) {
        s.num = static_cast<int>(mm[0][1]);
        s.den = static_cast<int>(mm[0][2]);
    }
    const double barQ = static_cast<double>(s.num) * 4.0 / static_cast<double>(s.den);
    const double end = any ? static_cast<double>(maxEnd) : 1.0;
    s.quarters = std::ceil(end / static_cast<double>(song.ppq) / barQ) * barQ;
    s.bars = barQ != 0.0 ? s.quarters / barQ : 0.0;
    return s;
}

Result<std::vector<midi::doc::ControlNote>> controlNotes(ControlKind kind, const ControlShape& shp, std::uint64_t seed) {
    using R = Result<std::vector<midi::doc::ControlNote>>;
    if (shp.num < 1 || shp.den < 1 || shp.den > kPpq * 4)
        return R::fail("lab.control.metre", "a control needs a metre numerator of at least 1 and a denominator from 1 to 1920");
    RandomStream rng(seed);
    const auto total = static_cast<std::int64_t>(shp.quarters * static_cast<double>(kPpq));
    const std::int64_t beat = kPpq * 4 / shp.den, bar = beat * shp.num, eighth = kPpq / 2;
    std::vector<midi::doc::ControlNote> out;
    if (kind == ControlKind::Constant) {
        const auto chord = triad(static_cast<std::int64_t>(rng.below(7)));
        for (std::int64_t t = 0; t < total; t += beat)
            for (auto p : chord) out.push_back({t, p, beat, 80});
    } else if (kind == ControlKind::Arpeggio) {
        const auto start = static_cast<std::int64_t>(rng.below(7));
        std::array<std::array<std::int64_t, 3>, 4> cycle{};
        const std::array<std::int64_t, 4> offs = {0, 5, 3, 4};
        for (std::size_t i = 0; i < 4; ++i) cycle[i] = triad((start + offs[i]) % 7);
        const std::array<std::size_t, 4> idx = {0, 1, 2, 1};
        for (std::int64_t t = 0; t < total; t += eighth)
            out.push_back({t, cycle[static_cast<std::size_t>((t / bar) % 4)][idx[static_cast<std::size_t>((t / eighth) % 4)]], eighth, 80});
    } else {
        for (std::int64_t t = 0; t < total; t += eighth) {
            const auto pitch = 36 + static_cast<std::int64_t>(rng.below(61));
            const auto dur = std::min((1 + static_cast<std::int64_t>(rng.below(4))) * eighth, total - t);
            const auto vel = 40 + static_cast<std::int64_t>(rng.below(71));
            out.push_back({t, pitch, dur, vel});
        }
    }
    return out;
}

Result<std::vector<std::uint8_t>> controlSmf(ControlKind kind, const ControlShape& shape, std::uint64_t seed) {
    auto notes = controlNotes(kind, shape, seed);
    if (!notes) return notes.error();
    return midi::doc::writeControl(shape.tempoUsec, shape.num, shape.den, notes.value());
}

}  // namespace mg::gen::lab
