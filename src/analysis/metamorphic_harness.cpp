// MG-711 (R6-137) property-based harness: seeded generation, relation runner, greedy shrinker. See the header and
// specs/711-mg-711-property-based-harness-with-seeded-generation-an/contracts/property-harness.md. Qt-free, offline.
#include "midigenesis/analysis/metamorphic_harness.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "metric_families.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/random.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"

namespace mg::analysis::pbt {

namespace {

std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

constexpr int kDrumChannel = 9;

bool isDrumTrack(const Track& t) { return t.channel == kDrumChannel || t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

[[maybe_unused]] std::string fmtNum(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

void renumber(Composition& c) {
    StableId id = 1;
    for (auto& t : c.tracks) {
        t.id = id++;
        t.sortEvents();
        for (auto& n : t.notes) n.id = id++;
    }
}

Tick songEnd(const Composition& c) {
    Tick e = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) e = std::max(e, n.end());
    return e;
}

int barsOf(const Composition& c) {
    const Tick e = songEnd(c);
    if (e <= 0) return 0;
    return c.timeMap.tickToBar(e - 1).bar + 1;
}

}  // namespace

std::uint64_t caseSeed(std::uint64_t seed, std::uint64_t index) { return splitmix64(seed ^ splitmix64(index + 1)); }

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

static bool hasPitchedNote(const Composition& c) {
    for (const auto& t : c.tracks)
        if (!isDrumTrack(t) && !t.notes.empty()) return true;
    return false;
}

Composition generateScore(std::uint64_t seed, const GenSize& sizeIn) {
    GenSize size = sizeIn;
    size.maxTracks = std::clamp(size.maxTracks, 1, 8);
    size.maxBars = std::clamp(size.maxBars, 1, 64);
    size.maxNotesPerBar = std::clamp(size.maxNotesPerBar, 0, 32);
    RandomStream rng(seed);
    Composition c;
    c.title = "pbt case";
    c.timeMap = TimeMap(480);
    const int bars = rng.range(1, size.maxBars);
    const int num0 = rng.chance(0.75) ? 4 : 3;
    c.timeMap.setMeter(0, num0, 4);
    if (bars > 2 && rng.chance(0.25)) c.timeMap.setMeter(rng.range(1, bars - 1), num0 == 4 ? 3 : 4, 4);
    c.timeMap.setTempo(0, static_cast<double>(rng.range(60, 180)));
    const int tempoChanges = bars > 1 ? rng.range(0, 2) : 0;
    // Two draws in one call have no defined order in C++; the tempo is drawn first, as MSVC evaluated it
    // (docs/lab/macos.md MAC-DET-001; Clang drew the bar first).
    for (int i = 0; i < tempoChanges; ++i) {
        const double bpm = static_cast<double>(rng.range(60, 180));
        c.timeMap.setTempo(c.timeMap.barToTick(rng.range(1, bars - 1)), bpm);
    }
    c.key.tonic = rng.range(0, 11);
    c.key.scale = rng.chance(0.5) ? "major" : "minor";
    const int ppq = c.timeMap.ppq();
    const Tick sixteenth = ppq / 4;
    const int pitched = rng.range(1, size.maxTracks);
    static const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Pad, TrackRole::Piano, TrackRole::Strings,
                                      TrackRole::Guitar, TrackRole::Winds, TrackRole::Brass};
    for (int i = 0; i < pitched; ++i) {
        Track t;
        t.role = roles[i];
        t.name = roleName(t.role) + std::to_string(i);
        t.channel = i;  // 0..7, never 9
        const bool bass = t.role == TrackRole::Bass;
        for (int b = 0; b < bars; ++b) {
            const Tick barStart = c.timeMap.barToTick(b);
            const Tick barLen = c.timeMap.ticksPerBar(b);
            const int n = rng.range(0, size.maxNotesPerBar);
            for (int k = 0; k < n; ++k) {
                Note note;
                const Tick slots = barLen / sixteenth;
                note.start = barStart + static_cast<Tick>(rng.below(static_cast<std::uint64_t>(slots))) * sixteenth;
                if (rng.chance(0.125)) note.start += rng.range(1, static_cast<int>(sixteenth) - 1);
                note.duration = static_cast<Tick>(rng.range(1, 16)) * sixteenth;
                note.pitch = bass ? rng.range(28, 55) : rng.range(36, 96);
                note.velocity = rng.range(30, 120);
                t.notes.push_back(note);
            }
        }
        c.tracks.push_back(std::move(t));
    }
    if (size.drums && rng.chance(0.5)) {
        Track d;
        d.role = TrackRole::Drums;
        d.name = "Drums";
        d.channel = kDrumChannel;
        for (int b = 0; b < bars; ++b) {
            const Tick barStart = c.timeMap.barToTick(b);
            const Tick barLen = c.timeMap.ticksPerBar(b);
            for (Tick t = 0; t < barLen; t += 2 * sixteenth)
                if (rng.chance(0.5)) {
                    Note note;
                    note.start = barStart + t;
                    note.duration = sixteenth;
                    note.pitch = rng.range(35, 51);
                    note.velocity = rng.range(40, 120);
                    d.notes.push_back(note);
                }
        }
        c.tracks.push_back(std::move(d));
    }
    // One chord per bar: random root, major or minor triad.
    for (int b = 0; b < bars; ++b) {
        ChordEvent ch;
        ch.start = c.timeMap.barToTick(b);
        ch.duration = c.timeMap.ticksPerBar(b);
        ch.root = rng.range(0, 11);
        const bool minor = rng.chance(0.5);
        ch.pitchClasses = {ch.root, (ch.root + (minor ? 3 : 4)) % 12, (ch.root + 7) % 12};
        static const char* names[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
        ch.symbol = std::string(names[ch.root]) + (minor ? "m" : "");
        c.chords.push_back(ch);
    }
    if (size.sections) {
        const int count = std::min(bars, rng.range(1, 3));
        int start = 0;
        static const char* types[] = {"verse", "chorus", "bridge"};
        for (int s = 0; s < count; ++s) {
            Section sec;
            const int remaining = bars - start;
            sec.bars = s + 1 == count ? remaining : rng.range(1, remaining - (count - s - 1));
            sec.startBar = start;
            sec.type = types[s];
            sec.label = std::string(types[s]) + std::to_string(s);
            sec.energy = rng.range(1, 9) / 10.0;
            start += sec.bars;
            c.sections.push_back(sec);
        }
    }
    renumber(c);
    return c;
}

RelationCase drawCase(const std::string& relation, std::uint64_t seed, const Composition& score) {
    RandomStream rng(splitmix64(seed ^ 0x5EEDu));
    RelationCase c;
    c.relation = relation;
    auto perm = [&](int n) {
        std::vector<int> p(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) p[static_cast<std::size_t>(i)] = i;
        for (int i = n - 1; i > 0; --i) std::swap(p[static_cast<std::size_t>(i)], p[static_cast<std::size_t>(rng.range(0, i))]);
        return p;
    };
    if (relation == "transpose") {
        int k = rng.range(1, 11);
        if (rng.chance(0.5)) k = -k;
        c.params.semitones = k;
        c.description = "transpose " + std::string(k > 0 ? "+" : "") + std::to_string(k);
    } else if (relation == "tempo_scale") {
        static const Rational f[] = {{1, 2}, {3, 4}, {3, 2}, {2, 1}, {2, 3}, {4, 3}};
        c.params.factor = f[rng.range(0, 5)];
        c.description = "tempo_scale x" + std::to_string(c.params.factor.num) + "/" + std::to_string(c.params.factor.den);
    } else if (relation == "time_shift:bars") {
        c.params.unit = mr::ShiftUnit::Bars;
        c.params.amount = rng.range(1, 3);
        c.description = "time_shift +" + std::to_string(c.params.amount) + " bars";
    } else if (relation == "time_shift:ticks") {
        c.params.unit = mr::ShiftUnit::Ticks;
        const int beat = static_cast<int>(score.timeMap.ticksPerBeat(0));
        c.params.amount = rng.range(1, std::max(1, beat - 1));
        c.description = "time_shift +" + std::to_string(c.params.amount) + " ticks";
    } else if (relation == "track_reorder") {
        c.params.permutation = perm(static_cast<int>(score.tracks.size()));
        c.description = "track_reorder";
    } else if (relation == "channel_remap") {
        std::vector<int> others;
        for (int ch = 0; ch < 16; ++ch)
            if (ch != kDrumChannel) others.push_back(ch);
        const auto p = perm(static_cast<int>(others.size()));
        c.params.permutation.assign(16, 0);
        c.params.permutation[kDrumChannel] = kDrumChannel;
        for (std::size_t i = 0; i < others.size(); ++i) c.params.permutation[static_cast<std::size_t>(others[i])] = others[static_cast<std::size_t>(p[i])];
        c.description = "channel_remap";
    } else if (relation == "velocity_scale") {
        c.description = "velocity_scale x0.82 (MG-287)";
    } else {
        c.description = relation;
    }
    if (!c.params.permutation.empty() && (relation == "track_reorder" || relation == "channel_remap")) {
        c.description += " [";
        for (std::size_t i = 0; i < c.params.permutation.size(); ++i) c.description += (i ? "," : "") + std::to_string(c.params.permutation[i]);
        c.description += "]";
    }
    return c;
}

Applied applyCase(const Composition& score, const RelationCase& c) {
    Applied a;
    a.score = score;
    auto take = [&](Result<mr::CaseResult<Composition>> r) {
        if (!r.ok()) {
            a.outcome = mr::CaseOutcome::Inapplicable;
            a.reason = r.error().code;
            return;
        }
        a.outcome = r.value().outcome;
        a.reason = r.value().reason;
        a.score = std::move(r.value().value);
    };
    const auto& p = c.params;
    if (c.relation == "transpose") take(mr::transpose(score, p.semitones));
    else if (c.relation == "tempo_scale") take(mr::scaleTempo(score, p.factor));
    else if (c.relation == "time_shift:bars" || c.relation == "time_shift:ticks") take(mr::shiftTime(score, p.unit, p.amount));
    else if (c.relation == "track_reorder") take(mr::reorderTracks(score, p.permutation));
    else if (c.relation == "channel_remap") take(mr::remapChannels(score, p.permutation));
    else if (c.relation == "enharmonic_respell") {
        auto r = mr::respellComposition(score);
        a.outcome = r.outcome;
        a.score = std::move(r.value);
    } else if (c.relation == "velocity_scale") {
        for (auto& t : a.score.tracks)
            for (auto& n : t.notes) n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * kVelocityScale)), 1, 127);
    } else if (c.relation == "section_reorder") {
        a.outcome = mr::CaseOutcome::Inapplicable;
        a.reason = "section_reorder.needs_mgl_document";
    } else {
        a.outcome = mr::CaseOutcome::Inapplicable;
        a.reason = "pbt.unknown_relation";
    }
    return a;
}

