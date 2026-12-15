// MG-623 song family (research EP-4, 598407af0:docs/lab/engineering-plan.md): chorus hook recurrence and distinctiveness,
// melody-chord fit with the rules of the research lab prototype 598407af0:docs/lab/songs/fit.py (re-implemented from its
// documented rules; style-aware through planned tensions, section-aware minimum), section contrast over declared
// sections or 8-bar blocks with bar-based confidence, and the energy curve against the plan's section ENERGY values.
// Descriptors and guards (MetricKind::Guard), never quality scores. Read-only over a composition; Qt-free.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {
using K = MetricKind;
using M = MetricCategory;

constexpr int kBlockBars = 8;        // fallback segment length without declared sections
constexpr int kMinBlockBars = 4;     // a trailing partial block is kept from this length
constexpr int kMinBarsForBlocks = 16;
constexpr std::size_t kHookNotes = 8;
constexpr std::size_t kMinHookNotes = 4;
constexpr int kMinSectionStrong = 4;

const std::string kFixture =
    "tests/core_standalone/song_metrics_check.cpp known-answer fixtures (core.song_metrics); tests/oracles/song_fit_oracle.py "
    "(eight lab songs against 598407af0:docs/lab/songs/fit.py, 160-bar probe; oracle.song_fit)";
const std::string kHookSource =
    "Hooked, Burgoyne et al. 2013 S1114; Van Balen et al. 2015 S1115; Margulis 2013 S1116 (MG-623, research EP-4); original symbolic "
    "implementation; a descriptor, not a quality score";
const std::string kFitSource =
    "rules of the research lab prototype 598407af0:docs/lab/songs/fit.py (research EP-4); Temperley 2007 S1120 and Temperley and de Clercq 2013 S1121 "
    "for style and section dependence of melody-harmony fit (MG-623); original implementation; a guard, not a quality score";
const std::string kContrastSource =
    "research finding F6 (598407af0:docs/lab/ai-songwriting-agenda.md: confidence 0 on a 160-bar piece) and EP-4; section-level differences in rock "
    "songs, Temperley and de Clercq 2013 S1121 (MG-623); original implementation; a descriptor, not a quality score";
const std::string kEnergySource =
    "plan ENERGY values of MGL sections (research EP-4, 598407af0:docs/lab/engineering-plan.md); section roles differ systematically, Temperley and "
    "de Clercq 2013 S1121 (MG-623); original implementation; a guard, not a quality score";
const std::string kFitRules =
    "melody tracks = MG-617 melody source (all Lead-role tracks, else theme tracks, else the highest pitched track); chord at an onset = the "
    "last chord by start with start <= t < start + duration; chord tones = chord pitch classes plus (root + tension) mod 12 for each planned "
    "tension (metadata analysis.tensions); strong beat = bar start, or 2 * ppq after it when the bar's numerator is 4 (fit.py rule)";

MetricSpec songSpec(std::string id, M cat, K kind, std::string formula, std::string units, std::string direction, double lo, double hi,
                    std::string scope, std::string confidence, std::string unknownWhen, std::string overlap, const std::string& source) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = cat;
    s.family = "song";
    s.version = 1;
    s.baseline = false;
    s.kind = kind;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = std::move(scope);
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = kFixture;
    s.source = source;
    return s;
}

std::string fmt(double v) { return std::to_string(v).substr(0, 5); }
std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
std::string sectionName(const Section& s, std::size_t index) {
    if (!s.label.empty()) return s.label;
    return (s.type.empty() ? std::string("section") : s.type) + " " + std::to_string(index + 1);
}
std::vector<std::size_t> sectionOrder(const Composition& c) {
    std::vector<std::size_t> idx(c.sections.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return c.sections[a].startBar < c.sections[b].startBar; });
    return idx;
}
std::pair<Tick, Tick> span(const Composition& c, int startBar, int bars) {
    return {c.timeMap.barToTick(std::max(0, startBar)), c.timeMap.barToTick(std::max(0, startBar + std::max(0, bars)))};
}

