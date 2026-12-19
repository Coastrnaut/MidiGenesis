// MG-273 metric calibration (see calibration.h). The built-in reference pieces are original synthetic material built
// by the fixed rules below (no corpus, no copied music, no human ratings); bands describe these pieces only.
// Quantiles: Hyndman and Fan 1996 definition 7 (register S110). Split before fitting (held-out check, S042).
// Two-sided fit: descriptors are not preferences (S020, S022). Qt-free, deterministic.
#include "midigenesis/analysis/calibration.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "metric_families.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

std::string splitName(CalibrationSplit s) { return s == CalibrationSplit::HeldOut ? "held_out" : "calibration"; }

std::string perturbationName(Perturbation k) {
    switch (k) {
        case Perturbation::Transpose: return "transpose";
        case Perturbation::Tempo: return "tempo";
        case Perturbation::Velocity: return "velocity";
        case Perturbation::Thin: return "thin";
    }
    return "transpose";
}

namespace {

constexpr const char* kProvenance =
    "synthetic original fixture (MG-273); hand-constructed by fixed rules in src/analysis/calibration.cpp; "
    "not a corpus; no copied music; no human ratings";

// ---------------- built-in reference pieces ----------------
struct Builder {
    Composition c;
    theory::Scale scale;
    std::vector<theory::Chord> chords;  // one per bar
    Builder(int tonic, const std::string& scaleName, double bpm, const std::vector<std::string>& prog, int bars) {
        c.key = {tonic, scaleName};
        c.timeMap.setTempo(0, bpm);
        scale = theory::findScale(scaleName).value();
        for (int b = 0; b < bars; ++b) {
            const std::string& roman = prog[static_cast<std::size_t>(b) % prog.size()];
            auto ch = theory::romanToChord(roman, c.key).value();
            chords.push_back(ch);
            c.chords.push_back({c.timeMap.barToTick(b), 1920, ch.symbol(), roman, ch.root, ch.pitchClasses(), -1, false});
        }
    }
    Track track(TrackRole r, int ch) {
        Track t; t.id = c.allocateId(); t.role = r; t.channel = ch; t.name = roleName(r); return t;
    }
    void note(Track& t, Tick s, Tick d, int p, int v, const std::string& motif = {}) {
        Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = std::clamp(p, 0, 127); n.velocity = std::clamp(v, 1, 127);
        n.motifId = motif;
        t.notes.push_back(n);
    }
    // pitch of pitch class pc in the octave starting at `base` (base .. base + 11)
    static int near(int pc, int base) { return base + ((pc - base) % 12 + 12) % 12; }
    // scale degree index (0-based) of the chord root, else 0
    int rootDegree(std::size_t bar) const { return std::max(0, theory::degreeOf(chords[bar].root, c.key.tonic, scale)); }
    int melodic(int degree, int tonicPitch) const { return theory::degreeToPitch(degree, tonicPitch, scale); }
};

Composition commonPractice(int v) {
    static const std::vector<std::vector<std::string>> progs = {{"I", "IV", "V", "I"}, {"I", "vi", "ii", "V"}, {"I", "ii", "V", "I"}};
    const int tonic = (v * 5) % 12;
    Builder b(tonic, "major", 90.0 + (v % 3) * 5.0, progs[static_cast<std::size_t>(v % 3)], 8);
    b.c.sections = {{"a", "verse", 0, 4, 0.4, 0.4, false}, {"b", "verse", 4, 4, 0.6, 0.6, false}};
    b.c.motifs.push_back({"m1", {0, 1, 2, 1}, {480, 480, 480, 480}, "synthetic calibration fixture"});
    Track lead = b.track(TrackRole::Lead, 0), strings = b.track(TrackRole::Strings, 1), bass = b.track(TrackRole::Bass, 2);
    static const int steps[8] = {0, 1, 2, 1, 0, -1, 0, 2};
    const int tonicPitch = Builder::near(tonic, 67);
    int i = 0;
    for (int bar = 0; bar < 8; ++bar) {
        const Tick t0 = b.c.timeMap.barToTick(bar);
        const auto& ch = b.chords[static_cast<std::size_t>(bar)];
        const int deg = b.rootDegree(static_cast<std::size_t>(bar));
        const bool halves = bar % 2 == 1;
        for (int k = 0; k < (halves ? 2 : 4); ++k, ++i) {
            const Tick d = halves ? 960 : 480;
            const std::string motif = (bar == 0 || bar == 4) ? "m1" : "";
            b.note(lead, t0 + k * d, d - 40, b.melodic(deg + steps[(i + v) % 8], tonicPitch), 70 + ((i * 7 + v) % 5) * 6, motif);
        }
        for (int pc : ch.pitchClasses()) b.note(strings, t0, 1800, Builder::near(pc, 55), 62 + (bar % 4) * 4);
        b.note(strings, t0, 1800, Builder::near(ch.root, 55) + 12, 60);
        b.note(bass, t0, 900, Builder::near(ch.root, 36), 80);
        b.note(bass, t0 + 960, 900, Builder::near(ch.root, 36), 72);
    }
    b.c.tracks = {lead, strings, bass};
    return b.c;
}

Composition popRock(int v) {
    static const std::vector<std::vector<std::string>> progs = {{"I", "V", "vi", "IV"}, {"vi", "IV", "I", "V"}, {"I", "IV", "vi", "V"}};
    static const std::vector<std::vector<int>> rhythms = {{0, 1, 3, 4, 6}, {0, 2, 3, 5, 6, 7}, {1, 2, 4, 5, 7}};
    const int tonic = (v * 5) % 12;
    Builder b(tonic, "major", 110.0 + (v % 3) * 10.0, progs[static_cast<std::size_t>(v % 3)], 8);
    b.c.sections = {{"v", "verse", 0, 4, 0.5, 0.4, false}, {"c", "chorus", 4, 4, 0.8, 0.6, false}};
    Track lead = b.track(TrackRole::Lead, 0), gtr = b.track(TrackRole::Guitar, 1), bass = b.track(TrackRole::Bass, 2), drums = b.track(TrackRole::Drums, 9);
    const int tonicPitch = Builder::near(tonic, 64);
    const auto& rhythm = rhythms[static_cast<std::size_t>((v / 3) % 3)];
    int i = 0;
    for (int bar = 0; bar < 8; ++bar) {
        const Tick t0 = b.c.timeMap.barToTick(bar);
        const auto& ch = b.chords[static_cast<std::size_t>(bar)];
        const int deg = b.rootDegree(static_cast<std::size_t>(bar));
        const int lift = bar >= 4 ? 10 : 0;
        for (std::size_t k = 0; k < rhythm.size(); ++k, ++i) {
            const int step = (i / 2) % 3;  // repeated notes in pairs
            b.note(lead, t0 + rhythm[k] * 240, 220, b.melodic(deg + step + (bar >= 4 ? 2 : 0), tonicPitch), 82 + lift + (k == 0 ? 8 : 0));
        }
        for (int beat = 0; beat < 4; ++beat)
            for (int pc : ch.pitchClasses()) b.note(gtr, t0 + beat * 480, 400, Builder::near(pc, 52), beat % 2 ? 75 : 90);
        for (int e = 0; e < 8; ++e) b.note(bass, t0 + e * 240, 220, Builder::near(ch.root, 33), e % 2 ? 80 : 95);
        for (int beat = 0; beat < 4; ++beat) b.note(drums, t0 + beat * 480, 120, beat % 2 ? 38 : 36, beat % 2 ? 100 : 110);
        if (v % 2) b.note(drums, t0 + 5 * 240, 120, 36, 90);
        for (int e = 0; e < 8; ++e) b.note(drums, t0 + e * 240, 60, 42, e % 2 ? 55 : 70);
    }
    b.c.tracks = {lead, gtr, bass, drums};
    return b.c;
}

Composition electronic(int v) {
    static const std::vector<std::vector<std::string>> progs = {{"i", "VI", "III", "VII"}, {"i", "iv", "VI", "V"}, {"i", "VII", "VI", "VII"}};
    const int tonic = (v * 5) % 12;
    Builder b(tonic, "minor", 120.0 + (v % 3) * 4.0, progs[static_cast<std::size_t>(v % 3)], 8);
    b.c.sections = {{"b", "build", 0, 4, 0.4, 0.5, false}, {"d", "climax", 4, 4, 0.9, 0.7, false}};
    Track pad = b.track(TrackRole::Pad, 1), arp = b.track(TrackRole::Arpeggio, 3), bass = b.track(TrackRole::Bass, 2), drums = b.track(TrackRole::Drums, 9);
    const int arpStart = v % 3;  // the arpeggio enters after 0..2 bars
    for (int bar = 0; bar < 8; ++bar) {
        const Tick t0 = b.c.timeMap.barToTick(bar);
        const auto& ch = b.chords[static_cast<std::size_t>(bar)];
        auto pcs = ch.pitchClasses();
        for (int pc : pcs) b.note(pad, t0, 1920, Builder::near(pc, 60), 60);
        if (bar >= arpStart) {
            std::vector<int> up;
            for (int pc : pcs) up.push_back(Builder::near(pc, 72));
            std::sort(up.begin(), up.end());
            std::vector<int> seq = up;
            if (v % 2) for (std::size_t k = up.size(); k-- > 1;) if (k + 1 < up.size()) seq.push_back(up[k]);  // up-down
            for (int s = 0; s < 16; ++s) b.note(arp, t0 + s * 120, 100, seq[static_cast<std::size_t>(s) % seq.size()], s % 4 == 0 ? 92 : 70);
        }
        for (int e = 1; e < 8; e += 2) b.note(bass, t0 + e * 240, 200, Builder::near(ch.root, 36), 100);
        for (int beat = 0; beat < 4; ++beat) b.note(drums, t0 + beat * 480, 120, 36, 115);
        for (int e = 1; e < 8; e += 2) b.note(drums, t0 + e * 240, 60, 42, 75);
        if (bar >= 4) for (int beat = 1; beat < 4; beat += 2) b.note(drums, t0 + beat * 480, 120, 39, 100);
    }
    b.c.tracks = {pad, arp, bass, drums};
    return b.c;
}

// ---------------- statistics ----------------
double clamp01(double x) { return std::min(1.0, std::max(0.0, x)); }

std::map<std::string, MetricValue> byId(const std::vector<MetricValue>& v) {
    std::map<std::string, MetricValue> m;
    for (const auto& x : v) m.emplace(x.id, x);
    return m;
}

Json optionalNumber(bool present, double v) { return present ? Json(v) : Json(); }
Json numbers(const std::vector<double>& v) {
    JsonArray a;
    for (double x : v) a.push_back(Json(x));
    return Json(std::move(a));
}

// ---------------- perturbations ----------------
Composition perturbed(const Composition& c, Perturbation kind, int k) {
    Composition p = c;
    switch (kind) {
        case Perturbation::Transpose:
            for (auto& t : p.tracks)
                if (detail::isPitched(t)) for (auto& n : t.notes) n.pitch = std::clamp(n.pitch + k, 0, 127);
            break;
        case Perturbation::Tempo: {
            const auto tempos = c.timeMap.tempos();
            for (const auto& tc : tempos) p.timeMap.setTempo(tc.tick, tc.bpm() * (1.0 + 0.1 * k));
            break;
        }
        case Perturbation::Velocity:
            for (auto& t : p.tracks)
                for (auto& n : t.notes) n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * (1.0 - 0.06 * k))), 1, 127);
            break;
        case Perturbation::Thin:
            for (auto& t : p.tracks) {
                std::vector<Note> kept;
                for (std::size_t i = 0; i < t.notes.size(); ++i)
                    if (static_cast<int>(i % 8) >= k) kept.push_back(t.notes[i]);
                t.notes = std::move(kept);
            }
            break;
    }
    return p;
}

}  // namespace