std::string verdictName(Verdict v) {
    switch (v) {
        case Verdict::Pass: return "pass";
        case Verdict::Violation: return "violation";
        case Verdict::Inapplicable: return "inapplicable";
        case Verdict::Unknown: return "unknown";
        case Verdict::NotCheckable: return "not_checkable";
    }
    return "pass";
}

Verdict judge(const MetricRelation& decl, std::optional<double> before, std::optional<double> after, const RelationCase& c) {
    if (decl.kind == "invariant") {
        if (!before || !after) return Verdict::Unknown;
        return std::fabs(*after - *before) <= decl.tolerance ? Verdict::Pass : Verdict::Violation;
    }
    if (decl.kind == "equivariant" && decl.map == "x 1/f" && c.relation == "tempo_scale") {
        if (!before || !after) return Verdict::Unknown;
        const double expect = *before * static_cast<double>(c.params.factor.den) / static_cast<double>(c.params.factor.num);
        return std::fabs(*after - expect) <= 1e-5 * std::max(1.0, std::fabs(*before)) ? Verdict::Pass : Verdict::Violation;
    }
    return Verdict::NotCheckable;
}

std::optional<MetricUnderTest> registryMetric(const std::string& id, const std::string& relation) {
    const MetricSpec* spec = findMetricSpec(id);
    if (!spec || spec->family == "audio") return std::nullopt;
    MetricUnderTest m;
    m.id = id;
    bool found = false;
    for (const auto& r : spec->card.relations)
        if (r.relation == relation) { m.decl = r; found = true; }
    if (!found) return std::nullopt;
    if (spec->baseline) {
        m.fn = [id](const Composition& c) -> std::optional<double> {
            for (const auto& v : computeMetrics(c))
                if (v.id == id) return v.unknown ? std::nullopt : std::optional<double>(v.value);
            return std::nullopt;
        };
    } else {
        const std::string family = spec->family;
        m.fn = [id, family](const Composition& c) -> std::optional<double> {
            for (const auto& v : detail::computeFamilyMetrics(c, family))
                if (v.id == id) return v.unknown ? std::nullopt : std::optional<double>(v.raw);
            return std::nullopt;
        };
    }
    return m;
}