// ---- melody-chord fit ----
struct FitContext {
    std::vector<const ChordEvent*> chords;  // stable-sorted by start
    std::vector<int> tensions;
    theory::Scale scale;
    int tonic = 0;
    int ppq = 480;
};
FitContext fitContext(const Composition& c, const HarmonicSettings& s) {
    FitContext f;
    for (const auto& ch : c.chords) f.chords.push_back(&ch);
    std::stable_sort(f.chords.begin(), f.chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    f.tensions = s.tensions;
    auto sc = theory::findScale(c.key.scale);
    f.scale = sc ? sc.value() : theory::findScale("major").value();
    f.tonic = c.key.tonic;
    f.ppq = c.timeMap.ppq();
    return f;
}
const ChordEvent* chordAt(const FitContext& f, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const ChordEvent* ch : f.chords) {
        if (ch->start > t) break;
        if (t < ch->start + ch->duration) cur = ch;
    }
    return cur;
}
bool chordTone(const FitContext& f, const ChordEvent* ch, int pitch) {
    if (!ch) return false;
    const int p = theory::pc(pitch);
    if (std::any_of(ch->pitchClasses.begin(), ch->pitchClasses.end(), [&](int x) { return theory::pc(x) == p; })) return true;
    return std::any_of(f.tensions.begin(), f.tensions.end(), [&](int t) { return theory::pc(ch->root + t) == p; });
}
bool strongBeat(const Composition& c, const FitContext& f, Tick start) {
    const auto pos = c.timeMap.tickToBar(std::max<Tick>(0, start));
    return pos.tickInBar == 0 || (c.timeMap.meterAtBar(pos.bar).numerator == 4 && pos.tickInBar == 2 * Tick(f.ppq));
}
struct FitAcc {
    double total = 0, onChord = 0, inScale = 0;
    int strong = 0, strongOn = 0;
    std::size_t notes = 0;
    int low = 127, high = 0;
    void add(const Composition& c, const FitContext& f, const Note& n) {
        ++notes;
        low = std::min(low, n.pitch);
        high = std::max(high, n.pitch);
        const bool ct = chordTone(f, chordAt(f, n.start), n.pitch);
        total += double(n.duration);
        if (ct) onChord += double(n.duration);
        if (theory::inScale(n.pitch, f.tonic, f.scale)) inScale += double(n.duration);
        if (strongBeat(c, f, n.start)) {
            ++strong;
            if (ct) ++strongOn;
        }
    }
};
bool fitTrack(const Track& t) { return detail::isPitched(t) && t.channel != kPercussionChannel && !t.notes.empty(); }
std::vector<const Track*> melodyTrackPtrs(const Composition& c, const MelodySource& src) {
    std::vector<const Track*> out;
    for (const auto& t : c.tracks)
        if (fitTrack(t) && std::find(src.tracks.begin(), src.tracks.end(), t.name) != src.tracks.end()) out.push_back(&t);
    return out;
}
std::string trackList(const std::vector<const Track*>& ts) {
    std::string s;
    for (const Track* t : ts) s += (s.empty() ? "" : ", ") + t->name;
    return s;
}
std::string tensionNote(const FitContext& f) {
    if (f.tensions.empty()) return "";
    std::string s;
    for (int t : f.tensions) s += (s.empty() ? "" : ",") + std::to_string(t);
    return "; planned tensions " + s + " count as chord tones";
}

// ---- segments ----
Tick lastOnset(const Composition& c) {
    Tick last = -1;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) last = std::max(last, n.start);
    return last;
}
struct SegFeatures {
    double onsets = 0, pitchSum = 0, pitched = 0;
    std::set<std::size_t> tracks;
    double velSum = 0;
};
SegFeatures features(const Composition& c, Tick a, Tick b) {
    SegFeatures f;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& t = c.tracks[i];
        for (const auto& n : t.notes) {
            if (n.start < a || n.start >= b) continue;
            f.onsets += 1;
            f.velSum += n.velocity;
            f.tracks.insert(i);
            if (detail::isPitched(t)) { f.pitchSum += n.pitch; f.pitched += 1; }
        }
    }
    return f;
}