std::vector<CalibrationReference> syntheticCalibrationSet() {
    std::vector<CalibrationReference> out;
    struct StyleBuild { const char* name; Composition (*build)(int); };
    const StyleBuild styles[] = {{"common_practice", commonPractice}, {"pop_rock", popRock}, {"electronic", electronic}};
    for (const auto& s : styles)
        for (int v = 0; v < 12; ++v) {
            CalibrationReference r;
            r.id = std::string(s.name) + "_" + std::to_string(v);
            r.style = s.name;
            r.split = v % 4 == 3 ? CalibrationSplit::HeldOut : CalibrationSplit::Calibration;
            r.provenance = kProvenance;
            r.composition = s.build(v);
            r.composition.title = "MG-273 synthetic reference " + r.id;
            r.composition.metadata["analysis.style"] = s.name;
            out.push_back(std::move(r));
        }
    return out;
}

namespace {

bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.channel == 9; }

// MG-1888 fixed-rule variants of one reference piece; `s` (1..3) is the strength, chosen from the source variant.
Composition richVariant(const Composition& src, const std::string& edit, int s) {
    Composition c = src;
    if (edit == "thin") {
        const int every = 2 + s;  // drop one note in every 3..5 of each pitched part
        for (auto& t : c.tracks) {
            if (isDrumTrack(t)) continue;
            std::vector<Note> kept;
            for (std::size_t i = 0; i < t.notes.size(); ++i)
                if (static_cast<int>(i % static_cast<std::size_t>(every)) != 1 || t.notes.size() < 4) kept.push_back(t.notes[i]);
            t.notes = std::move(kept);
        }
    } else if (edit == "dynamics") {
        int i = 0;
        for (auto& t : c.tracks)
            for (auto& n : t.notes) {
                const int swing = ((i++ * 7) % 9 - 4) * 3 * s;  // -12s..+12s around the written velocity
                n.velocity = std::clamp(n.velocity - 6 * s + swing, 1, 127);
            }
    } else if (edit == "length") {
        static const double factor[4] = {1.0, 0.5, 0.7, 0.85};
        for (auto& t : c.tracks)
            if (!isDrumTrack(t))
                for (auto& n : t.notes) n.duration = std::max<Tick>(30, static_cast<Tick>(std::lround(n.duration * factor[s])));
    } else if (edit == "timing") {
        int i = 0;
        for (auto& t : c.tracks) {
            if (isDrumTrack(t)) continue;
            for (auto& n : t.notes) n.start = std::max<Tick>(0, n.start + ((i++ * 5) % 7 - 3) * 4 * s);
            std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        }
    } else if (edit == "ending") {
        // contour: every (5 - s)th note of the melodic parts an octave away; ending: the last bar on the dominant
        for (auto& t : c.tracks) {
            if (isDrumTrack(t) || t.role == TrackRole::Bass || !(t.role == TrackRole::Lead || t.role == TrackRole::Arpeggio)) continue;
            for (std::size_t i = 0; i < t.notes.size(); ++i)
                if (static_cast<int>(i % static_cast<std::size_t>(5 - s)) == 2) {
                    auto& n = t.notes[i];
                    n.pitch = n.pitch + 12 <= 108 && i % 2 ? n.pitch + 12 : std::max(21, n.pitch - 12);
                }
        }
        if (!c.chords.empty()) {
            auto ch = theory::romanToChord("V", c.key);
            if (ch.ok()) {
                auto& last = c.chords.back();
                const Tick a = last.start, b = last.start + last.duration;
                const int shift = ((ch.value().root - last.root) % 12 + 12) % 12;
                last.symbol = ch.value().symbol();
                last.roman = "V";
                last.root = ch.value().root;
                last.pitchClasses = ch.value().pitchClasses();
                for (auto& t : c.tracks) {
                    if (isDrumTrack(t)) continue;
                    for (auto& n : t.notes)
                        if (n.start >= a && n.start < b) n.pitch = std::clamp(n.pitch + (shift > 6 ? shift - 12 : shift), 0, 127);
                }
            }
        }
    }
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

}  // namespace