namespace {

struct Eval {
    Verdict verdict = Verdict::Pass;
    std::optional<double> before, after;
    Applied applied;
};

Eval evaluate(const MetricUnderTest& m, const Composition& score, const RelationCase& c) {
    Eval e;
    e.applied = applyCase(score, c);
    if (e.applied.outcome == mr::CaseOutcome::Inapplicable) {
        e.verdict = Verdict::Inapplicable;
        return e;
    }
    e.before = m.fn(score);
    e.after = m.fn(e.applied.score);
    e.verdict = judge(m.decl, e.before, e.after, c);
    return e;
}

// Candidate reductions of one pass, in a fixed order.
std::vector<Composition> candidates(const Composition& c, int pass) {
    std::vector<Composition> out;
    switch (pass) {
        case 0:  // drop a track
            for (std::size_t i = 0; i < c.tracks.size() && c.tracks.size() > 1; ++i) {
                Composition x = c;
                x.tracks.erase(x.tracks.begin() + static_cast<std::ptrdiff_t>(i));
                out.push_back(std::move(x));
            }
            break;
        case 1:  // drop a section (its bars' notes go with it; later sections keep their bars)
            for (std::size_t i = 0; i < c.sections.size(); ++i) {
                Composition x = c;
                const auto s = x.sections[i];
                const Tick a = x.timeMap.barToTick(s.startBar), b = x.timeMap.barToTick(s.startBar + s.bars);
                for (auto& t : x.tracks)
                    t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= a && n.start < b; }), t.notes.end());
                x.sections.erase(x.sections.begin() + static_cast<std::ptrdiff_t>(i));
                out.push_back(std::move(x));
            }
            if (!c.sections.empty()) {
                Composition x = c;
                x.sections.clear();
                out.push_back(std::move(x));
            }
            break;
        case 2: {  // drop the notes starting in one bar
            const int bars = barsOf(c);
            for (int b = 0; b < bars; ++b) {
                Composition x = c;
                const Tick a = x.timeMap.barToTick(b), e = x.timeMap.barToTick(b + 1);
                std::size_t removed = 0;
                for (auto& t : x.tracks) {
                    const auto before = t.notes.size();
                    t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= a && n.start < e; }), t.notes.end());
                    removed += before - t.notes.size();
                }
                if (removed) out.push_back(std::move(x));
            }
            break;
        }
        case 3:  // drop one note
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
                for (std::size_t ni = 0; ni < c.tracks[ti].notes.size(); ++ni) {
                    Composition x = c;
                    x.tracks[ti].notes.erase(x.tracks[ti].notes.begin() + static_cast<std::ptrdiff_t>(ni));
                    out.push_back(std::move(x));
                }
            break;
        case 4:  // halve one duration (at least a sixteenth)
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
                for (std::size_t ni = 0; ni < c.tracks[ti].notes.size(); ++ni) {
                    const Tick s = c.timeMap.ppq() / 4;
                    const Tick d = c.tracks[ti].notes[ni].duration;
                    if (d <= s) continue;
                    Composition x = c;
                    x.tracks[ti].notes[ni].duration = std::max(s, d / 2);
                    out.push_back(std::move(x));
                }
            break;
        case 5: {  // simplify values: chords off, tempo map to one tempo, velocities 100, pitches an octave nearer 60
            if (!c.chords.empty()) {
                Composition x = c;
                x.chords.clear();
                out.push_back(std::move(x));
            }
            if (c.timeMap.tempos().size() > 1 || c.timeMap.microsAt(0) != 500000) {
                Composition x = c;
                TimeMap tm(c.timeMap.ppq());
                for (const auto& m : c.timeMap.meters()) tm.setMeter(m.bar, m.numerator, m.denominator);
                tm.setTempoMicros(0, 500000);
                x.timeMap = tm;
                out.push_back(std::move(x));
            }
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
                for (std::size_t ni = 0; ni < c.tracks[ti].notes.size(); ++ni) {
                    const Note& n = c.tracks[ti].notes[ni];
                    if (n.velocity != 100) {
                        Composition x = c;
                        x.tracks[ti].notes[ni].velocity = 100;
                        out.push_back(std::move(x));
                    }
                    if (!isDrumTrack(c.tracks[ti]) && std::abs(n.pitch - 60) >= 12) {
                        Composition x = c;
                        x.tracks[ti].notes[ni].pitch += n.pitch > 60 ? -12 : 12;
                        out.push_back(std::move(x));
                    }
                }
            break;
        }
        default: break;
    }
    return out;
}

}  // namespace