// ---- hook ----
std::vector<int> intervalsIn(const std::vector<Note>& line, Tick a, Tick b, std::size_t maxNotes = SIZE_MAX) {
    std::vector<int> pitches;
    for (const auto& n : line)
        if (n.start >= a && n.start < b && pitches.size() < maxNotes) pitches.push_back(n.pitch);
    std::vector<int> iv;
    for (std::size_t i = 1; i < pitches.size(); ++i) iv.push_back(pitches[i] - pitches[i - 1]);
    return iv;
}
std::size_t notesIn(const std::vector<Note>& line, Tick a, Tick b) {
    return std::size_t(std::count_if(line.begin(), line.end(), [&](const Note& n) { return n.start >= a && n.start < b; }));
}
// Best share of hook interval positions matched by a window of `s` (transposition-invariant by construction).
double bestMatch(const std::vector<int>& hook, const std::vector<int>& s) {
    const std::size_t k = hook.size();
    if (k == 0 || s.empty()) return 0.0;
    std::size_t best = 0;
    const std::size_t windows = s.size() >= k ? s.size() - k + 1 : 1;
    for (std::size_t i = 0; i < windows; ++i) {
        std::size_t same = 0;
        for (std::size_t j = 0; j < k && i + j < s.size(); ++j) same += s[i + j] == hook[j];
        best = std::max(best, same);
    }
    return double(best) / double(k);
}
}  // namespace

std::vector<TrackChordFit> melodyChordFitByTrack(const Composition& c, const HarmonicSettings& s) {
    const FitContext f = fitContext(c, s);
    std::vector<TrackChordFit> out;
    for (const auto& t : c.tracks) {
        if (!fitTrack(t)) continue;
        FitAcc a;
        for (const auto& n : t.notes) a.add(c, f, n);
        TrackChordFit r;
        r.track = t.name;
        r.role = roleName(t.role);
        r.notes = a.notes;
        r.chordToneTime = a.total > 0 ? a.onChord / a.total : 0.0;
        if (a.strong > 0) r.strongBeatChordTones = double(a.strongOn) / double(a.strong);
        r.inScaleTime = a.total > 0 ? a.inScale / a.total : 0.0;
        r.low = a.low;
        r.high = a.high;
        out.push_back(r);
    }
    return out;
}

std::vector<SongSegment> songContrastSegments(const Composition& c) {
    std::vector<SongSegment> out;
    if (c.sections.size() >= 2) {
        const auto order = sectionOrder(c);
        for (std::size_t i : order) out.push_back({sectionName(c.sections[i], i), c.sections[i].startBar, c.sections[i].bars, true});
        return out;
    }
    const Tick last = lastOnset(c);
    if (last < 0) return out;
    const int B = c.timeMap.tickToBar(last).bar + 1;
    if (B < kMinBarsForBlocks) return out;
    for (int start = 0; start < B; start += kBlockBars) {
        const int len = std::min(kBlockBars, B - start);
        if (len < kBlockBars && len < kMinBlockBars) break;
        out.push_back({"bars " + std::to_string(start + 1) + "-" + std::to_string(start + len), start, len, false});
    }
    return out;
}