std::vector<CalibrationReference> richCalibrationSet() {
    static const char* const kEdits[] = {"thin", "dynamics", "length", "timing", "ending"};
    const auto base = syntheticCalibrationSet();
    std::vector<CalibrationReference> out = base;
    for (std::size_t k = 0; k < base.size(); ++k) {
        const auto& src = base[k];
        for (int e = 0; e < 5; ++e) {
            CalibrationReference r;
            r.id = src.id + "_" + kEdits[e];
            r.style = src.style;
            r.split = src.split;
            r.provenance = std::string("synthetic original fixture (MG-1888, ") + kRichCalibrationSetVersion + "): fixed-rule '" + kEdits[e] +
                           "' variant of " + src.id + " built in src/analysis/calibration.cpp; not a corpus; no copied music; no human ratings";
            r.composition = richVariant(src.composition, kEdits[e], 1 + static_cast<int>((k + static_cast<std::size_t>(e)) % 3));
            r.composition.title = "MG-1888 synthetic reference " + r.id;
            out.push_back(std::move(r));
        }
    }
    return out;
}

bool degenerateBand(const TargetDistribution& t) { return t.sufficient && t.high - t.low <= 2.0 * kCalibrationBandMargin + 1e-9; }

StyleFit styleFit(const MetricValue& v, const CalibrationProfile& p, const std::string& style) {
    StyleFit f;
    f.target = findTarget(p, style, v.id);
    f.degenerate = f.target && degenerateBand(*f.target);
    f.calibrated = f.target && f.target->sufficient && !f.degenerate;
    f.fit = f.degenerate ? interpretMetric(v, style) : interpretCalibrated(v, p, style);
    return f;
}

