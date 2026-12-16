// MG-1248..MG-1253 literature family. Each metric follows one published measure, re-implemented here from its
// description (original project code); the source of each is stated in its registry entry. Descriptors, not quality
// scores. Qt-free, offline; reads the score only (never declared metadata such as analysis.swing).
#include "metric_literature.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {

MetricSpec litSpec(std::string id, MetricCategory cat, std::string formula, std::string units, std::string direction, double lo, double hi,
                   std::string scope, std::string confidence, std::string unknownWhen, std::string overlap, std::string source) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = cat;
    s.family = "literature";
    s.version = 1;
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/core_standalone/literature_metrics_check.cpp planted fixtures (one mode per metric)";
    s.source = std::move(source);
    return s;
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    return buf;
}

bool isDrum(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

bool chordHas(const ChordEvent& ch, int pitch) {
    const int pc = ((pitch % 12) + 12) % 12;
    return std::find(ch.pitchClasses.begin(), ch.pitchClasses.end(), pc) != ch.pitchClasses.end();
}

std::vector<Note> sustainedMelody(const Composition& c) {
    std::vector<Note> out;
    for (const auto& n : detail::melodyLineOf(c))
        if (n.duration > 0) out.push_back(n);
    return out;
}

// ---- MG-1248 onset-count melody chord-tone ratio ----
MetricValue onsetChordTones(const Composition& c, const MetricSpec& s) {
    if (c.chords.empty()) return detail::unknownValue(s, "no chord map");
    const auto line = sustainedMelody(c);
    if (line.empty()) return detail::unknownValue(s, "no melody line");
    std::size_t counted = 0, tones = 0;
    for (const auto& n : line) {
        const ChordEvent* ch = detail::chordSoundingAt(c, n.start);
        if (!ch) continue;
        ++counted;
        if (chordHas(*ch, n.pitch)) ++tones;
    }
    if (counted == 0) return detail::unknownValue(s, "no melody note starts inside a chord span");
    const double r = static_cast<double>(tones) / static_cast<double>(counted);
    return detail::knownValue(s, r, r, detail::confidenceFor(counted, 32),
                              std::to_string(tones) + " of " + std::to_string(counted) + " melody onsets on chord tones");
}

// ---- MG-1249 melodic anchoring index ----
MetricValue anchoringIndex(const Composition& c, const MetricSpec& s) {
    if (c.chords.empty()) return detail::unknownValue(s, "no chord map");
    const auto line = sustainedMelody(c);
    if (line.empty()) return detail::unknownValue(s, "no melody line");
    const Tick beat = c.timeMap.ticksPerBeat(0);
    std::size_t structural = 0, anchored = 0, inflections = 0;
    for (const auto& n : line) {
        const bool isStructural = (beat > 0 && n.start % beat == 0) || n.duration >= beat;
        if (!isStructural) { ++inflections; continue; }
        const ChordEvent* ch = detail::chordSoundingAt(c, n.start);
        if (!ch) continue;
        ++structural;
        if (chordHas(*ch, n.pitch)) ++anchored;
    }
    if (structural == 0) return detail::unknownValue(s, "no structural melody note starts inside a chord span");
    const double r = static_cast<double>(anchored) / static_cast<double>(structural);
    return detail::knownValue(s, r, r, detail::confidenceFor(structural, 32),
                              std::to_string(anchored) + " of " + std::to_string(structural) + " structural melody notes on chord tones; " +
                                  std::to_string(inflections) + " inflection notes skipped");
}

// ---- MG-1250 structureness indicator ----
struct ScaleRange { const char* name; int lo; int hi; };
constexpr ScaleRange kScales[3] = {{"short", 2, 4}, {"mid", 5, 8}, {"long", 9, 16}};
constexpr int kMaxBars = 256;
constexpr double kRepeatThreshold = 0.75;

std::vector<MetricValue> structureness(const Composition& c, const std::vector<const MetricSpec*>& specs) {
    std::vector<MetricValue> out;
    Tick lastEnd = 0;
    bool any = false;
    for (const auto& t : c.tracks) {
        if (isDrum(t)) continue;
        for (const auto& n : t.notes)
            if (n.duration > 0) { lastEnd = std::max(lastEnd, n.end()); any = true; }
    }
    if (!any) {
        for (const auto* s : specs) out.push_back(detail::unknownValue(*s, "no pitched note"));
        return out;
    }
    int bars = 0;
    bool capped = false;
    std::vector<Tick> barStart{c.timeMap.barToTick(0)};  // start tick of bars 0..N; entry b + 1 is the end of bar b
    while (barStart.back() < lastEnd) {
        if (bars == kMaxBars) { capped = true; break; }
        barStart.push_back(c.timeMap.barToTick(++bars));
    }
    const int N = bars;
    // 12-bin pitch-class duration profile per bar.
    std::vector<std::array<double, 12>> prof(N);
    for (auto& p : prof) p.fill(0.0);
    for (const auto& t : c.tracks) {
        if (isDrum(t)) continue;
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            const int pc = ((n.pitch % 12) + 12) % 12;
            for (int b = 0; b < N; ++b) {
                const Tick a = barStart[b], e = barStart[b + 1];
                const Tick lo = std::max(a, n.start), hi = std::min(e, n.end());
                if (hi > lo) prof[b][pc] += static_cast<double>(hi - lo);
            }
        }
    }
    std::vector<double> norm(N, 0.0);
    for (int b = 0; b < N; ++b) {
        double q = 0.0;
        for (double x : prof[b]) q += x * x;
        norm[b] = std::sqrt(q);
    }
    std::vector<std::vector<double>> S(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            if (norm[i] <= 0.0 || norm[j] <= 0.0) continue;
            double d = 0.0;
            for (int k = 0; k < 12; ++k) d += prof[i][k] * prof[j][k];
            S[i][j] = d / (norm[i] * norm[j]);
        }
    for (std::size_t si = 0; si < specs.size(); ++si) {
        const ScaleRange sc = kScales[si];
        const MetricSpec& spec = *specs[si];
        if (N < 2 * sc.lo) {
            out.push_back(detail::unknownValue(spec, std::to_string(N) + " bars, fewer than " + std::to_string(2 * sc.lo) + " needed for the " + sc.name + " scale"));
            continue;
        }
        double best = 0.0;
        int bestS = 0, bestL = sc.lo, bestK = 0;
        for (int l = sc.lo; l <= sc.hi && 2 * l <= N; ++l) {
            for (int s0 = 0; s0 + l <= N; ++s0) {
                std::vector<std::pair<double, int>> cand;
                for (int t = 0; t + l <= N; ++t) {
                    if (std::abs(t - s0) < l) continue;
                    double m = 0.0;
                    for (int k = 0; k < l; ++k) m += S[s0 + k][t + k];
                    m /= l;
                    if (m >= kRepeatThreshold) cand.push_back({m, t});
                }
                std::sort(cand.begin(), cand.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
                std::vector<int> taken;
                double sum = 0.0;
                for (const auto& [m, t] : cand) {
                    bool clash = false;
                    for (int u : taken) if (std::abs(u - t) < l) { clash = true; break; }
                    if (clash) continue;
                    taken.push_back(t);
                    sum += m;
                }
                if (taken.empty()) continue;
                const double score = sum / static_cast<double>(taken.size());
                const double cov = static_cast<double>(taken.size()) * l / static_cast<double>(N);
                const double fit = 2.0 * score * cov / (score + cov);
                if (fit > best + 1e-12) { best = fit; bestS = s0; bestL = l; bestK = static_cast<int>(taken.size()); }
            }
        }
        std::string why = best > 0.0 ? "fittest segment bars " + std::to_string(bestS) + ".." + std::to_string(bestS + bestL - 1) + " repeated " +
                                           std::to_string(bestK) + " time(s) over " + std::to_string(N) + " bars"
                                     : "no repeated segment of " + std::to_string(sc.lo) + ".." + std::to_string(sc.hi) + " bars over " + std::to_string(N) + " bars";
        if (capped) why += " (first " + std::to_string(kMaxBars) + " bars only)";
        out.push_back(detail::knownValue(spec, best, best, detail::confidenceFor(static_cast<std::size_t>(N), 32), why));
    }
    return out;
}

// ---- MG-1251 cross-track beat synchronisation and dispersion ----
std::vector<MetricValue> beatSync(const Composition& c, const MetricSpec& sync, const MetricSpec& disp) {
    const Tick beat = c.timeMap.ticksPerBeat(0);
    const Tick tol = beat / 8;
    std::vector<std::map<long long, Tick>> parts;  // beat index -> offset in ticks
    for (const auto& t : c.tracks) {
        std::map<long long, Tick> m;
        for (const auto& n : t.notes) {
            if (n.duration <= 0 || beat <= 0) continue;
            const long long b = static_cast<long long>(std::floor((static_cast<double>(n.start) + beat / 2.0) / static_cast<double>(beat)));
            const Tick d = n.start - static_cast<Tick>(b) * beat;
            if (std::llabs(static_cast<long long>(d)) > tol) continue;
            auto it = m.find(b);
            if (it == m.end() || std::llabs(static_cast<long long>(d)) < std::llabs(static_cast<long long>(it->second)) ||
                (std::llabs(static_cast<long long>(d)) == std::llabs(static_cast<long long>(it->second)) && d < it->second))
                m[b] = d;
        }
        if (m.size() >= 4) parts.push_back(std::move(m));
    }
    if (parts.size() < 2) {
        const std::string why = std::to_string(parts.size()) + " track(s) with at least 4 beat onsets, 2 needed";
        return {detail::unknownValue(sync, why), detail::unknownValue(disp, why)};
    }
    std::set<long long> uni;
    for (const auto& p : parts) for (const auto& [b, d] : p) uni.insert(b);
    double jsum = 0.0;
    std::size_t pairs = 0;
    for (std::size_t i = 0; i < parts.size(); ++i)
        for (std::size_t j = i + 1; j < parts.size(); ++j) {
            std::size_t inter = 0;
            for (const auto& [b, d] : parts[i]) if (parts[j].count(b)) ++inter;
            const std::size_t un = parts[i].size() + parts[j].size() - inter;
            jsum += un ? static_cast<double>(inter) / static_cast<double>(un) : 0.0;
            ++pairs;
        }
    const double cbs = jsum / static_cast<double>(pairs);
    const double conf = detail::confidenceFor(uni.size(), 64);
    std::vector<MetricValue> out;
    out.push_back(detail::knownValue(sync, cbs, cbs, conf,
                                     std::to_string(parts.size()) + " tracks, mean beat-set Jaccard over " + std::to_string(pairs) + " pair(s)"));
    double dsum = 0.0;
    std::size_t shared = 0;
    for (long long b : uni) {
        std::vector<double> offs;
        for (const auto& p : parts) { auto it = p.find(b); if (it != p.end()) offs.push_back(static_cast<double>(it->second)); }
        if (offs.size() < 2) continue;
        double mean = 0.0;
        for (double x : offs) mean += x;
        mean /= static_cast<double>(offs.size());
        double var = 0.0;
        for (double x : offs) var += (x - mean) * (x - mean);
        var /= static_cast<double>(offs.size());
        dsum += std::sqrt(var) / static_cast<double>(beat);
        ++shared;
    }
    if (shared == 0) {
        out.push_back(detail::unknownValue(disp, "no beat is struck by two or more tracks"));
        return out;
    }
    const double cbd = dsum / static_cast<double>(shared);
    out.push_back(detail::knownValue(disp, cbd, std::min(1.0, cbd / 0.125), conf,
                                     "mean onset spread " + num(cbd) + " beats over " + std::to_string(shared) + " shared beat(s)"));
    return out;
}

// ---- MG-1252 measured swing ratio ----
MetricValue swingRatio(const Composition& c, const MetricSpec& s) {
    const Tick beat = c.timeMap.ticksPerBeat(0);
    if (beat <= 0) return detail::unknownValue(s, "no beat length");
    const double tol = static_cast<double>(beat) / 12.0;
    std::vector<double> ratios;
    for (const auto& t : c.tracks) {
        std::set<Tick> on;
        for (const auto& n : t.notes) if (n.duration > 0) on.insert(n.start);
        const std::vector<Tick> o(on.begin(), on.end());
        for (std::size_t i = 0; i + 2 < o.size(); ++i) {
            const double B = std::round(static_cast<double>(o[i]) / static_cast<double>(beat)) * static_cast<double>(beat);
            if (std::fabs(static_cast<double>(o[i]) - B) > tol) continue;
            const double off = static_cast<double>(o[i + 1]) - B;
            if (off < 0.4 * beat || off > 0.8 * beat) continue;
            if (std::fabs(static_cast<double>(o[i + 2]) - (B + static_cast<double>(beat))) > tol) continue;
            const double lng = static_cast<double>(o[i + 1] - o[i]), sht = static_cast<double>(o[i + 2] - o[i + 1]);
            if (lng <= 0.0 || sht <= 0.0) continue;
            ratios.push_back(lng / sht);
        }
    }
    if (ratios.size() < 4) return detail::unknownValue(s, std::to_string(ratios.size()) + " eighth pair(s), at least 4 needed");
    std::sort(ratios.begin(), ratios.end());
    const std::size_t n = ratios.size();
    const double med = n % 2 ? ratios[n / 2] : (ratios[n / 2 - 1] + ratios[n / 2]) / 2.0;
    return detail::knownValue(s, med, detail::clamp01((med - 1.0) / 2.0), detail::confidenceFor(n, 32),
                              "median long:short ratio " + num(med) + " over " + std::to_string(n) + " eighth pairs");
}

// ---- MG-1253 exact section repeat share ----
// What a section plays: the length of each of its bars and the pitched notes that start in it, relative to its start.
struct SectionContent {
    std::vector<Tick> barTicks;
    std::set<std::array<Tick, 4>> notes;  // track index, start in section, duration, pitch
    bool operator==(const SectionContent&) const = default;
};
SectionContent sectionContent(const Composition& c, const Section& s) {
    SectionContent out;
    for (int b = 0; b < s.bars; ++b) out.barTicks.push_back(c.timeMap.ticksPerBar(s.startBar + b));
    const Tick from = c.timeMap.barToTick(s.startBar), to = c.timeMap.barToTick(s.startBar + s.bars);
    for (std::size_t t = 0; t < c.tracks.size(); ++t) {
        if (isDrum(c.tracks[t])) continue;
        for (const auto& n : c.tracks[t].notes)
            if (n.duration > 0 && n.start >= from && n.start < to)
                out.notes.insert({static_cast<Tick>(t), n.start - from, n.duration, static_cast<Tick>(n.pitch)});
    }
    return out;
}
MetricValue sectionExactRepeatShare(const Composition& c, const MetricSpec& s) {
    std::vector<Section> sections;
    for (const auto& sec : c.sections)
        if (sec.bars > 0) sections.push_back(sec);
    if (sections.size() < 2) return detail::unknownValue(s, "fewer than two sections");
    std::stable_sort(sections.begin(), sections.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    std::size_t compared = 0, repeats = 0;
    SectionContent previous = sectionContent(c, sections.front());
    for (std::size_t i = 1; i < sections.size(); ++i) {
        SectionContent current = sectionContent(c, sections[i]);
        if (!previous.notes.empty() || !current.notes.empty()) {
            ++compared;
            if (previous == current) ++repeats;
        }
        previous = std::move(current);
    }
    if (compared == 0) return detail::unknownValue(s, "no section holds a pitched note");
    const double r = static_cast<double>(repeats) / static_cast<double>(compared);
    return detail::knownValue(s, r, r, detail::confidenceFor(compared, 6),
                              std::to_string(repeats) + " of " + std::to_string(compared) + " section transitions play the previous section again");
}

const std::string kChoi = "Choi, Park, Heo, Jeon and Park 2021, Chord Conditioned Melody Generation With Transformer Based Decoders, IEEE Access, doi:10.1109/ACCESS.2021.3065831 (Sec. V-A-2, chord tone ratio by onset count); original implementation (MG-1248)";
const std::string kMpb = "MPB corpus paper, TISMIR 2026, doi:10.5334/tismir.357 (Sec. 3.3, melodic anchoring); rule-based approximation of structural notes, original implementation (MG-1249)";
const std::string kWu = "Wu and Yang 2020, The Jazz Transformer on the Front Line, arXiv:2008.01307 (Sec. 5.4, structureness indicator), with the segment fitness of Muller 2021 S029; bar pitch-class profiles replace the audio chroma, original implementation (MG-1250)";
const std::string kSync = "SyncTrack 2026, arXiv:2603.01101 (Sec. 4, cross-track beat synchronisation and dispersion); original implementation on symbolic onsets (MG-1251)";
const std::string kSwing = "Corcoran and Frieler / Nelias et al. 2022, Downbeat delays are a key component of swing in jazz, Communications Physics, doi:10.1038/s42005-022-00995-z (swing ratio as long:short eighth duration ratio); original implementation on symbolic onsets (MG-1252)";
const std::string kDai = "Dai, Zhang and Dannenberg 2020, Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music, arXiv:2010.07518, Sec 4.1-4.2 (about 20% of sections exactly repeat the previous one; here on declared sections and all pitched tracks, range uncalibrated); original implementation (MG-1253)";

}  // namespace

namespace detail {

std::vector<MetricSpec> literatureSpecs() {
    return {
        litSpec("harmony.melody_onset_chord_tone_ratio", MetricCategory::Harmony,
                "melody line (MG-617: top note per onset of the melody tracks), notes of positive duration; for each note the chord sounding at its onset (half-open span, last covering chord wins), notes with none skipped; raw = notes whose pitch class is in the chord's pitch classes / counted notes (each onset counts once, duration ignored)",
                "share of melody onsets", "more melody onsets land on chord tones", 0.5, 0.9, "melody line x chord map", "min(1, counted notes / 32)",
                "no chord map, no melody line, or no melody note starts inside a chord span",
                "shared-input: harmony.chord_tone_ratio, harmony.chord_tone_duration", kChoi),
        litSpec("harmony.melodic_anchoring_index", MetricCategory::Harmony,
                "melody line (MG-617), notes of positive duration; beat = ticks per beat of bar 0; structural note = starts on a beat (start mod beat = 0) or lasts at least one beat, other notes are inflections and are skipped; raw = structural notes inside a chord span whose pitch class is a chord tone / structural notes inside a chord span",
                "share of structural melody notes", "structural melody notes are anchored on chord tones more often", 0.55, 0.8, "melody line x chord map",
                "min(1, structural notes / 32)", "no chord map, no melody line, or no structural melody note starts inside a chord span",
                "shared-input: harmony.melody_onset_chord_tone_ratio, harmony.chord_tone_ratio", kMpb),
        litSpec("form.structureness_short", MetricCategory::LongForm,
                "N = bars from bar 0 to the bar holding the last pitched note end (at most 256); per bar a 12-bin pitch-class duration profile of non-drum notes; S = cosine similarity of bar profiles (0 for a silent bar); for every segment start s and length l in 2..4 bars with 2l <= N: candidates t with |t - s| >= l and t + l <= N, similarity = mean of S[s+k][t+k]; accept greedily by similarity (ties earlier t) those >= 0.75 not overlapping an accepted one; score = mean accepted similarity, coverage = accepted x l / N, fitness = 2 x score x coverage / (score + coverage) (0 when none); raw = maximum fitness",
                "fitness 0..1", "short segments (2-4 bars) repeat more and cover more of the song", 0.2, 0.7, "bars", "min(1, N / 32)",
                "no pitched note, or fewer than 4 bars", "shared-input: form.repeated_block_coverage, form.self_similarity_mean", kWu),
        litSpec("form.structureness_mid", MetricCategory::LongForm,
                "as form.structureness_short with segment lengths 5..8 bars and 2l <= N",
                "fitness 0..1", "mid-length segments (5-8 bars) repeat more and cover more of the song", 0.2, 0.7, "bars", "min(1, N / 32)",
                "no pitched note, or fewer than 10 bars", "shared-input: form.repeated_block_coverage, form.self_similarity_mean", kWu),
        litSpec("form.structureness_long", MetricCategory::LongForm,
                "as form.structureness_short with segment lengths 9..16 bars and 2l <= N",
                "fitness 0..1", "long segments (9-16 bars) repeat more and cover more of the song", 0.2, 0.7, "bars", "min(1, N / 32)",
                "no pitched note, or fewer than 18 bars", "shared-input: form.repeated_block_coverage, form.self_similarity_mean", kWu),
        litSpec("rhythm.cross_track_beat_sync", MetricCategory::Rhythm,
                "beat = ticks per beat of bar 0, tol = beat / 8; per track (drums included), notes of positive duration: beat index b = floor((start + beat/2) / beat), offset d = start - b x beat, kept when |d| <= tol, one onset per beat (smallest |d|, earlier on ties); tracks with >= 4 beat onsets take part; raw = mean over track pairs of the Jaccard index of their beat sets",
                "Jaccard 0..1", "tracks strike more of the same beats", 0.3, 0.8, "track pairs", "min(1, beats in the union / 64)",
                "fewer than two tracks with at least 4 beat onsets", "shared-input: groove.kick_bass_alignment, groove.onset_collision_density", kSync),
        litSpec("rhythm.cross_track_beat_dispersion", MetricCategory::Rhythm,
                "beat onsets and taking-part tracks as rhythm.cross_track_beat_sync; for every beat struck by >= 2 taking-part tracks the population standard deviation of their offsets d, in beats; raw = mean over those beats; normalized = min(1, raw / 0.125)",
                "beats", "onsets of different tracks on a shared beat are spread further apart in time", 0.0, 0.4, "shared beats", "min(1, beats in the union / 64)",
                "fewer than two tracks with at least 4 beat onsets, or no beat struck by two tracks", "shared-input: groove.timing_deviation, groove.onset_collision_density", kSync),
        litSpec("rhythm.measured_swing_ratio", MetricCategory::Rhythm,
                "beat = ticks per beat of bar 0; per track, sorted distinct onsets of notes of positive duration; an eighth pair is three consecutive onsets o0, o1, o2 with o0 within beat/12 of a beat tick B, 0.4 beat <= o1 - B <= 0.8 beat and o2 within beat/12 of B + beat; ratio = (o1 - o0) / (o2 - o1); raw = median ratio over all pairs (mean of the middle two when even); normalized = clamp((raw - 1) / 2, 0, 1); declared metadata (analysis.swing) is never read",
                "long:short eighth ratio", "eighth pairs are played longer-shorter (more swing)", 0.0, 0.5, "eighth pairs", "min(1, pairs / 32)",
                "fewer than 4 eighth pairs", "shared-input: groove.timing_deviation, expression.microtiming", kSwing),
        litSpec("form.section_exact_repeat_share", MetricCategory::LongForm,
                "sections in order of start bar; content = set of (track, start relative to the section start, duration, pitch) of non-drum notes of positive duration starting in the section; a transition (two consecutive sections) is compared when either section has content, and is a repeat when both have the same number of bars, the same length of every bar and the same non-empty content; raw = repeats / compared transitions",
                "share of transitions", "more sections play the previous section again", 0.05, 0.4, "section transitions", "min(1, compared transitions / 6)",
                "fewer than two sections, or no transition with a pitched note", "shared-input: form.repeated_block_coverage, form.section_contrast",
                kDai),
    };
}

std::vector<MetricValue> computeLiteratureMetrics(const Composition& c) {
    if (core::guardMetricFamily("literature")) return {};  // MG-1146: a denied family is never computed in a GEN tool call
    const auto specs = literatureSpecs();
    std::vector<MetricValue> out;
    out.push_back(onsetChordTones(c, specs[0]));
    out.push_back(anchoringIndex(c, specs[1]));
    for (auto& v : structureness(c, {&specs[2], &specs[3], &specs[4]})) out.push_back(std::move(v));
    for (auto& v : beatSync(c, specs[5], specs[6])) out.push_back(std::move(v));
    out.push_back(swingRatio(c, specs[7]));
    out.push_back(sectionExactRepeatShare(c, specs[8]));
    return out;
}

}  // namespace detail

}  // namespace mg::analysis