namespace detail {

std::vector<MetricSpec> songSpecs() {
    return {
        songSpec("song.hook_recurrence", M::LongForm, K::Descriptor,
                 "melody line = MG-617 whole-song line (top note per onset); choruses = sections whose type is chorus (case-insensitive), start order; "
                 "hook H = intervals of the first min(8, n) melody notes of the first chorus (n >= 4); match(S) = max over windows of S's interval sequence "
                 "of (positions j with S[i + j] == H[j]) / |H| (a sequence shorter than H is compared at offset 0); raw = mean match over the later choruses",
                 "share of hook interval positions 0..1", "the chorus hook returns more exactly (transpositions included) in later choruses", 0.6, 1.0,
                 "chorus sections", "min(1, later choruses / 2)", "no chorus section, first chorus melody shorter than four notes, or fewer than two choruses",
                 "shared-input: song.hook_distinctiveness, longform.theme_recurrence", kHookSource),
        songSpec("song.hook_distinctiveness", M::LongForm, K::Descriptor,
                 "hook H as in song.hook_recurrence; raw = 1 - max over non-chorus sections with at least two melody notes of match(section interval sequence)",
                 "share 0..1", "the chorus hook appears less in verse, bridge and other non-chorus melody", 0.3, 1.0, "chorus vs non-chorus sections",
                 "min(1, hook intervals / 7)", "no chorus section, first chorus melody shorter than four notes, or no non-chorus section with two melody notes",
                 "shared-input: song.hook_recurrence", kHookSource),
        songSpec("song.melody_chord_tone_time", M::Harmony, K::Guard,
                 kFitRules + "; raw = sum(duration of melody notes that are chord tones of the chord at their onset) / sum(duration of melody notes), "
                             "pooled over the melody tracks (per track: melodyChordFitByTrack, fit.py chord_tone_time)",
                 "share of melody note time 0..1", "more melody time sits on chord tones (low values warn of a melody that ignores the harmony)", 0.5, 1.0,
                 "melody tracks", "min(1, melody notes / 64)", "no chord map, no melody notes, or melody notes without duration",
                 "shared-input: harmony.chord_tone_ratio, song.melody_strong_beat_chord_tones", kFitSource),
        songSpec("song.melody_strong_beat_chord_tones", M::Harmony, K::Guard,
                 kFitRules + "; raw = strong-beat melody notes that are chord tones / strong-beat melody notes, pooled over the melody tracks (fit.py "
                             "strong_beat_chord_tones)",
                 "share of strong-beat melody notes 0..1", "more strong-beat melody notes are chord tones (low values warn)", 0.7, 1.0, "melody tracks",
                 "min(1, strong-beat melody notes / 32)", "no chord map, or no melody note on a strong beat",
                 "shared-input: song.melody_chord_tone_time, song.melody_fit_section_min", kFitSource),
        songSpec("song.melody_in_scale_time", M::Melody, K::Guard,
                 "melody tracks as for song.melody_chord_tone_time; raw = sum(duration of melody notes inside the key scale of Composition.key, fallback "
                 "major) / sum(duration of melody notes) (fit.py in_scale_time)",
                 "share of melody note time 0..1", "more melody time inside the declared scale (low values warn; chromatic styles differ)", 0.85, 1.0,
                 "melody tracks", "min(1, melody notes / 64)", "no melody notes, or melody notes without duration", "shared-input: harmony.scale_alignment",
                 kFitSource),
        songSpec("song.melody_fit_section_min", M::Harmony, K::Guard,
                 kFitRules + "; per declared section (start order) strong-beat chord-tone share of melody notes starting in it; raw = minimum over "
                             "sections with at least 4 strong-beat melody notes (first on ties; the explanation names the section)",
                 "share 0..1", "the weakest section's strong beats sit more on chord tones (low values name the section to revise)", 0.6, 1.0,
                 "section", "min(1, qualifying sections / 4)", "no chord map, or no section with at least four strong-beat melody notes",
                 "shared-input: song.melody_strong_beat_chord_tones", kFitSource),
        songSpec("song.section_contrast", M::Arrangement, K::Descriptor,
                 "segments = declared sections (at least two, start-bar order), else consecutive 8-bar blocks from bar 0 to the bar of the last onset "
                 "(trailing block kept from 4 bars; none below 16 bars); per segment with onsets: d = onsets (all tracks) / bars, p = mean pitch of "
                 "pitched onsets, a = tracks with an onset; D(X, Y) = mean of |dX - dY| / max(dX, dY), min(1, |pX - pY| / 12) (when both have pitched "
                 "onsets) and |aX - aY| / max(aX, aY); raw = mean D over consecutive segments with onsets",
                 "contrast 0..1", "consecutive sections differ more in density, register and number of active parts", 0.15, 0.6, "section or 8-bar block",
                 "min(1, measured bars / 64) x min(1, consecutive pairs / 3)",
                 "fewer than two segments with onsets (no declared sections and fewer than 16 bars, or silent)",
                 "shared-input: arrangement.section_contrast, form.section_contrast", kContrastSource),
        songSpec("song.energy_curve_fit", M::LongForm, K::Guard,
                 "declared sections in start order; measured energy e = (d / max d + mean velocity / 127 + active tracks / tracks with notes) / 3 with d = "
                 "onsets per bar and mean velocity 0 for a silent section; plan = section ENERGY; both curves min-max normalized (a flat measured curve "
                 "normalizes to 0.5); raw = 1 - mean |plan - measured| (the explanation names the section with the largest gap, first on ties)",
                 "fit 0..1", "the measured energy curve follows the shape of the planned ENERGY values more closely (low values warn)", 0.7, 1.0, "section",
                 "min(1, sections / 6)", "fewer than three sections, planned energy flat, or no note inside the sections",
                 "shared-input: longform.energy_arc_fit, expression.dynamic_arc_fit", kEnergySource),
    };
}

std::vector<MetricValue> computeSongMetrics(const Composition& c) {
    if (core::guardMetricFamily("song")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    const auto specs = songSpecs();
    std::vector<MetricValue> out;
    const auto line = melodyNotes(c);
    const auto order = sectionOrder(c);

    // 1-2 hook
    {
        std::vector<std::size_t> choruses, others;
        for (std::size_t i : order) (lower(c.sections[i].type) == "chorus" ? choruses : others).push_back(i);
        std::vector<int> hook;
        std::string why;
        if (choruses.empty()) why = "no section of type chorus";
        else {
            const auto [a, b] = span(c, c.sections[choruses[0]].startBar, c.sections[choruses[0]].bars);
            if (notesIn(line, a, b) < kMinHookNotes) why = "first chorus melody shorter than four notes";
            else hook = intervalsIn(line, a, b, kHookNotes);
        }
        const std::string first = choruses.empty() ? std::string() : sectionName(c.sections[choruses[0]], choruses[0]);
        if (!why.empty()) out.push_back(unknownValue(specs[0], why));
        else if (choruses.size() < 2) out.push_back(unknownValue(specs[0], "fewer than two chorus sections"));
        else {
            double sum = 0, low = 2;
            std::string lowName;
            for (std::size_t k = 1; k < choruses.size(); ++k) {
                const auto& s = c.sections[choruses[k]];
                const auto [a, b] = span(c, s.startBar, s.bars);
                const double m = bestMatch(hook, intervalsIn(line, a, b));
                sum += m;
                if (m < low) { low = m; lowName = sectionName(s, choruses[k]); }
            }
            const double r = sum / double(choruses.size() - 1);
            out.push_back(knownValue(specs[0], r, r, confidenceFor(choruses.size() - 1, 2),
                                     "hook (first " + std::to_string(hook.size() + 1) + " melody notes of " + first + ") matches " + fmt(r) + " on average in " +
                                         std::to_string(choruses.size() - 1) + " later choruses; lowest " + fmt(low) + " in " + lowName));
        }
        if (!why.empty()) out.push_back(unknownValue(specs[1], why));
        else {
            double best = -1;
            std::string bestName;
            for (std::size_t i : others) {
                const auto& s = c.sections[i];
                const auto [a, b] = span(c, s.startBar, s.bars);
                if (notesIn(line, a, b) < 2) continue;
                const double m = bestMatch(hook, intervalsIn(line, a, b));
                if (m > best) { best = m; bestName = sectionName(s, i); }
            }
            if (best < 0) out.push_back(unknownValue(specs[1], "no non-chorus section with at least two melody notes"));
            else
                out.push_back(knownValue(specs[1], 1.0 - best, 1.0 - best, confidenceFor(hook.size(), 7),
                                         "hook of " + first + " matches at most " + fmt(best) + " outside choruses (" + bestName + ")"));
        }
    }

    // 3-6 melody-chord fit
    {
        const FitContext f = fitContext(c, harmonicSettingsFrom(c));
        const MelodySource src = melodySource(c);
        const auto mel = melodyTrackPtrs(c, src);
        FitAcc all;
        for (const Track* t : mel)
            for (const auto& n : t->notes) all.add(c, f, n);
        const std::string where = " over melody tracks " + trackList(mel) + " [melody: " + src.note + "]" + tensionNote(f);
        const std::string noMelody = src.kind == MelodySourceKind::None || all.notes == 0 ? "no melody notes (" + src.note + ")" : std::string();
        auto fitUnknown = [&](bool needChords) -> std::string {
            if (needChords && c.chords.empty()) return "no chord map";
            if (!noMelody.empty()) return noMelody;
            if (all.total <= 0) return "melody notes have no duration";
            return "";
        };
        if (auto w = fitUnknown(true); !w.empty()) out.push_back(unknownValue(specs[2], w));
        else
            out.push_back(knownValue(specs[2], all.onChord / all.total, all.onChord / all.total, confidenceFor(all.notes, 64),
                                     "chord-tone share of melody time " + fmt(all.onChord / all.total) + where));
        if (c.chords.empty()) out.push_back(unknownValue(specs[3], "no chord map"));
        else if (!noMelody.empty()) out.push_back(unknownValue(specs[3], noMelody));
        else if (all.strong == 0) out.push_back(unknownValue(specs[3], "no melody note on a strong beat"));
        else {
            const double r = double(all.strongOn) / double(all.strong);
            out.push_back(knownValue(specs[3], r, r, confidenceFor(std::size_t(all.strong), 32),
                                     std::to_string(all.strongOn) + " of " + std::to_string(all.strong) + " strong-beat melody notes are chord tones" + where));
        }
        if (auto w = fitUnknown(false); !w.empty()) out.push_back(unknownValue(specs[4], w));
        else
            out.push_back(knownValue(specs[4], all.inScale / all.total, all.inScale / all.total, confidenceFor(all.notes, 64),
                                     "in-scale share of melody time " + fmt(all.inScale / all.total) + " (" + c.key.scale + ")" + where));
        if (c.chords.empty()) out.push_back(unknownValue(specs[5], "no chord map"));
        else {
            double low = 2;
            std::string lowName;
            std::size_t qualifying = 0;
            for (std::size_t i : order) {
                const auto& s = c.sections[i];
                const auto [a, b] = span(c, s.startBar, s.bars);
                int strong = 0, on = 0;
                for (const Track* t : mel)
                    for (const auto& n : t->notes) {
                        if (n.start < a || n.start >= b || !strongBeat(c, f, n.start)) continue;
                        ++strong;
                        if (chordTone(f, chordAt(f, n.start), n.pitch)) ++on;
                    }
                if (strong < kMinSectionStrong) continue;
                ++qualifying;
                const double r = double(on) / double(strong);
                if (r < low) { low = r; lowName = sectionName(s, i); }
            }
            if (qualifying == 0) out.push_back(unknownValue(specs[5], "no section with at least four strong-beat melody notes"));
            else
                out.push_back(knownValue(specs[5], low, low, confidenceFor(qualifying, 4),
                                         "weakest section " + lowName + ": strong-beat chord-tone share " + fmt(low) + " (of " + std::to_string(qualifying) +
                                             " sections)" + tensionNote(f)));
        }
    }

    // 7 section contrast
    {
        const auto segs = songContrastSegments(c);
        struct Measured { std::string label; int bars; SegFeatures f; };
        std::vector<Measured> m;
        for (const auto& s : segs) {
            const auto [a, b] = span(c, s.startBar, s.bars);
            auto f = features(c, a, b);
            if (f.onsets > 0 && s.bars > 0) m.push_back({s.label, s.bars, std::move(f)});
        }
        if (m.size() < 2) out.push_back(unknownValue(specs[6], "fewer than two segments with onsets (no declared sections and fewer than 16 bars, or silent)"));
        else {
            double sum = 0, top = -1;
            std::string topPair;
            int bars = 0;
            for (const auto& x : m) bars += x.bars;
            for (std::size_t i = 0; i + 1 < m.size(); ++i) {
                const auto& X = m[i].f;
                const auto& Y = m[i + 1].f;
                const double dx = X.onsets / m[i].bars, dy = Y.onsets / m[i + 1].bars;
                double d = std::fabs(dx - dy) / std::max(dx, dy);
                int parts = 1;
                if (X.pitched > 0 && Y.pitched > 0) {
                    d += std::min(1.0, std::fabs(X.pitchSum / X.pitched - Y.pitchSum / Y.pitched) / 12.0);
                    ++parts;
                }
                const double ax = double(X.tracks.size()), ay = double(Y.tracks.size());
                d += std::fabs(ax - ay) / std::max(ax, ay);
                ++parts;
                d /= parts;
                sum += d;
                if (d > top) { top = d; topPair = m[i].label + " -> " + m[i + 1].label; }
            }
            const std::size_t pairs = m.size() - 1;
            const double r = sum / double(pairs);
            const bool declared = !segs.empty() && segs.front().declared;
            out.push_back(knownValue(specs[6], r, r, confidenceFor(std::size_t(bars), 64) * confidenceFor(pairs, 3),
                                     "mean contrast " + fmt(r) + " over " + std::to_string(pairs) + " consecutive pairs of " +
                                         (declared ? std::string("declared sections") : std::string("8-bar blocks (no declared sections)")) + ", " +
                                         std::to_string(bars) + " bars measured; largest " + fmt(top) + " at " + topPair));
        }
    }

    // 8 energy curve
    {
        std::size_t withNotes = 0;
        for (const auto& t : c.tracks) withNotes += t.notes.empty() ? 0 : 1;
        double pmin = 2, pmax = -1;
        for (const auto& s : c.sections) { pmin = std::min(pmin, s.energy); pmax = std::max(pmax, s.energy); }
        if (c.sections.size() < 3) out.push_back(unknownValue(specs[7], "fewer than three sections"));
        else if (pmax - pmin < 1e-9) out.push_back(unknownValue(specs[7], "planned energy is flat"));
        else if (withNotes == 0) out.push_back(unknownValue(specs[7], "no notes"));
        else {
            std::vector<double> d, v, act;
            for (std::size_t i : order) {
                const auto& s = c.sections[i];
                const auto [a, b] = span(c, s.startBar, s.bars);
                const auto f = features(c, a, b);
                d.push_back(s.bars > 0 ? f.onsets / s.bars : 0.0);
                v.push_back(f.onsets > 0 ? f.velSum / f.onsets : 0.0);
                act.push_back(double(f.tracks.size()) / double(withNotes));
            }
            const double maxd = *std::max_element(d.begin(), d.end());
            if (maxd <= 0) out.push_back(unknownValue(specs[7], "no note inside the sections"));
            else {
                std::vector<double> e;
                for (std::size_t i = 0; i < d.size(); ++i) e.push_back((d[i] / maxd + v[i] / 127.0 + act[i]) / 3.0);
                const double emin = *std::min_element(e.begin(), e.end()), emax = *std::max_element(e.begin(), e.end());
                double gap = 0, worst = -1;
                std::string worstName;
                for (std::size_t k = 0; k < order.size(); ++k) {
                    const auto& s = c.sections[order[k]];
                    const double p = (s.energy - pmin) / (pmax - pmin);
                    const double q = emax - emin < 1e-12 ? 0.5 : (e[k] - emin) / (emax - emin);
                    const double g = std::fabs(p - q);
                    gap += g;
                    if (g > worst + 1e-12) { worst = g; worstName = sectionName(s, order[k]); }
                }
                const double r = 1.0 - gap / double(order.size());
                out.push_back(knownValue(specs[7], r, r, confidenceFor(order.size(), 6),
                                         "normalized measured energy vs plan ENERGY: mean gap " + fmt(gap / double(order.size())) + " over " +
                                             std::to_string(order.size()) + " sections; largest " + fmt(worst) + " at " + worstName));
            }
        }
    }
    return out;
}

}  // namespace detail

std::vector<MetricValue> computeSongDescriptors(const Composition& c) { return detail::computeSongMetrics(c); }

}  // namespace mg::analysis
