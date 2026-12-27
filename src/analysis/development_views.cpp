// MG-2413 (extends MG-267): seed sensitivity over takes, the melodic/rhythmic novelty split and the refine shuffle check.
// Every metric value is read from computeDevelopmentDescriptors (the MG-267 registry values); nothing is redefined.
// Contract: specs/2413-mg-2413-extends-mg-267-development-metrics/contracts/development-views.md. Qt-free, deterministic.
#include "midigenesis/analysis/development_views.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

#include "metric_families.h"
#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

namespace {

constexpr double kEps = 1e-12;

std::string num(const std::optional<double>& v) {
    if (!v) return "unknown";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6g", *v);
    return buf;
}
std::string signedNum(const std::optional<double>& v) {
    if (!v) return "unknown";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%+.6g", *v);
    return buf;
}

std::optional<double> rawOf(const std::vector<MetricValue>& vs, const std::string& id) {
    for (const auto& v : vs)
        if (v.id == id) return v.unknown ? std::nullopt : std::optional<double>(v.raw);
    return std::nullopt;
}

std::uint64_t splitmix(std::uint64_t& s) {
    std::uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

}  // namespace

std::vector<std::string> DevelopmentSeedSensitivity::sensitiveMetrics() const {
    std::vector<std::string> out;
    for (const auto& r : rows)
        if (r.seedSensitive) out.push_back(r.metric);
    return out;
}

std::string DevelopmentSeedSensitivity::text() const {
    std::string s = "seed sensitive: ";
    const auto names = sensitiveMetrics();
    if (names.empty()) s += "none";
    for (std::size_t i = 0; i < names.size(); ++i) s += (i ? ", " : "") + names[i];
    s += "\n";
    for (const auto& r : rows) {
        s += r.metric + ":";
        for (std::size_t t = 0; t < r.values.size(); ++t) s += (t ? " | " : " ") + num(r.values[t]);
        s += " (change from " + (labels.empty() ? std::string() : labels.front()) + ":";
        for (std::size_t t = 0; t < r.changes.size(); ++t) s += " " + signedNum(r.changes[t]);
        s += ", range " + num(r.range) + ")\n";
    }
    return s;
}

Result<DevelopmentSeedSensitivity> developmentSeedSensitivity(const std::vector<DevelopmentTake>& takes) {
    using R = Result<DevelopmentSeedSensitivity>;
    if (takes.size() < 2 || takes.size() > std::size_t(kDevelopmentMaxTakes))
        return R::fail("development.takes.count", "give 2 to " + std::to_string(kDevelopmentMaxTakes) + " takes (got " + std::to_string(takes.size()) + ")");
    std::set<std::string> seen;
    for (const auto& t : takes) {
        if (t.label.empty() || t.label.size() > kDevelopmentMaxTakeLabel)
            return R::fail("development.takes.label", "a take label must be 1 to " + std::to_string(kDevelopmentMaxTakeLabel) + " characters");
        if (!seen.insert(t.label).second) return R::fail("development.takes.label", "the take label '" + t.label + "' is used twice");
    }
    DevelopmentSeedSensitivity out;
    std::vector<std::vector<MetricValue>> per;
    for (const auto& t : takes) {
        out.labels.push_back(t.label);
        out.seeds.push_back(t.seed);
        per.push_back(computeDevelopmentDescriptors(t.song));
    }
    for (const auto& first : per.front()) {
        DevelopmentSeedRow row;
        row.metric = first.id;
        std::optional<double> lo, hi;
        bool anyKnown = false, anyUnknown = false;
        for (const auto& vs : per) {
            const auto v = rawOf(vs, first.id);
            row.values.push_back(v);
            if (v) {
                anyKnown = true;
                lo = lo ? std::min(*lo, *v) : *v;
                hi = hi ? std::max(*hi, *v) : *v;
            } else {
                anyUnknown = true;
            }
        }
        for (const auto& v : row.values)
            row.changes.push_back(v && row.values.front() ? std::optional<double>(*v - *row.values.front()) : std::nullopt);
        if (lo) row.range = *hi - *lo;
        row.seedSensitive = (row.range && *row.range > kEps) || (anyKnown && anyUnknown);
        out.rows.push_back(std::move(row));
    }
    return out;
}

std::string NoveltySplit::text() const {
    return "melodic novelty " + num(melodic) + ", rhythmic novelty " + num(rhythmic) + " (separate values, never pooled)";
}

NoveltySplit developmentNoveltySplit(const Composition& song) {
    NoveltySplit out;
    out.melodic = rawOf(computeDevelopmentDescriptors(song), "development.novelty_ratio");
    const auto notes = detail::melodyLineOf(song);
    std::vector<Tick> ioi;
    for (std::size_t i = 1; i < notes.size(); ++i) ioi.push_back(notes[i].start - notes[i - 1].start);
    const std::size_t n = ioi.size();
    if (n < 5) return out;  // fewer than two four-interval windows (the MG-267 rule)
    out.windows = int(n - 4);
    std::size_t fresh = 0;
    for (std::size_t p = 1; p + 4 <= n; ++p) {
        bool earlier = false;
        for (std::size_t q = 0; q < p && !earlier; ++q)
            earlier = std::equal(ioi.begin() + std::ptrdiff_t(p), ioi.begin() + std::ptrdiff_t(p + 4), ioi.begin() + std::ptrdiff_t(q));
        if (!earlier) ++fresh;
    }
    out.rhythmic = double(fresh) / double(n - 4);
    return out;
}

Composition developmentShuffledCopy(const Composition& song) {
    Composition copy = song;
    const auto line = detail::melodyLineOf(song);
    const std::size_t n = line.size();
    if (n < 2) return copy;
    std::vector<std::size_t> perm(n);
    for (std::size_t i = 0; i < n; ++i) perm[i] = i;
    std::uint64_t state = kDevelopmentShuffleSeed;
    for (std::size_t i = n - 1; i > 0; --i) std::swap(perm[i], perm[std::size_t(splitmix(state) % (i + 1))]);
    bool identity = true;
    for (std::size_t i = 0; i < n; ++i) identity = identity && perm[i] == i;
    if (identity) std::rotate(perm.begin(), perm.begin() + 1, perm.end());
    // Replace each melody-line note's pitch: matched by stable id when it has one, else by onset, duration and pitch.
    std::vector<std::pair<Track*, std::size_t>> done;
    for (std::size_t k = 0; k < n; ++k) {
        const Note& want = line[k];
        bool placed = false;
        for (auto& tr : copy.tracks) {
            for (std::size_t j = 0; j < tr.notes.size() && !placed; ++j) {
                if (std::find(done.begin(), done.end(), std::make_pair(&tr, j)) != done.end()) continue;
                const Note& have = tr.notes[j];
                const bool match = want.id != 0 ? have.id == want.id
                                                : have.start == want.start && have.duration == want.duration && have.pitch == want.pitch;
                if (match) {
                    tr.notes[j].pitch = line[perm[k]].pitch;
                    done.push_back({&tr, j});
                    placed = true;
                }
            }
            if (placed) break;
        }
    }
    return copy;
}

namespace {
struct DevPair { std::optional<double> diversity, edit; };
DevPair devOf(const Composition& c) {
    const auto vs = computeDevelopmentDescriptors(c);
    return {rawOf(vs, "development.transformation_diversity"), rawOf(vs, "development.motif_edit_distance")};
}
}  // namespace

std::optional<bool> developmentAboveShuffled(const Composition& song) {
    const DevPair a = devOf(song), b = devOf(developmentShuffledCopy(song));
    if (!a.diversity || !a.edit || !b.diversity || !b.edit) return std::nullopt;
    if (*a.diversity > *b.diversity + kEps) return true;
    if (std::abs(*a.diversity - *b.diversity) <= kEps) return *a.edit + kEps < *b.edit;
    return false;
}

const char* refineShuffleOutcomeName(RefineShuffleOutcome o) {
    switch (o) {
        case RefineShuffleOutcome::Kept: return "kept";
        case RefineShuffleOutcome::Lost: return "lost";
        case RefineShuffleOutcome::NotApplicable: return "not_applicable";
        case RefineShuffleOutcome::Unknown: break;
    }
    return "unknown";
}

std::string RefineShuffleCheck::text() const {
    std::string s = std::string("development against a shuffled copy: ") + refineShuffleOutcomeName(outcome);
    if (flagged()) s += "; refine lost development: the original was above its shuffled copy, the refined song is not";
    if (!reason.empty()) s += " (" + reason + ")";
    return s;
}

RefineShuffleCheck refineShuffleCheck(const Composition& original, const Composition& refined) {
    RefineShuffleCheck r;
    r.originalAbove = developmentAboveShuffled(original);
    r.refinedAbove = developmentAboveShuffled(refined);
    if (!r.originalAbove || !r.refinedAbove) {
        r.outcome = RefineShuffleOutcome::Unknown;
        r.reason = std::string(!r.originalAbove ? "the original's" : "the refined song's") +
                   " transformation diversity or motif edit distance is unknown (fewer than 8 melody intervals)";
    } else if (!*r.originalAbove) {
        r.outcome = RefineShuffleOutcome::NotApplicable;
        r.reason = "the original was not above its shuffled copy, so there was nothing to keep";
    } else if (*r.refinedAbove) {
        r.outcome = RefineShuffleOutcome::Kept;
    } else {
        r.outcome = RefineShuffleOutcome::Lost;
    }
    return r;
}

}  // namespace mg::analysis
