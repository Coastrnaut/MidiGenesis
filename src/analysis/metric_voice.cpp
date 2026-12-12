// MG-261 voice-leading descriptors over the whole pitched texture. Sonority stream: sorted distinct pitches
// sounding at every distinct pitched onset; transitions only where the pitch set changes. The minimal
// assignment cost follows the octave- and permutation-free view of voice leading (Tymoczko 2006, register
// S014) and is computed with a bitmask dynamic programme (the tests and the Python oracle use exhaustive
// search instead). Part-writing descriptors (outer-voice motion, crossing, spacing, tendency tones, parallel
// perfect intervals) follow common-practice pedagogy summarised by Huron 2001 (S002). All six are neutral
// descriptors: crossings, wide spacing, parallels and unresolved tones may be intentional; interpretation
// per style lives in metric_style.cpp. Independent implementation; Qt-free.
#include <algorithm>
#include <cmath>
#include <limits>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"

namespace mg::analysis {

namespace {
std::vector<int> pcSetOf(const std::vector<int>& v) {
    std::vector<int> out;
    for (int x : v) out.push_back(theory::pc(x));
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}
int circDist(int a, int b) {
    int k = std::abs(a - b) % 12;
    return std::min(k, 12 - k);
}
}  // namespace

std::optional<double> voiceLeadingAssignmentCost(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> s = pcSetOf(a), l = pcSetOf(b);
    if (s.empty() || l.empty()) return std::nullopt;
    if (s.size() > l.size()) std::swap(s, l);
    const std::size_t m = s.size(), n = l.size();  // n <= 12
    std::vector<int> nearest(n, 12);
    for (std::size_t j = 0; j < n; ++j)
        for (int x : s) nearest[j] = std::min(nearest[j], circDist(x, l[j]));
    const int kInf = std::numeric_limits<int>::max() / 4;
    const std::size_t full = std::size_t(1) << n;
    std::vector<int> dp(full, kInf);
    dp[0] = 0;
    int best = kInf;
    for (std::size_t mask = 0; mask < full; ++mask) {
        if (dp[mask] >= kInf) continue;
        std::size_t k = 0;
        for (std::size_t j = 0; j < n; ++j) k += (mask >> j) & 1U;
        if (k == m) {
            int rest = 0;
            for (std::size_t j = 0; j < n; ++j) if (!((mask >> j) & 1U)) rest += nearest[j];
            best = std::min(best, dp[mask] + rest);
            continue;
        }
        for (std::size_t j = 0; j < n; ++j) {
            if ((mask >> j) & 1U) continue;
            std::size_t nm = mask | (std::size_t(1) << j);
            dp[nm] = std::min(dp[nm], dp[mask] + circDist(s[k], l[j]));
        }
    }
    return double(best);
}

namespace detail {
// MG-742: shared with the metric reading (src/analysis/metric_voice_findings.cpp); bodies unchanged.
// Sorted distinct pitches of `notes` sounding at each tick of `onsets` (sweep with an active list).
std::vector<std::vector<int>> soundingAt(const std::vector<Tick>& onsets, std::vector<const Note*> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note* x, const Note* y) { return x->start < y->start; });
    std::vector<std::vector<int>> out;
    out.reserve(onsets.size());
    std::vector<const Note*> active;
    std::size_t k = 0;
    for (Tick t : onsets) {
        while (k < notes.size() && notes[k]->start <= t) active.push_back(notes[k++]);
        active.erase(std::remove_if(active.begin(), active.end(), [t](const Note* n) { return n->end() <= t; }), active.end());
        std::vector<int> p;
        for (auto* n : active) p.push_back(n->pitch);
        std::sort(p.begin(), p.end());
        p.erase(std::unique(p.begin(), p.end()), p.end());
        out.push_back(std::move(p));
    }
    return out;
}
std::vector<const Note*> pitchedNotes(const Track& t) {
    std::vector<const Note*> v;
    for (const auto& n : t.notes) if (n.duration > 0) v.push_back(&n);
    return v;
}
std::vector<Tick> pitchedOnsets(const Composition& c) {
    std::vector<Tick> on;
    for (const auto& t : c.tracks)
        if (detail::isPitched(t))
            for (const auto& n : t.notes) if (n.duration > 0) on.push_back(n.start);
    std::sort(on.begin(), on.end());
    on.erase(std::unique(on.begin(), on.end()), on.end());
    return on;
}
const ChordEvent* chordSoundingAt(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : c.chords) if (ch.start <= t && t < ch.start + ch.duration) best = &ch;
    return best;
}
}  // namespace detail

