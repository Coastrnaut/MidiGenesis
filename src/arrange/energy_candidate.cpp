// MG-1679: offline energy-target candidate (velocity first, then note splits, capped at the busiest bar).
#include "midigenesis/arrange/energy_candidate.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {
namespace {

constexpr const char* kNotAbove = "The target is not above the measured energy; nothing to raise.";
constexpr const char* kNoMaterial = "No notes in this section can be changed.";
constexpr const char* kNoHeadroom = "This section cannot get louder or busier without changing the energy scale.";

// Raw MG-276 bar energy (onsets per quarter x mean velocity / 127) for bars 0..bars-1, as the evaluation view.
std::vector<double> rawBarEnergy(const Composition& c, int bars) {
    std::vector<double> onsets(static_cast<std::size_t>(bars), 0.0), vel(static_cast<std::size_t>(bars), 0.0), raw(static_cast<std::size_t>(bars), 0.0);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            const int b = c.timeMap.tickToBar(n.start).bar;
            if (b < 0 || b >= bars) continue;
            onsets[static_cast<std::size_t>(b)] += 1.0;
            vel[static_cast<std::size_t>(b)] += n.velocity;
        }
    for (int b = 0; b < bars; ++b) {
        const auto i = static_cast<std::size_t>(b);
        const double quarters = static_cast<double>(c.timeMap.ticksPerBar(b)) / c.timeMap.ppq();
        if (onsets[i] > 0 && quarters > 0) raw[i] = (onsets[i] / quarters) * (vel[i] / onsets[i] / 127.0);
    }
    return raw;
}

struct Ref {
    std::size_t track = 0;
    StableId note = 0;
};

Note* findNote(Composition& c, const Ref& r) {
    auto& notes = c.tracks[r.track].notes;
    for (auto& n : notes)
        if (n.id == r.note) return &n;
    return nullptr;
}

}  // namespace