std::vector<MetricValue> computeSymbolicMetrics(const Composition& c) {
    std::vector<MetricValue> all;
    for (const auto& m : computeMetrics(c)) {
        const MetricSpec* s = findMetricSpec(m.id);
        all.push_back({m.id, m.value, s ? s->units : std::string(), m.value, m.confidence, m.unknown, m.explanation});
    }
    std::set<std::string> done;
    for (const auto& s : metricRegistry()) {
        if (s.baseline || s.family == "audio" || !done.insert(s.family).second) continue;
        for (auto& v : detail::computeFamilyMetrics(c, s.family)) all.push_back(std::move(v));
    }
    auto ids = byId(all);
    std::vector<MetricValue> ordered;
    for (const auto& s : metricRegistry()) {
        if (s.family == "audio") continue;
        auto it = ids.find(s.id);
        ordered.push_back(it != ids.end() ? it->second : MetricValue{s.id, 0.0, s.units, 0.0, 0.0, true, "unknown: not computed"});
    }
    return ordered;
}

double quantile7(const std::vector<double>& sorted, double p) {
    if (sorted.size() == 1) return sorted.front();
    const double h = static_cast<double>(sorted.size() - 1) * p;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    if (lo + 1 >= sorted.size()) return sorted.back();
    return sorted[lo] + (h - static_cast<double>(lo)) * (sorted[lo + 1] - sorted[lo]);
}