namespace {
using detail::chordSoundingAt;
using detail::pitchedNotes;
using detail::pitchedOnsets;
using detail::soundingAt;

MetricSpec voiceSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi, std::string scope,
                     std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Harmony;
    s.family = "voice";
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
    s.fixture = "tests/unit/test_metric_voice.cpp hand-built sonorities and brute-force assignment check; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
    return s;
}
const std::string kSon = "sonority = sorted distinct pitches of non-drum notes sounding (start <= t < end) at each distinct pitched onset t; transition = consecutive sonorities that differ";
std::string fmt(double v) { return std::to_string(v).substr(0, 5); }
}  // namespace

namespace detail {

std::vector<Sonority> sonorityStream(const Composition& c) {
    auto onsets = pitchedOnsets(c);
    std::vector<const Note*> notes;
    for (const auto& t : c.tracks)
        if (isPitched(t))
            for (auto* n : pitchedNotes(t)) notes.push_back(n);
    auto sets = soundingAt(onsets, notes);
    std::vector<Sonority> out;
    out.reserve(onsets.size());
    for (std::size_t i = 0; i < onsets.size(); ++i) out.push_back({onsets[i], std::move(sets[i])});
    return out;
}

std::vector<MetricSpec> voiceSpecs() {
    return {
        voiceSpec("voice.assignment_cost",
                  kSon + "; for transitions where both sonorities have >= 2 pitch classes, minimal assignment cost of the pitch-class sets (smaller set mapped to distinct pcs of the larger, leftover pcs of the larger to their nearest pc of the smaller; circular distance 0..6); raw = mean over such transitions; normalized = min(1, raw / 12)",
                  "semitones per transition", "larger pitch-class displacement between successive sonorities (octave, voicing and transposition invariant)", 0.05, 0.4,
                  "song (all pitched tracks)", "min(1, transitions / 32)", "no transition between two sonorities with >= 2 pitch classes",
                  "shared-input: harmony.voice_leading_smoothness"),
        voiceSpec("voice.outer_contrary_motion",
                  kSon + "; for transitions where both sonorities have >= 2 pitches, bass = lowest and soprano = highest pitch; counted when both move; raw = transitions with opposite directions / counted",
                  "share of outer-voice transitions", "more contrary motion between the lowest and highest sounding voices", 0.2, 0.7, "song (all pitched tracks)",
                  "min(1, counted transitions / 32)", "no transition in which both outer voices move", "independent"),
        voiceSpec("voice.crossing_rate",
                  "parts = non-drum tracks with notes, ordered by lower median pitch (equal medians not compared); at every distinct pitched onset where a lower and a higher part both sound, crossing when the lower part's highest sounding pitch is above the higher part's lowest sounding pitch; raw = crossings / observations",
                  "share of part-pair observations", "more onsets where a lower part sounds above a higher part", 0.0, 0.15, "track pairs (parts)",
                  "min(1, observations / 64)", "fewer than two pitched parts with distinct medians sounding together", "shared-input: arrangement.register_collisions"),
        voiceSpec("voice.spacing_wide_rate",
                  kSon + "; sonorities (every onset) with >= 3 pitches; wide when any gap between adjacent pitches above the lowest exceeds 12 semitones (the bass gap is not tested); raw = wide / such sonorities",
                  "share of sonorities", "more sonorities with upper voices spaced wider than an octave", 0.0, 0.3, "song (all pitched tracks)",
                  "min(1, sonorities / 32)", "no sonority with >= 3 pitches", "independent"),
        voiceSpec("voice.unresolved_tendency",
                  "per non-drum track skyline line (top note per onset), notes followed by another note; tendency tone = leading tone (pc = key tonic + 11; resolved iff the next note is 1 semitone higher) or, if not a leading tone, the seventh (root + 10) of a sounding chord-map chord containing root+4, root+7 and root+10 (resolved iff the next note is 1-2 semitones lower); raw = unresolved / tendency tones",
                  "share of tendency tones", "more leading tones and dominant sevenths left unresolved", 0.0, 0.5, "track lines x key (x chord map)",
                  "min(1, tendency tones / 16)", "no tendency tone followed by another note (without a chord map only the leading-tone rule applies)",
                  "shared-input: harmony.accented_nct_resolution"),
        voiceSpec("voice.parallel_perfect_rate",
                  kSon + "; transitions between sonorities with the same number n >= 2 of pitches; voices paired by register rank; voice pairs where both voices move are counted; parallel when both move in the same direction and the interval mod 12 is 0 or 7 in both sonorities; raw = parallel / counted",
                  "share of moving voice pairs", "more parallel unisons/octaves/fifths (including compound) between voice pairs", 0.0, 0.3, "song (all pitched tracks)",
                  "min(1, counted voice pairs / 32)", "no equal-size transition with a voice pair in which both voices move", "independent"),
    };
}

std::vector<MetricValue> computeVoiceMetrics(const Composition& c) {
    if (core::guardMetricFamily("voice")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = voiceSpecs();
    const auto son = sonorityStream(c);
    std::vector<std::pair<const std::vector<int>*, const std::vector<int>*>> trans;
    for (std::size_t i = 1; i < son.size(); ++i)
        if (son[i].pitches != son[i - 1].pitches) trans.push_back({&son[i - 1].pitches, &son[i].pitches});

    // 1 assignment cost
    {
        double sum = 0;
        std::size_t n = 0;
        for (auto [x, y] : trans) {
            if (pcSetOf(*x).size() < 2 || pcSetOf(*y).size() < 2) continue;
            sum += voiceLeadingAssignmentCost(*x, *y).value_or(0.0);
            ++n;
        }
        if (n == 0) out.push_back(detail::unknownValue(specs[0], "no transition between two sonorities with >= 2 pitch classes"));
        else out.push_back(detail::knownValue(specs[0], sum / double(n), sum / double(n) / 12.0, detail::confidenceFor(n, 32),
                                              "mean minimal pitch-class displacement " + fmt(sum / double(n)) + " semitones over " + std::to_string(n) + " transitions"));
    }
    // 2 outer contrary motion
    {
        std::size_t moving = 0, contrary = 0;
        for (auto [x, y] : trans) {
            if (x->size() < 2 || y->size() < 2) continue;
            int db = y->front() - x->front(), ds = y->back() - x->back();
            if (db == 0 || ds == 0) continue;
            ++moving;
            if ((db > 0) != (ds > 0)) ++contrary;
        }
        if (moving == 0) out.push_back(detail::unknownValue(specs[1], "no transition in which both outer voices move"));
        else out.push_back(detail::knownValue(specs[1], double(contrary) / double(moving), double(contrary) / double(moving), detail::confidenceFor(moving, 32),
                                              std::to_string(contrary) + " of " + std::to_string(moving) + " outer-voice transitions contrary"));
    }
    // 3 crossing
    {
        auto onsets = pitchedOnsets(c);
        struct Part { int median; std::vector<std::vector<int>> sounding; };
        std::vector<Part> parts;
        for (const auto& t : c.tracks) {
            if (!detail::isPitched(t)) continue;
            auto notes = pitchedNotes(t);
            if (notes.empty()) continue;
            std::vector<int> ps;
            for (auto* n : notes) ps.push_back(n->pitch);
            std::sort(ps.begin(), ps.end());
            parts.push_back({ps[(ps.size() - 1) / 2], soundingAt(onsets, notes)});
        }
        std::size_t obs = 0, cross = 0;
        for (const auto& lo : parts)
            for (const auto& hi : parts) {
                if (lo.median >= hi.median) continue;
                for (std::size_t k = 0; k < onsets.size(); ++k) {
                    const auto& a = lo.sounding[k];
                    const auto& b = hi.sounding[k];
                    if (a.empty() || b.empty()) continue;
                    ++obs;
                    if (a.back() > b.front()) ++cross;
                }
            }
        if (obs == 0) out.push_back(detail::unknownValue(specs[2], "fewer than two pitched parts with distinct medians sounding together"));
        else out.push_back(detail::knownValue(specs[2], double(cross) / double(obs), double(cross) / double(obs), detail::confidenceFor(obs, 64),
                                              std::to_string(cross) + " crossings in " + std::to_string(obs) + " part-pair observations (" + std::to_string(parts.size()) + " parts)"));
    }
    // 4 spacing
    {
        std::size_t n = 0, wide = 0;
        for (const auto& s : son) {
            if (s.pitches.size() < 3) continue;
            ++n;
            for (std::size_t i = 2; i < s.pitches.size(); ++i)
                if (s.pitches[i] - s.pitches[i - 1] > 12) { ++wide; break; }
        }
        if (n == 0) out.push_back(detail::unknownValue(specs[3], "no sonority with >= 3 pitches"));
        else out.push_back(detail::knownValue(specs[3], double(wide) / double(n), double(wide) / double(n), detail::confidenceFor(n, 32),
                                              std::to_string(wide) + " of " + std::to_string(n) + " sonorities have upper voices more than an octave apart"));
    }
    // 5 unresolved tendency tones
    {
        const int lt = theory::pc(c.key.tonic + 11);
        std::size_t tend = 0, unres = 0, sevenths = 0;
        for (const auto& t : c.tracks) {
            if (!detail::isPitched(t)) continue;
            auto line = detail::skylineLine(t);
            for (std::size_t i = 0; i + 1 < line.size(); ++i) {
                int step = line[i + 1].pitch - line[i].pitch;
                int p = theory::pc(line[i].pitch);
                if (p == lt) {
                    ++tend;
                    if (step != 1) ++unres;
                    continue;
                }
                const ChordEvent* ch = chordSoundingAt(c, line[i].start);
                if (!ch) continue;
                int r = theory::pc(ch->root);
                bool has[12] = {};
                for (int x : ch->pitchClasses) has[theory::pc(x)] = true;
                if (has[theory::pc(r + 4)] && has[theory::pc(r + 7)] && has[theory::pc(r + 10)] && p == theory::pc(r + 10)) {
                    ++tend;
                    ++sevenths;
                    if (step != -1 && step != -2) ++unres;
                }
            }
        }
        if (tend == 0) out.push_back(detail::unknownValue(specs[4], c.chords.empty() ? "no leading tone followed by another note (no chord map: seventh rule not applied)" : "no tendency tone followed by another note"));
        else out.push_back(detail::knownValue(specs[4], double(unres) / double(tend), double(unres) / double(tend), detail::confidenceFor(tend, 16),
                                              std::to_string(unres) + " of " + std::to_string(tend) + " tendency tones unresolved (" + std::to_string(tend - sevenths) + " leading tones, " +
                                                  std::to_string(sevenths) + " dominant sevenths)"));
    }
    // 6 parallel perfect intervals
    {
        std::size_t pairs = 0, par = 0;
        for (auto [x, y] : trans) {
            if (x->size() != y->size() || x->size() < 2) continue;
            for (std::size_t i = 0; i < x->size(); ++i)
                for (std::size_t j = i + 1; j < x->size(); ++j) {
                    int mi = (*y)[i] - (*x)[i], mj = (*y)[j] - (*x)[j];
                    if (mi == 0 || mj == 0) continue;
                    ++pairs;
                    int ia = theory::pc((*x)[j] - (*x)[i]), ib = theory::pc((*y)[j] - (*y)[i]);
                    if ((mi > 0) == (mj > 0) && ia == ib && (ia == 0 || ia == 7)) ++par;
                }
        }
        if (pairs == 0) out.push_back(detail::unknownValue(specs[5], "no equal-size transition with a voice pair in which both voices move"));
        else out.push_back(detail::knownValue(specs[5], double(par) / double(pairs), double(par) / double(pairs), detail::confidenceFor(pairs, 32),
                                              std::to_string(par) + " parallel perfect intervals in " + std::to_string(pairs) + " moving voice pairs"));
    }
    return out;
}

}  // namespace detail

}  // namespace mg::analysis
