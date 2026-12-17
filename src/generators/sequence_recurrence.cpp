// MG-3643 recurrence by transposed sequence, variety-safe (see sequence_recurrence.h and
// specs/3643-mg-3643-recurrence-sequence-operator). Qt-free, deterministic; ordered containers only.
#include "midigenesis/generators/sequence_recurrence.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <set>
#include <string>

#include "strategy_support.h"

namespace mg::gen::seqrec {

namespace {
using detail::addStrategy;
using detail::makeInfo;
using V = std::vector<Note>;

constexpr int kCellNotes = 5;
constexpr int kMaxCellSpan = 7;    // degrees between the cell's lowest and highest note
constexpr int kNearTarget = 2;     // semitones an exact statement may sit from its tonal target
constexpr int kPatterns = 4096;    // 8 signed steps (+-1..4 degrees) for each of the 4 intervals

struct Params {
    int step = 1, dir = -1, statements = 4, beats = 4, variety = 3;
};

Params paramsOf(const StrategyInput& in) {
    Params p;
    p.step = static_cast<int>(in.param("seq_step"));
    p.dir = in.param("ascending") >= 0.5 ? 1 : -1;
    p.statements = static_cast<int>(in.param("statements"));
    p.beats = static_cast<int>(in.param("statement_beats"));
    p.variety = static_cast<int>(in.param("variety"));
    return p;
}

int pitchAt(const StrategyInput& in, int degree) { return theory::degreeToPitch(degree, in.ctx.key.tonic, in.ctx.scale()); }

std::vector<int> cellFromPattern(int pattern) {
    std::vector<int> cell{0};
    for (int i = 0; i < kCellNotes - 1; ++i) {
        const int code = (pattern >> (3 * i)) & 7;  // 0..7 -> +1..+4, -1..-4
        const int size = 1 + (code & 3);
        cell.push_back(cell.back() + ((code & 4) ? -size : size));
    }
    return cell;
}

// Start degree of a phrase: centres the phrase's tonal realisation in [low, high] (ties: the lower degree).
int phraseBase(const StrategyInput& in, const std::vector<int>& cell, const Params& p) {
    int mn = 0, mx = 0;
    for (int k = 0; k < p.statements; ++k)
        for (int d : cell) {
            mn = std::min(mn, d + p.dir * p.step * k);
            mx = std::max(mx, d + p.dir * p.step * k);
        }
    const double centre = (in.low + in.high) / 2.0;
    const int n = std::max(1, static_cast<int>(in.ctx.scale().intervals.size()));
    int best = 0;
    double bestDist = 1e18;
    for (int b = -2 * n; b <= 12 * n; ++b) {
        const double mid = (pitchAt(in, b + mn) + pitchAt(in, b + mx)) / 2.0;
        const double dist = std::abs(mid - centre);
        if (dist < bestDist) { bestDist = dist; best = b; }
    }
    return best;
}

std::vector<int> tonalStatement(const StrategyInput& in, const std::vector<int>& cell, int startDegree) {
    std::vector<int> v;
    for (int d : cell) v.push_back(pitchAt(in, startDegree + d));
    return v;
}

int distinctSizes(const std::vector<int>& pitches) {
    std::set<int> sizes;
    for (std::size_t i = 1; i < pitches.size(); ++i) sizes.insert(std::abs(pitches[i] - pitches[i - 1]));
    return static_cast<int>(sizes.size());
}

bool hasZero(const std::vector<int>& pitches) {
    for (std::size_t i = 1; i < pitches.size(); ++i)
        if (pitches[i] == pitches[i - 1]) return true;
    return false;
}

bool fits(const StrategyInput& in, const std::vector<int>& pitches) {
    const auto s = in.ctx.scale();
    for (int x : pitches)
        if (x < in.low || x > in.high || x < 0 || x > 127 || !theory::inScale(x, in.ctx.key.tonic, s)) return false;
    return true;
}

std::vector<int> shifted(const std::vector<int>& pitches, int t) {
    auto v = pitches;
    for (auto& x : v) x += t;
    return v;
}

// Statement k: exact transposition of `first` near the tonal target (nearest, then lower), else the tonal
// transposition; each tried at octave offsets 0, -12, +12, -24, +24 in that order. Empty when nothing fits.
std::vector<int> realise(const StrategyInput& in, const std::vector<int>& first, const std::vector<int>& tonal) {
    for (int octave : {0, -12, 12, -24, 24}) {
        const int target = tonal.front() + octave;
        for (int off : {0, -1, 1, -2, 2}) {
            static_assert(kNearTarget == 2, "offset list covers +-kNearTarget");
            auto exact = shifted(first, target + off - first.front());
            if (fits(in, exact)) return exact;
        }
        auto t = shifted(tonal, octave);
        if (fits(in, t)) return t;
    }
    return {};
}
}  // namespace

std::vector<int> drawCell(const StrategyInput& in, RandomStream& rng) {
    const Params p = paramsOf(in);
    const int start = static_cast<int>(rng.below(kPatterns));
    std::vector<int> fallback;
    int fallbackScore = -1;
    for (int i = 0; i < kPatterns; ++i) {
        auto cell = cellFromPattern((start + i) % kPatterns);
        const auto [lo, hi] = std::minmax_element(cell.begin(), cell.end());
        if (*hi - *lo > kMaxCellSpan) continue;
        const auto first = tonalStatement(in, cell, phraseBase(in, cell, p));
        if (hasZero(first)) continue;
        const int sizes = distinctSizes(first);
        if (sizes == p.variety) return cell;
        // Scales too small for `variety` sizes: keep the most varied cell found (first wins on ties).
        if (sizes < p.variety && sizes > fallbackScore) { fallbackScore = sizes; fallback = cell; }
    }
    return fallback.empty() ? cellFromPattern(start) : fallback;
}

namespace {
Result<V> sequenceRecurrence(const StrategyInput& in, RandomStream& rng) {
    const Params p = paramsOf(in);
    const auto cell = drawCell(in, rng);
    const int base = phraseBase(in, cell, p);
    const auto first = tonalStatement(in, cell, base);
    std::vector<std::vector<int>> statements;
    for (int k = 0; k < p.statements; ++k) {
        auto pitches = k == 0 ? realise(in, first, first) : realise(in, statements.front(), tonalStatement(in, cell, base + p.dir * p.step * k));
        if (pitches.empty())
            return Error{"seq_recurrence.register", "statement " + std::to_string(k + 1) + " of the sequence does not fit the register " +
                                                        std::to_string(in.low) + ".." + std::to_string(in.high) + " at any octave"};
        statements.push_back(std::move(pitches));
    }
    const Tick t0 = detail::spanStart(in), t1 = detail::spanEnd(in);
    const Tick span = static_cast<Tick>(p.beats) * in.ctx.beatTicks(in.startBar);
    const Tick q = span / 8;
    const std::array<Tick, kCellNotes> onsets{0, q, 2 * q, 3 * q, 4 * q};
    const std::array<Tick, kCellNotes> durs{q, q, q, q, span - 4 * q};
    V out;
    Tick t = t0;
    for (int s = 0; t < t1 && s < 100000; ++s, t += span) {
        const auto& pitches = statements[static_cast<std::size_t>(s % p.statements)];
        for (int i = 0; i < kCellNotes; ++i) {
            const Tick on = t + onsets[static_cast<std::size_t>(i)];
            if (on >= t1) break;
            const Tick d = std::min(durs[static_cast<std::size_t>(i)], t1 - on);
            out.push_back({0, on, d, pitches[static_cast<std::size_t>(i)], i == 0 ? 90 : 80});
        }
    }
    return out;
}
}  // namespace

void registerSequenceRecurrenceStrategies(GeneratorRegistry& r) {
    addStrategy(r,
                makeInfo("seq_recurrence", "Recurrence by transposed sequence", "melody", {TrackRole::Lead},
                         "States a varied five-note cell as a melodic sequence moving by scale steps; each statement repeats the "
                         "cell's exact intervals when that stays in key, else moves diatonically, so the line recurs without flattening.",
                         "Melodic sequence (real and tonal sequence, standard harmony texts); original implementation",
                         {{"seq_step", 1, 3, 1, "scale degrees each statement moves from the previous one", true},
                          {"ascending", 0, 1, 0, "1 moves the sequence upwards, 0 downwards", true},
                          {"statements", 2, 6, 4, "statements per phrase before the sequence restarts", true},
                          {"statement_beats", 2, 8, 4, "beats per statement (four notes of an eighth of it, then one of half)", true},
                          {"variety", 3, 4, 3, "distinct interval sizes in the cell", true}}),
                sequenceRecurrence);
}

}  // namespace mg::gen::seqrec