Result<CalibrationProfile> calibrateMetrics(const std::vector<CalibrationReference>& refs) {
    if (refs.empty()) return Result<CalibrationProfile>::fail("calibration.empty_reference", "no reference pieces");
    std::set<std::string> ids, styles, calibrated;
    for (const auto& r : refs) {
        if (!ids.insert(r.id).second)
            return Result<CalibrationProfile>::fail("calibration.duplicate_reference", "reference id '" + r.id + "' occurs more than once (ids are unique across both splits)");
        styles.insert(r.style);
        if (r.split == CalibrationSplit::Calibration) calibrated.insert(r.style);
    }
    for (const auto& s : styles)
        if (!calibrated.count(s)) return Result<CalibrationProfile>::fail("calibration.empty_reference", "style '" + s + "' has no calibration-split reference");

    CalibrationProfile p;
    p.styles.assign(styles.begin(), styles.end());
    for (const auto& s : metricRegistry()) {
        if (s.family == "audio") p.notCalibrated.push_back(s.id);
        else p.metricIds.push_back(s.id);
    }
    std::vector<std::map<std::string, MetricValue>> values;
    values.reserve(refs.size());
    for (const auto& r : refs) {
        values.push_back(byId(computeSymbolicMetrics(r.composition)));
        (r.split == CalibrationSplit::HeldOut ? p.heldOutPieces : p.calibrationPieces)++;
    }
    std::size_t pooledIn = 0, pooledN = 0;
    for (const auto& style : p.styles) {
        for (const auto& id : p.metricIds) {
            TargetDistribution t;
            t.style = style;
            t.metricId = id;
            double confSum = 0.0;
            for (std::size_t i = 0; i < refs.size(); ++i) {
                if (refs[i].style != style) continue;
                const MetricValue& m = values[i].at(id);
                if (refs[i].split == CalibrationSplit::Calibration) {
                    ++t.total;
                    if (!m.unknown) { t.calibrationValues.push_back(m.value); confSum += m.confidence; }
                } else if (!m.unknown) {
                    t.heldOutValues.push_back(m.value);
                }
            }
            t.known = t.calibrationValues.size();
            t.heldOutKnown = t.heldOutValues.size();
            if (t.known > 0) {
                std::vector<double> v = t.calibrationValues;
                std::sort(v.begin(), v.end());
                t.min = v.front();
                t.max = v.back();
                double sum = 0.0;
                for (double x : v) sum += x;
                t.mean = sum / static_cast<double>(v.size());
                t.q10 = quantile7(v, 0.10);
                t.q25 = quantile7(v, 0.25);
                t.q50 = quantile7(v, 0.50);
                t.q75 = quantile7(v, 0.75);
                t.q90 = quantile7(v, 0.90);
                t.confidence = clamp01((static_cast<double>(t.known) / static_cast<double>(t.total)) *
                                       std::min(1.0, static_cast<double>(t.known) / kCalibrationFullSample) * (confSum / static_cast<double>(t.known)));
            }
            t.sufficient = t.known >= kCalibrationMinKnown;
            if (t.sufficient) {
                t.low = clamp01(t.q10 - kCalibrationBandMargin);
                t.high = clamp01(t.q90 + kCalibrationBandMargin);
                for (double x : t.heldOutValues) t.heldOutInside += (x >= t.low && x <= t.high) ? 1 : 0;
                if (t.heldOutKnown > 0) t.heldOutCoverage = static_cast<double>(t.heldOutInside) / static_cast<double>(t.heldOutKnown);
                pooledIn += t.heldOutInside;
                pooledN += t.heldOutKnown;
            }
            p.targets.push_back(std::move(t));
        }
    }
    if (pooledN > 0) p.heldOutCoverage = static_cast<double>(pooledIn) / static_cast<double>(pooledN);
    p.note = "Bands describe the given reference pieces (built-in set: synthetic original fixtures, not a corpus, no human ratings); "
             "they are fitted on the calibration split only and checked on the held-out split. Calibrated fit is a distance to "
             "the band, never a quality score. Audio preview descriptors are render-level and not calibrated.";
    return p;
}

