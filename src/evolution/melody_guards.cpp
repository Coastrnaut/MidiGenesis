// MG-622 anti-gaming melody guards: versioned band table with sources, region measures, region/song checks and the
// guarded ranking used by the evolution tools. See include/midigenesis/evolution/melody_guards.h.
#include "midigenesis/evolution/melody_guards.h"

#include "midigenesis/core/portable_math.h"  // MG-3786

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace mg::evo {

namespace {

const char* kEp5 = "598407af0:docs/lab/engineering-plan.md EP-5";
const char* kCookbook = "598407af0:docs/lab/engine-cookbook.md finding 1 (lsys_dragon_turns: interval entropy 0.31, stepwise 0.95)";
const char* kTrial = "598407af0:docs/lab/mcp-trial.md (lofi i22: B2 became an A4/G4 oscillation with 25 of 55 notes; pop BRIDGE swept 60 semitones)";

std::string fmt(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

std::string codeFor(const GuardBand& b) {
    return b.level == GuardLevel::Reject ? "evolve.guard." + guardMeasureName(b.measure) : "evolve.guard_alarm." + b.id;
}

bool violates(const GuardBand& b, double v) { return b.ceiling ? v > b.bound : v < b.bound; }

void addFinding(GuardReport& r, const GuardBand& b, const std::string& scope, double v) {
    GuardFinding f;
    f.band = b.id;
    f.code = codeFor(b);
    f.level = b.level;
    f.scope = scope;
    f.value = v;
    f.bound = b.bound;
    f.message = scope + ": " + guardMeasureName(b.measure) + " " + fmt(v) + (b.ceiling ? " above " : " below ") + fmt(b.bound) +
                (b.level == GuardLevel::Reject ? " (rejected)" : " (alarm only)");
    if (b.level == GuardLevel::Reject) r.passed = false;
    r.findings.push_back(std::move(f));
}

const analysis::MetricValue* find(const std::vector<analysis::MetricValue>& m, const std::string& id) {
    for (const auto& x : m)
        if (x.id == id) return &x;
    return nullptr;
}

}  // namespace

std::string guardLevelName(GuardLevel l) { return l == GuardLevel::Reject ? "reject" : "alarm"; }

std::string guardMeasureName(GuardMeasure m) {
    switch (m) {
        case GuardMeasure::IntervalEntropy: return "interval_entropy";
        case GuardMeasure::StepwiseRatio: return "stepwise_ratio";
        case GuardMeasure::RangeSemitones: return "range_semitones";
        case GuardMeasure::NoteCountRatio: return "note_count_ratio";
    }
    return "unknown";
}

const std::vector<GuardBand>& defaultGuardBands() {
    static const std::vector<GuardBand> bands = {
        {"interval_entropy_floor", GuardMeasure::IntervalEntropy, false, 0.5, GuardLevel::Reject, true, true,
         std::string(kEp5) + " (interval entropy at least 0.5); " + kCookbook + "; " + kTrial},
        {"range_ceiling", GuardMeasure::RangeSemitones, true, 36.0, GuardLevel::Reject, true, false,
         std::string(kTrial) + "; register limits shape melodic motion (S120); three octaves is a lead-time default, not a measured value"},
        {"stepwise_ceiling", GuardMeasure::StepwiseRatio, true, 0.75, GuardLevel::Alarm, true, true,
         std::string(kEp5) + " (stepwise about 0.6-0.75; the 0.75 ceiling is a soft alarm per the MG-622 acceptance); " + kCookbook},
        {"range_alarm", GuardMeasure::RangeSemitones, true, 24.0, GuardLevel::Alarm, true, true,
         "598407af0:docs/lab/engineering-plan.md EP-6 (leads stay within two octaves); song scope reads melody.range_usage (range / 24)"},
        {"note_count_floor", GuardMeasure::NoteCountRatio, false, 0.5, GuardLevel::Alarm, true, false,
         std::string("598407af0:docs/lab/mcp-trial.md proposal P9 (note-count floor per regenerated section); ") + kTrial},
    };
    return bands;
}

const std::vector<GuardObjective>& defaultGuardObjectives() {
    auto target = [](const char* id, double lo, double hi) {
        analysis::Objective o;
        o.metricId = id;
        o.sense = analysis::ObjectiveSense::Target;
        o.low = lo;
        o.high = hi;
        o.weight = 1.0;
        return o;
    };
    static const std::vector<GuardObjective> objs = {
        {target("melody.interval_entropy", 0.5, 0.85),
         std::string(kEp5) + "; upper bound 0.85 between the metric registry typical band (0.4..0.8) and maximal spread"},
        {target("melody.stepwise_ratio", 0.6, 0.75), std::string(kEp5) + " (stepwise about 0.6-0.75)"},
        {target("melody.range_usage", 0.4, 0.9), "metric registry typical band for melody.range_usage (0.4..0.9, src/analysis/metric_registry.cpp); " +
                                                     std::string(kCookbook)},
    };
    return objs;
}

MelodyMeasures measureMelodyLine(const std::vector<Note>& line) {
    MelodyMeasures m;
    m.notes = line.size();
    if (line.empty()) return m;
    int lo = 127, hi = 0, steps = 0;
    std::map<int, double> hist;
    for (std::size_t i = 0; i < line.size(); ++i) {
        lo = std::min(lo, line[i].pitch);
        hi = std::max(hi, line[i].pitch);
        if (i == 0) continue;
        const int iv = line[i].pitch - line[i - 1].pitch;
        const int a = std::abs(iv);
        ++m.intervals;
        if (a) ++m.moving;
        if (a >= 1 && a <= 2) ++steps;
        hist[std::min(12, a)] += 1.0;
    }
    m.rangeSemitones = hi - lo;
    m.stepwise = m.moving ? double(steps) / double(m.moving) : 0.0;
    double tot = 0.0, e = 0.0;
    for (const auto& [k, v] : hist) tot += v;
    for (const auto& [k, v] : hist)
        if (v > 0 && tot > 0) {
            const double p = v / tot;
            e -= p * pmath::log2(p);
        }
    m.intervalEntropy = e / pmath::log2(13.0);
    m.known = m.intervals >= kMinGuardIntervals;
    return m;
}

std::vector<Note> regionLine(const Track& t, Tick from, Tick to) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        if (n.start < from || n.start >= to) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    out.reserve(top.size());
    for (auto& [s, n] : top) out.push_back(n);
    return out;
}

bool isMelodicRole(TrackRole r) { return r == TrackRole::Lead || r == TrackRole::Winds || r == TrackRole::Brass; }

std::vector<std::string> GuardReport::alarmCodes() const {
    std::vector<std::string> v;
    for (const auto& f : findings)
        if (f.level == GuardLevel::Alarm) v.push_back(f.code);
    return v;
}
std::vector<std::string> GuardReport::rejectCodes() const {
    std::vector<std::string> v;
    for (const auto& f : findings)
        if (f.level == GuardLevel::Reject) v.push_back(f.code);
    return v;
}
std::vector<std::string> GuardReport::codes() const {
    std::vector<std::string> v;
    for (const auto& f : findings) v.push_back(f.code);
    return v;
}

GuardReport checkRegionGuards(const Composition& after, const Composition& before, const std::vector<GuardRegion>& regions, const std::vector<GuardBand>& bands) {
    GuardReport r;
    struct Measured { const GuardRegion* region; MelodyMeasures now; std::size_t beforeNotes; bool melodic; };
    std::vector<Measured> ms;
    for (const auto& g : regions) {
        Measured x{&g, {}, 0, false};
        if (g.track < after.tracks.size() && isMelodicRole(after.tracks[g.track].role)) {
            x.melodic = true;
            x.now = measureMelodyLine(regionLine(after.tracks[g.track], g.from, g.to));
            if (g.track < before.tracks.size()) x.beforeNotes = regionLine(before.tracks[g.track], g.from, g.to).size();
            r.measures.emplace_back(g.label, x.now);
        }
        ms.push_back(x);
    }
    for (const auto& b : bands) {
        if (!b.regionScope) continue;
        for (const auto& x : ms) {
            if (!x.melodic) continue;
            const auto& m = x.now;
            switch (b.measure) {
                case GuardMeasure::IntervalEntropy:
                    if (m.known && violates(b, m.intervalEntropy)) addFinding(r, b, x.region->label, m.intervalEntropy);
                    break;
                case GuardMeasure::StepwiseRatio:
                    if (m.known && violates(b, m.stepwise)) addFinding(r, b, x.region->label, m.stepwise);
                    break;
                case GuardMeasure::RangeSemitones:
                    if (m.known && violates(b, double(m.rangeSemitones))) addFinding(r, b, x.region->label, double(m.rangeSemitones));
                    break;
                case GuardMeasure::NoteCountRatio:
                    if (x.beforeNotes > 0) {
                        const double ratio = double(m.notes) / double(x.beforeNotes);
                        if (violates(b, ratio)) addFinding(r, b, x.region->label, ratio);
                    }
                    break;
            }
        }
    }
    return r;
}

// ---------------- MG-2122 bass guard ----------------
const std::vector<GuardBand>& defaultBassGuardBands() {
    static const std::vector<GuardBand> bands = {
        {"bass_collapse", GuardMeasure::NoteCountRatio, false, 0.5, GuardLevel::Alarm, true, false,
         "RR07-0014 via CAP-0505 (docs/lab/idea-inventory/merged/closing-tally/c-allocation-draft.tsv): guard the evolve search "
         "against degenerate bass; a regenerated bass region that keeps under half its notes or turns into one repeated pitch "
         "is flagged (heuristic, mirrors the MG-622 note_count_floor band)"},
        {"bass_note_floor", GuardMeasure::NoteCountRatio, false, 0.5, GuardLevel::Reject, true, false,
         "MG-2122 AC-1 (the winner keeps at least half the original bass notes); same floor as the MG-622 note_count_floor band"},
    };
    return bands;
}

std::vector<Note> bassRegionLine(const Track& t, Tick from, Tick to) {
    std::map<Tick, Note> low;
    for (const auto& n : t.notes) {
        if (n.start < from || n.start >= to) continue;
        auto it = low.find(n.start);
        if (it == low.end() || n.pitch < it->second.pitch) low[n.start] = n;
    }
    std::vector<Note> out;
    out.reserve(low.size());
    for (auto& [s, n] : low) out.push_back(n);
    return out;
}

BassMeasures measureBassRegion(const Track& after, const Track& before, Tick from, Tick to) {
    auto distinct = [](const std::vector<Note>& v) {
        std::vector<int> p;
        for (const auto& n : v) p.push_back(n.pitch);
        std::sort(p.begin(), p.end());
        return static_cast<std::size_t>(std::unique(p.begin(), p.end()) - p.begin());
    };
    const auto a = bassRegionLine(after, from, to), b = bassRegionLine(before, from, to);
    BassMeasures m;
    m.before = b.size();
    m.after = a.size();
    m.distinctBefore = distinct(b);
    m.distinctAfter = distinct(a);
    if (m.before > 0) m.ratio = double(m.after) / double(m.before);
    return m;
}

GuardReport checkBassRegionGuards(const Composition& after, const Composition& before, const std::vector<GuardRegion>& regions) {
    GuardReport r;
    const auto& bands = defaultBassGuardBands();
    const GuardBand& collapse = bands[0];
    const GuardBand& floor = bands[1];
    for (const auto& g : regions) {
        if (g.track >= after.tracks.size() || g.track >= before.tracks.size() || after.tracks[g.track].role != TrackRole::Bass) continue;
        const auto m = measureBassRegion(after.tracks[g.track], before.tracks[g.track], g.from, g.to);
        if (!m.ratio) continue;
        const double ratio = *m.ratio;
        if (ratio < floor.bound) {
            addFinding(r, floor, g.label, ratio);
            r.findings.back().code = "evolve.guard.bass_note_ratio";  // the melody table's reject codes name the measure
            r.findings.back().message = g.label + ": bass keeps " + std::to_string(m.after) + " of " + std::to_string(m.before) +
                                        " notes (ratio " + fmt(ratio) + " below " + fmt(floor.bound) + ", rejected)";
            addFinding(r, collapse, g.label, ratio);
            r.findings.back().message = g.label + ": bass collapse, " + std::to_string(m.after) + " of " + std::to_string(m.before) + " notes kept (alarm only)";
        } else if (m.after >= kMinBassCollapseNotes && m.distinctAfter == 1 && m.distinctBefore >= 2) {
            addFinding(r, collapse, g.label, 1.0);
            r.findings.back().bound = 2.0;
            r.findings.back().message = g.label + ": bass collapse, " + std::to_string(m.after) + " notes on one pitch (was " +
                                        std::to_string(m.distinctBefore) + " pitches; alarm only)";
        }
    }
    return r;
}

GuardReport checkSongGuards(const std::vector<analysis::MetricValue>& metrics, const std::vector<GuardBand>& bands) {
    GuardReport r;
    auto known = [&](const char* id) -> std::optional<double> {
        const auto* v = find(metrics, id);
        if (!v || v->unknown || !std::isfinite(v->value)) return std::nullopt;
        return v->value;
    };
    for (const auto& b : bands) {
        if (!b.songScope) continue;
        std::optional<double> v;
        switch (b.measure) {
            case GuardMeasure::IntervalEntropy: v = known("melody.interval_entropy"); break;
            case GuardMeasure::StepwiseRatio: v = known("melody.stepwise_ratio"); break;
            case GuardMeasure::RangeSemitones:
                // melody.range_usage = range / 24 clamped to 1: only "at least two octaves" is observable at song scope.
                if (auto u = known("melody.range_usage"); u && *u >= 1.0 && b.bound <= 24.0) {
                    addFinding(r, b, "song", 24.0 * *u);
                    r.findings.back().message = "song: melody range at least two octaves (melody.range_usage 1.0)" +
                                                std::string(b.level == GuardLevel::Reject ? " (rejected)" : " (alarm only)");
                }
                continue;
            case GuardMeasure::NoteCountRatio: continue;
        }
        if (v && violates(b, *v)) addFinding(r, b, "song", *v);
    }
    return r;
}

GuardReport mergeReports(GuardReport a, const GuardReport& b) {
    a.passed = a.passed && b.passed;
    a.findings.insert(a.findings.end(), b.findings.begin(), b.findings.end());
    a.measures.insert(a.measures.end(), b.measures.begin(), b.measures.end());
    return a;
}

std::vector<analysis::Objective> withGuardObjectives(std::vector<analysis::Objective> user, bool enabled) {
    if (!enabled) return user;
    // A caller objective on the same metric takes precedence (the ranking refuses duplicate metrics); the hard and
    // soft bands still apply to that metric.
    const std::size_t n = user.size();
    for (const auto& g : defaultGuardObjectives()) {
        const bool taken = std::any_of(user.begin(), user.begin() + static_cast<std::ptrdiff_t>(n),
                                       [&](const analysis::Objective& o) { return o.metricId == g.objective.metricId; });
        if (!taken) user.push_back(g.objective);
    }
    return user;
}

std::vector<std::string> newHardFindings(const GuardReport& start, const GuardReport& now) {
    std::vector<std::string> out;
    for (const auto& f : now.findings) {
        if (f.level != GuardLevel::Reject) continue;
        const bool before = std::any_of(start.findings.begin(), start.findings.end(),
                                        [&](const GuardFinding& s) { return s.level == GuardLevel::Reject && s.band == f.band && s.scope == f.scope; });
        if (!before && std::find(out.begin(), out.end(), f.band) == out.end()) out.push_back(f.band);
    }
    return out;
}

Result<GuardedRanking> rankWithGuards(const std::vector<analysis::RankCandidate>& candidates, const std::vector<std::optional<bool>>& gatePassed,
                                      analysis::RankingOptions options, bool guards, bool requireGate) {
    if (!gatePassed.empty() && gatePassed.size() != candidates.size())
        return Error{"ranking.bad_options", "gate results must be given for every candidate or none"};
    options.objectives = withGuardObjectives(std::move(options.objectives), guards);
    auto lib = analysis::rankCandidates(candidates, options);
    if (!lib.ok()) return lib.error();
    GuardedRanking out;
    out.library = lib.value();
    std::vector<GuardedRanked> eligible, rest;
    for (const auto& rc : out.library.ranked) {
        GuardedRanked g;
        g.ranked = rc;
        if (guards) g.guard = checkSongGuards(candidates[rc.index].metrics);
        if (!gatePassed.empty()) g.gatePassed = gatePassed[rc.index];
        g.eligible = g.guard.passed && (!requireGate || g.gatePassed.value_or(false));
        (g.eligible ? eligible : rest).push_back(std::move(g));
    }
    for (auto& g : eligible) out.ranked.push_back(std::move(g));
    for (auto& g : rest) out.ranked.push_back(std::move(g));
    for (std::size_t i = 0; i < out.ranked.size(); ++i) out.ranked[i].rank = i;
    return out;
}

}  // namespace mg::evo