Counterexample shrinkCounterexample(const MetricUnderTest& m, const Composition& score, const RelationCase& c, int maxSteps) {
    Counterexample cx;
    cx.score = score;
    cx.relationCase = c;
    cx.originalNotes = noteCount(score);
    bool progress = true;
    while (progress && cx.stepsTried < maxSteps) {
        progress = false;
        for (int pass = 0; pass < 6 && cx.stepsTried < maxSteps; ++pass) {
            bool passProgress = true;
            while (passProgress && cx.stepsTried < maxSteps) {
                passProgress = false;
                for (auto& cand : candidates(cx.score, pass)) {
                    if (cx.stepsTried >= maxSteps) break;
                    if (!hasPitchedNote(cand)) continue;  // never remove the last pitched note
                    ++cx.stepsTried;
                    renumber(cand);
                    const Eval e = evaluate(m, cand, c);
                    if (e.verdict != Verdict::Violation) continue;
                    cx.score = std::move(cand);
                    ++cx.stepsAccepted;
                    passProgress = progress = true;
                    break;
                }
            }
        }
    }
    cx.endReason = cx.stepsTried >= maxSteps ? "step_limit" : "fixpoint";
    const Eval e = evaluate(m, cx.score, c);
    cx.before = e.before;
    cx.after = e.after;
    cx.notes = noteCount(cx.score);
    return cx;
}