const TargetDistribution* findTarget(const CalibrationProfile& p, const std::string& style, const std::string& metricId) {
    for (const auto& t : p.targets)
        if (t.style == style && t.metricId == metricId) return &t;
    return nullptr;
}

std::optional<double> calibratedFitValue(double normalized, const TargetDistribution& t) {
    if (!t.sufficient) return std::nullopt;
    if (normalized >= t.low && normalized <= t.high) return 1.0;
    const double d = normalized < t.low ? t.low - normalized : normalized - t.high;
    const double w = std::max(0.1, t.high - t.low);
    return std::max(0.0, 1.0 - d / w);
}

std::optional<double> calibratedFit(const MetricValue& v, const TargetDistribution& t) {
    if (v.unknown) return std::nullopt;
    return calibratedFitValue(v.value, t);
}

TargetFit interpretCalibrated(const MetricValue& v, const CalibrationProfile& p, const std::string& style) {
    if (v.unknown) return TargetFit::Unknown;
    const TargetDistribution* t = findTarget(p, style, v.id);
    if (!t || !t->sufficient) return interpretMetric(v, style);
    if (v.value < t->low) return TargetFit::Below;
    if (v.value > t->high) return TargetFit::Above;
    return TargetFit::Within;
}

Result<SensitivitySweep> sensitivitySweep(const Composition& c, Perturbation kind, int steps) {
    if (steps < 1 || steps > 12) return Result<SensitivitySweep>::fail("calibration.bad_options", "steps must be 1..12, got " + std::to_string(steps));
    SensitivitySweep s;
    s.perturbation = kind;
    s.steps = steps;
    std::vector<std::vector<MetricValue>> perStep;
    for (int k = 0; k <= steps; ++k) perStep.push_back(computeSymbolicMetrics(k == 0 ? c : perturbed(c, kind, k)));
    for (std::size_t m = 0; m < perStep.front().size(); ++m) {
        SweepRow r;
        r.metricId = perStep.front()[m].id;
        for (const auto& step : perStep) r.values.push_back(step[m].unknown ? std::nullopt : std::optional<double>(step[m].value));
        if (!r.values.front()) {
            r.classification = "unknown";
        } else {
            for (const auto& v : r.values)
                if (v) r.maxAbsChange = std::max(r.maxAbsChange, std::abs(*v - *r.values.front()));
            r.classification = r.maxAbsChange < 1e-9 ? "invariant" : "sensitive";
        }
        s.rows.push_back(std::move(r));
    }
    return s;
}