Result<EnergyCandidate> makeEnergyCandidate(const Composition& song, std::size_t section, double target) {
    using R = Result<EnergyCandidate>;
    auto req = requestEnergyGeneration(song, section);
    if (!req) return req.error();
    auto curve = buildEnergyCurve(song);
    if (!curve) return curve.error();
    const auto& se = curve->sections.at(section);
    if (!se.measuredMean) return R::fail("energy.no_material", kNoMaterial);
    const double before = *se.measuredMean;
    if (!(target > before + 1e-9)) return R::fail("energy.not_above", kNotAbove);
    auto locks = regionLocksOf(song);
    if (!locks) return locks.error();

    const int startBar = req->startBar, endBar = req->endBar;
    int bars = endBar;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (n.duration > 0) bars = std::max(bars, song.timeMap.tickToBar(n.end() - 1).bar + 1);
    const std::vector<double> sourceRaw = rawBarEnergy(song, bars);
    const double cap = *std::max_element(sourceRaw.begin(), sourceRaw.end());
    if (cap <= 0) return R::fail("energy.no_material", kNoMaterial);

    // The notes this candidate may change.
    std::vector<Ref> refs;
    std::vector<std::pair<Ref, int>> velocities;  // source velocity of each
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const Track& t = song.tracks[ti];
        if (t.locked) continue;
        for (const auto& n : t.notes) {
            if (n.locked || n.duration <= 0) continue;
            const int b = song.timeMap.tickToBar(n.start).bar;
            if (b < startBar || b >= endBar) continue;
            const bool covered = std::any_of(locks->begin(), locks->end(), [&](const RegionLock& l) {
                return (l.kinds & kRegionNotes) && regionLockCovers(l, t.id) && n.start < l.end && n.end() > l.start;
            });
            if (covered) continue;
            refs.push_back({ti, n.id});
            velocities.push_back({{ti, n.id}, n.velocity});
        }
    }
    if (refs.empty()) return R::fail("energy.no_material", kNoMaterial);

    // Section measure on the source scale: mean over bars with material of raw / cap.
    auto measure = [&](const Composition& c) {
        const auto raw = rawBarEnergy(c, bars);
        double sum = 0;
        int count = 0;
        for (int b = startBar; b < endBar && b < bars; ++b)
            if (raw[static_cast<std::size_t>(b)] > 0) { sum += raw[static_cast<std::size_t>(b)] / cap; ++count; }
        return count ? sum / count : 0.0;
    };
    auto withinCap = [&](const Composition& c) {
        const auto raw = rawBarEnergy(c, bars);
        for (int b = startBar; b < endBar && b < bars; ++b)
            if (raw[static_cast<std::size_t>(b)] > std::max(cap, sourceRaw[static_cast<std::size_t>(b)]) + 1e-12) return false;
        return true;
    };
    auto scaled = [&](double k) {
        Composition c = song;
        for (const auto& [r, v] : velocities)
            if (Note* n = findNote(c, r)) n->velocity = std::clamp(static_cast<int>(std::lround(v * k)), 1, 127);
        return c;
    };

    // Velocity: the largest factor within the cap, then the smallest one that reaches the target.
    int minVel = 127;
    for (const auto& p : velocities) minVel = std::min(minVel, std::max(1, p.second));
    double lo = 1.0, hi = 127.0 / minVel;
    if (withinCap(scaled(hi))) lo = hi;
    else
        for (int i = 0; i < 40; ++i) {
            const double mid = (lo + hi) / 2;
            (withinCap(scaled(mid)) ? lo : hi) = mid;
        }
    double k = lo;
    if (measure(scaled(lo)) >= target) {
        double a = 1.0, b = lo;
        for (int i = 0; i < 40; ++i) {
            const double mid = (a + b) / 2;
            (measure(scaled(mid)) >= target ? b : a) = mid;
        }
        k = b;
    }
    Composition cand = scaled(k);

    // Splits, longest first, while below the target and within the cap.
    int splits = 0;
    if (measure(cand) < target) {
        std::vector<Ref> order = refs;
        std::stable_sort(order.begin(), order.end(), [&](const Ref& a, const Ref& b) {
            const Note* na = findNote(cand, a);
            const Note* nb = findNote(cand, b);
            return na->duration > nb->duration;
        });
        const Tick eighth = cand.timeMap.ppq() / 2;
        for (const Ref& r : order) {
            if (measure(cand) >= target) break;
            const Note* n = findNote(cand, r);
            if (!n || n->duration < eighth) continue;
            const Tick first = n->duration / 2;
            Note second = *n;
            second.start = n->start + first;
            second.duration = n->duration - first;
            if (cand.timeMap.tickToBar(second.start).bar != cand.timeMap.tickToBar(n->start).bar) continue;
            Composition trial = cand;
            Note* tn = findNote(trial, r);
            tn->duration = first;
            second.id = trial.allocateId();
            auto& notes = trial.tracks[r.track].notes;
            const auto at = std::upper_bound(notes.begin(), notes.end(), second.start, [](Tick s, const Note& x) { return s < x.start; });
            notes.insert(at, second);
            if (!withinCap(trial)) continue;
            cand = std::move(trial);
            ++splits;
        }
    }

    auto after = buildEnergyCurve(cand);
    if (!after) return after.error();
    const auto& ae = after->sections.at(section);
    if (!ae.measuredMean || !(*ae.measuredMean > before + 1e-9)) return R::fail("energy.no_headroom", kNoHeadroom);
    if (const auto v = orch::lockViolations(song, cand); !v.empty())
        return R::fail("energy.locked", "the candidate would change locked material (" + v.front() + "); nothing changed");

    EnergyCandidate out;
    out.section = section;
    out.label = req->label;
    out.startBar = startBar;
    out.endBar = endBar;
    out.before = before;
    out.after = *ae.measuredMean;
    out.target = target;
    out.velocityFactor = k;
    out.splits = splits;
    out.song = std::move(cand);
    out.fingerprint = tl::songFingerprint(song);
    return out;
}

}  // namespace mg::arrange