RunReport runProperty(const MetricUnderTest& m, const std::string& relation, const RunConfig& cfg) {
    RunReport r;
    r.metric = m.id;
    r.relation = relation;
    r.kind = m.decl.kind;
    r.map = m.decl.map;
    r.tolerance = m.decl.tolerance;
    r.seed = cfg.seed;
    for (int i = 0; i < cfg.cases; ++i) {
        ++r.cases;
        const std::uint64_t cs = caseSeed(cfg.seed, static_cast<std::uint64_t>(i));
        const Composition score = generateScore(cs, cfg.size);
        const RelationCase c = drawCase(relation, cs, score);
        const Eval e = evaluate(m, score, c);
        if (e.verdict == Verdict::Inapplicable) {
            ++r.inapplicable[e.applied.reason.empty() ? "inapplicable" : e.applied.reason];
            continue;
        }
        if (e.applied.outcome == mr::CaseOutcome::Identity) ++r.identity;
        else ++r.applied;
        switch (e.verdict) {
            case Verdict::Pass: ++r.passed; break;
            case Verdict::Unknown: ++r.unknown; break;
            case Verdict::NotCheckable: ++r.notCheckable; break;
            case Verdict::Violation:
                ++r.violations;
                if (r.firstViolation < 0) {
                    r.firstViolation = i;
                    if (cfg.shrink) {
                        r.counterexample = shrinkCounterexample(m, score, c, cfg.maxShrinkSteps);
                    } else {
                        Counterexample cx;
                        cx.score = score;
                        cx.relationCase = c;
                        cx.before = e.before;
                        cx.after = e.after;
                        cx.notes = cx.originalNotes = noteCount(score);
                        cx.endReason = "not_shrunk";
                        r.counterexample = cx;
                    }
                    r.counterexample->caseIndex = i;
                    r.counterexample->caseSeed = cs;
                }
                break;
            case Verdict::Inapplicable: break;
        }
        if (r.violations && cfg.stopAtFirstViolation) break;
    }
    if (r.violations == 0 && r.passed > 0) r.detectableRateBound = 3.0 / static_cast<double>(r.passed);
    return r;
}