std::string calibrationReportJson(const CalibrationProfile& p) {
    Json root = Json::object();
    root[std::string("schema")] = kCalibrationSchemaVersion;
    root[std::string("note")] = p.note;
    root[std::string("provenance")] = kProvenance;
    JsonArray styles;
    for (const auto& s : p.styles) styles.push_back(Json(s));
    root[std::string("styles")] = Json(std::move(styles));
    root[std::string("calibration_pieces")] = static_cast<std::int64_t>(p.calibrationPieces);
    root[std::string("held_out_pieces")] = static_cast<std::int64_t>(p.heldOutPieces);
    root[std::string("held_out_coverage")] = optionalNumber(p.heldOutCoverage.has_value(), p.heldOutCoverage.value_or(0.0));
    JsonArray nc;
    for (const auto& id : p.notCalibrated) nc.push_back(Json(id));
    root[std::string("not_calibrated")] = Json(std::move(nc));
    JsonArray targets;
    for (const auto& t : p.targets) {
        Json j = Json::object();
        j[std::string("style")] = t.style;
        j[std::string("metric")] = t.metricId;
        j[std::string("total")] = static_cast<std::int64_t>(t.total);
        j[std::string("known")] = static_cast<std::int64_t>(t.known);
        j[std::string("sufficient")] = t.sufficient;
        const bool any = t.known > 0;
        j[std::string("min")] = optionalNumber(any, t.min);
        j[std::string("max")] = optionalNumber(any, t.max);
        j[std::string("mean")] = optionalNumber(any, t.mean);
        j[std::string("q10")] = optionalNumber(any, t.q10);
        j[std::string("q25")] = optionalNumber(any, t.q25);
        j[std::string("q50")] = optionalNumber(any, t.q50);
        j[std::string("q75")] = optionalNumber(any, t.q75);
        j[std::string("q90")] = optionalNumber(any, t.q90);
        j[std::string("low")] = optionalNumber(t.sufficient, t.low);
        j[std::string("high")] = optionalNumber(t.sufficient, t.high);
        j[std::string("confidence")] = t.confidence;
        j[std::string("held_out_known")] = static_cast<std::int64_t>(t.heldOutKnown);
        j[std::string("held_out_inside")] = static_cast<std::int64_t>(t.heldOutInside);
        j[std::string("held_out_coverage")] = optionalNumber(t.heldOutCoverage.has_value(), t.heldOutCoverage.value_or(0.0));
        j[std::string("calibration_values")] = numbers(t.calibrationValues);
        j[std::string("held_out_values")] = numbers(t.heldOutValues);
        targets.push_back(j);
    }
    root[std::string("targets")] = Json(std::move(targets));
    return root.dump(1) + "\n";
}

}  // namespace mg::analysis