namespace {
Json optNum(std::optional<double> v) { return v ? Json(*v) : Json(); }
Json caseJson(const RelationCase& c) {
    Json j = Json::object();
    j[std::string("relation")] = c.relation;
    j[std::string("description")] = c.description;
    j[std::string("semitones")] = c.params.semitones;
    j[std::string("factor")] = std::to_string(c.params.factor.num) + "/" + std::to_string(c.params.factor.den);
    j[std::string("amount")] = c.params.amount;
    Json p = Json::array();
    for (int v : c.params.permutation) p.mutArray().push_back(Json(v));
    j[std::string("permutation")] = p;
    return j;
}
Json counterexampleJson(const RunReport& r, const Counterexample& cx) {
    Json j = Json::object();
    j[std::string("schema")] = kCounterexampleSchema;
    j[std::string("metric")] = r.metric;
    j[std::string("relation")] = r.relation;
    j[std::string("kind")] = r.kind;
    j[std::string("tolerance")] = r.tolerance;
    j[std::string("seed")] = std::to_string(r.seed);
    j[std::string("case_index")] = cx.caseIndex;
    j[std::string("case_seed")] = std::to_string(cx.caseSeed);
    j[std::string("case")] = caseJson(cx.relationCase);
    j[std::string("before")] = optNum(cx.before);
    j[std::string("after")] = optNum(cx.after);
    j[std::string("notes")] = static_cast<std::int64_t>(cx.notes);
    j[std::string("original_notes")] = static_cast<std::int64_t>(cx.originalNotes);
    j[std::string("steps_tried")] = cx.stepsTried;
    j[std::string("steps_accepted")] = cx.stepsAccepted;
    j[std::string("end_reason")] = cx.endReason;
    return j;
}
}  // namespace

Json reportJson(const RunReport& r) {
    Json j = Json::object();
    j[std::string("schema")] = kRunSchema;
    j[std::string("metric")] = r.metric;
    j[std::string("relation")] = r.relation;
    j[std::string("kind")] = r.kind;
    j[std::string("map")] = r.map;
    j[std::string("tolerance")] = r.tolerance;
    j[std::string("seed")] = std::to_string(r.seed);
    j[std::string("cases")] = r.cases;
    j[std::string("applied")] = r.applied;
    j[std::string("identity")] = r.identity;
    Json inap = Json::object();
    for (const auto& [k, v] : r.inapplicable) inap[k] = v;
    j[std::string("inapplicable")] = inap;
    j[std::string("unknown")] = r.unknown;
    j[std::string("not_checkable")] = r.notCheckable;
    j[std::string("passed")] = r.passed;
    j[std::string("violations")] = r.violations;
    j[std::string("first_violation")] = r.firstViolation;
    j[std::string("detectable_rate_bound")] = optNum(r.detectableRateBound);
    j[std::string("bound_rule")] = "rule of three: 3 / passed cases, 95% upper bound when no violation is found";
    j[std::string("counterexample")] = r.counterexample ? counterexampleJson(r, *r.counterexample) : Json();
    return j;
}

Result<CounterexampleFiles> counterexampleFiles(const RunReport& r) {
    if (!r.counterexample) return Result<CounterexampleFiles>::fail("pbt.no_counterexample", "the run found no violation");
    const auto& cx = *r.counterexample;
    CounterexampleFiles f;
    auto dec = mgl::decompile(cx.score);
    if (!dec.ok()) {
        std::string why = "decompile failed";
        for (const auto& d : dec.diagnostics)
            if (d.severity == mgl::Severity::Error) { why = d.code + ": " + d.message; break; }
        return Result<CounterexampleFiles>::fail("pbt.decompile", why);
    }
    auto text = mgl::formatText(*dec.document);
    if (!text.ok()) return Result<CounterexampleFiles>::fail("pbt.decompile", "the decompiled plan does not format");
    f.mgl = *text.text;
    f.smf = midi::writeSmf(midi::compositionToSmf(cx.score));
    Json j = counterexampleJson(r, cx);
    // The codes are gathered as strings and turned into one array (GCC 13 -Wmaybe-uninitialized on a pushed Json temporary).
    std::vector<std::string> codes;
    for (const auto& d : dec.diagnostics) codes.push_back(d.code);
    JsonArray warnings;
    warnings.reserve(codes.size());
    for (const auto& c : codes) warnings.emplace_back(c);
    j[std::string("decompiler_diagnostics")] = Json(std::move(warnings));
    f.json = j.dump(2) + "\n";
    return f;
}

MetricUnderTest canaryMetric() {
    MetricUnderTest m;
    m.id = kCanaryMetricId;
    m.decl.relation = "transpose";
    m.decl.kind = "invariant";
    m.decl.tolerance = 1e-9;
    m.decl.reason = "harness self-check: the value reads absolute pitch, so transposition must break the declared invariance";
    m.fn = [](const Composition& c) -> std::optional<double> {
        double sum = 0;
        int n = 0;
        for (const auto& t : c.tracks)
            if (!isDrumTrack(t))
                for (const auto& x : t.notes) {
                    sum += x.pitch;
                    ++n;
                }
        if (n == 0) return std::nullopt;
        return sum / n;
    };
    return m;
}

}  // namespace mg::analysis::pbt
