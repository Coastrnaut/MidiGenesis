// MG-742 (R6-216) metric reading (metric.voice/1): located instances of the version-1 formulas of the four voice.*
// rate metrics of src/analysis/metric_voice.cpp, under their own metric.voice.* rule ids, with the observation counts
// the formulas count. Uses the same helpers as computeVoiceMetrics (detail:: sonorityStream, soundingAt, pitchedNotes,
// pitchedOnsets, chordSoundingAt, skylineLine, isPitched), so findings / observations equals each metric's raw value.
// A descriptive rate of located instances only; never a definitions verdict (scope "metric"). Qt-free.
#include <algorithm>
#include <set>
#include <tuple>

#include "metric_families.h"
#include "midigenesis/theory/checkers.h"

namespace mg::theory {
namespace {

using analysis::detail::chordSoundingAt;
using analysis::detail::isPitched;
using analysis::detail::pitchedNotes;
using analysis::detail::pitchedOnsets;
using analysis::detail::skylineLine;
using analysis::detail::sonorityStream;
using analysis::detail::soundingAt;

Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.push_back(Json(x));
    return Json(std::move(a));
}

// Tracks (pitched, duration > 0) that sound `pitch` at `t`, ascending.
std::vector<int> tracksSounding(const Composition& c, Tick t, int pitch) {
    std::vector<int> out;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& tr = c.tracks[i];
        if (!isPitched(tr)) continue;
        for (const auto& n : tr.notes)
            if (n.duration > 0 && n.pitch == pitch && n.start <= t && t < n.end()) {
                out.push_back(static_cast<int>(i));
                break;
            }
    }
    return out;
}

// MG-4190: true when one pitched track sounds lowBefore then highAfter and another sounds highBefore then lowAfter
// (each pitch by exactly that one track), and the two parts are not parallel when paired by part. Parallel by part: both
// parts move, the same way, and the interval between them mod 12 is 0 or 7 at both onsets. False when the parts cannot be
// told apart.
[[maybe_unused]] bool crossedNotParallel(const Composition& c, Tick before, Tick after, int lowBefore, int highBefore, int lowAfter, int highAfter) {
    const auto only = [&](Tick t, int pitch) {
        const auto tr = tracksSounding(c, t, pitch);
        return tr.size() == 1 ? tr.front() : -1;
    };
    const int p = only(before, lowBefore), q = only(before, highBefore);
    if (p < 0 || q < 0 || p == q || only(after, highAfter) != p || only(after, lowAfter) != q) return false;
    const int mp = highAfter - lowBefore, mq = lowAfter - highBefore;
    if (mp == 0 || mq == 0) return true;  // one part holds its pitch while the other jumps over it: never a parallel
    const int ia = ((highBefore - lowBefore) % 12 + 12) % 12, ib = ((lowAfter - highAfter) % 12 + 12) % 12;
    return !((mp > 0) == (mq > 0) && ia == ib && (ia == 0 || ia == 7));
}

// MG-5031: what each pitched track sounds at every pitched onset (the onsets of sonorityStream).
struct TrackLine {
    int track;
    std::vector<std::vector<int>> sounding;
};

struct PartPair {
    int lowTrack, highTrack;
    std::size_t lowBefore, highBefore, lowAfter, highAfter;  // ranks in the two sonorities
    int interval;                                            // 0 or 7
};

// MG-5031: the pairs of parts that move in parallel octaves or fifths from onset s - 1 to s while a third part has crossed
// one of them, so that the formula's pairing by rank compares other notes. Both parts sound one pitch at both onsets, no
// other part sounds that pitch, and the two don't cross each other.
std::vector<PartPair> parallelByPart(const std::vector<TrackLine>& lines, std::size_t s, const std::vector<int>& x, const std::vector<int>& y) {
    const auto alone = [&](std::size_t at, int pitch) {
        std::size_t n = 0;
        for (const auto& l : lines) n += std::count(l.sounding[at].begin(), l.sounding[at].end(), pitch) > 0 ? 1 : 0;
        return n == 1;
    };
    const auto rank = [](const std::vector<int>& p, int pitch) {
        return static_cast<std::size_t>(std::find(p.begin(), p.end(), pitch) - p.begin());
    };
    std::vector<const TrackLine*> single;
    for (const auto& l : lines)
        if (l.sounding[s - 1].size() == 1 && l.sounding[s].size() == 1 && alone(s - 1, l.sounding[s - 1].front()) && alone(s, l.sounding[s].front()))
            single.push_back(&l);
    std::vector<PartPair> out;
    for (const auto* lo : single)
        for (const auto* hi : single) {
            const int l0 = lo->sounding[s - 1].front(), h0 = hi->sounding[s - 1].front();
            const int l1 = lo->sounding[s].front(), h1 = hi->sounding[s].front();
            if (l0 >= h0 || l1 >= h1 || l0 == l1 || h0 == h1 || (l1 > l0) != (h1 > h0)) continue;
            const int interval = (h0 - l0) % 12;
            if (interval != (h1 - l1) % 12 || (interval != 0 && interval != 7)) continue;
            const PartPair p{lo->track, hi->track, rank(x, l0), rank(x, h0), rank(y, l1), rank(y, h1), interval};
            if (p.lowBefore != p.lowAfter || p.highBefore != p.highAfter) out.push_back(p);  // else the formula pairs them itself
        }
    return out;
}

void locate(const Composition& c, MetricFinding& f) {
    const auto bp = c.timeMap.tickToBar(f.tick);
    const Tick perBeat = c.timeMap.ticksPerBeat(bp.bar);
    f.bar = bp.bar + 1;
    f.beat = 1.0 + double(bp.tickInBar) / double(perBeat > 0 ? perBeat : 480);
}

}  // namespace

const std::vector<std::string>& metricVoiceRuleIds() {
    static const std::vector<std::string> ids = {"metric.voice.parallel_fifths", "metric.voice.parallel_octaves_unisons",
                                                 "metric.voice.crossing", "metric.voice.spacing_wide",
                                                 "metric.voice.unresolved_leading_tone", "metric.voice.unresolved_seventh"};
    return ids;
}

MetricReport checkVoiceLeadingMetric(const Composition& c) {
    MetricReport r;
    const auto son = sonorityStream(c);
    auto add = [&](MetricFinding f) {
        locate(c, f);
        r.findings.push_back(std::move(f));
    };
    // MG-4190: counted by the version-1 formula, but not reported as a finding.
    auto addCounted = [&](MetricFinding f, const char* mark) {
        locate(c, f);
        r.counted.push_back(CountedPlace{std::move(f), mark});
    };

    // voice.parallel_perfect_rate: transitions between differing consecutive sonorities of equal size n >= 2.
    {
        std::size_t pairs = 0;
        std::vector<TrackLine> lines;  // MG-5031
        {
            const auto onsets = pitchedOnsets(c);
            for (std::size_t i = 0; i < c.tracks.size(); ++i)
                if (isPitched(c.tracks[i])) lines.push_back({static_cast<int>(i), soundingAt(onsets, pitchedNotes(c.tracks[i]))});
        }
        for (std::size_t s = 1; s < son.size(); ++s) {
            const auto& x = son[s - 1].pitches;
            const auto& y = son[s].pitches;
            if (y == x || x.size() != y.size() || x.size() < 2) continue;
            for (std::size_t i = 0; i < x.size(); ++i)
                for (std::size_t j = i + 1; j < x.size(); ++j) {
                    const int mi = y[i] - x[i], mj = y[j] - x[j];
                    if (mi == 0 || mj == 0) continue;
                    ++pairs;
                    const int ia = ((x[j] - x[i]) % 12 + 12) % 12, ib = ((y[j] - y[i]) % 12 + 12) % 12;
                    if (!((mi > 0) == (mj > 0) && ia == ib && (ia == 0 || ia == 7))) continue;
                    MetricFinding f;
                    f.ruleId = ia == 7 ? "metric.voice.parallel_fifths" : "metric.voice.parallel_octaves_unisons";
                    f.metric = "voice.parallel_perfect_rate";
                    f.tick = son[s].tick;
                    f.voices = {"r" + std::to_string(j), "r" + std::to_string(i)};
                    std::set<int> tr;
                    for (int t : tracksSounding(c, f.tick, y[j])) tr.insert(t);
                    for (int t : tracksSounding(c, f.tick, y[i])) tr.insert(t);
                    f.tracks.assign(tr.begin(), tr.end());
                    JsonObject w;
                    w["from"] = Json(JsonObject{{"pitches", intArray(x)}, {"tick", Json(son[s - 1].tick)}});
                    w["to"] = Json(JsonObject{{"pitches", intArray(y)}, {"tick", Json(son[s].tick)}});
                    w["ranks"] = intArray({static_cast<int>(j), static_cast<int>(i)});
                    // MG-4190: the ranks swapped parts when one part goes from the lower pitch to the upper one and
                    // another from the upper to the lower; such a pair is judged by part (the rule of
                    // voice.parallel_perfect_rate_v2) and, when not parallel by part, counted but not reported.
                    if (crossedNotParallel(c, son[s - 1].tick, son[s].tick, x[i], x[j], y[i], y[j])) {
                        w["crossed"] = Json(true);
                        f.witness = Json(std::move(w));
                        addCounted(std::move(f), "crossed_parts");
                        continue;
                    }
                    f.witness = Json(std::move(w));
                    add(std::move(f));
                }
            // MG-5031: a finding the formula does not count; "by_part" says so, and no value or observation changes.
            for (const auto& p : parallelByPart(lines, s, x, y)) {
                MetricFinding f;
                f.ruleId = p.interval == 7 ? "metric.voice.parallel_fifths" : "metric.voice.parallel_octaves_unisons";
                f.metric = "voice.parallel_perfect_rate";
                f.tick = son[s].tick;
                f.voices = {"r" + std::to_string(p.highAfter), "r" + std::to_string(p.lowAfter)};
                f.tracks = {std::min(p.lowTrack, p.highTrack), std::max(p.lowTrack, p.highTrack)};
                JsonObject w;
                w["from"] = Json(JsonObject{{"pitches", intArray(x)}, {"tick", Json(son[s - 1].tick)}});
                w["to"] = Json(JsonObject{{"pitches", intArray(y)}, {"tick", Json(son[s].tick)}});
                w["ranks"] = intArray({static_cast<int>(p.highAfter), static_cast<int>(p.lowAfter)});
                w["ranks_before"] = intArray({static_cast<int>(p.highBefore), static_cast<int>(p.lowBefore)});
                w["by_part"] = Json(true);
                f.witness = Json(std::move(w));
                add(std::move(f));
            }
        }
        r.observations["voice.parallel_perfect_rate"] = pairs;
    }

    // voice.crossing_rate: part pairs (lower median < higher median) at every pitched onset where both sound.
    {
        const auto onsets = pitchedOnsets(c);
        struct Part {
            int median;
            int track;
            std::vector<std::vector<int>> sounding;
        };
        std::vector<Part> parts;
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            const auto& t = c.tracks[i];
            if (!isPitched(t)) continue;
            auto notes = pitchedNotes(t);
            if (notes.empty()) continue;
            std::vector<int> ps;
            for (auto* n : notes) ps.push_back(n->pitch);
            std::sort(ps.begin(), ps.end());
            parts.push_back({ps[(ps.size() - 1) / 2], static_cast<int>(i), soundingAt(onsets, notes)});
        }
        std::size_t obs = 0;
        for (const auto& lo : parts)
            for (const auto& hi : parts) {
                if (lo.median >= hi.median) continue;
                for (std::size_t k = 0; k < onsets.size(); ++k) {
                    const auto& a = lo.sounding[k];
                    const auto& b = hi.sounding[k];
                    if (a.empty() || b.empty()) continue;
                    ++obs;
                    if (a.back() <= b.front()) continue;
                    MetricFinding f;
                    f.ruleId = "metric.voice.crossing";
                    f.metric = "voice.crossing_rate";
                    f.tick = onsets[k];
                    f.tracks = {hi.track, lo.track};
                    f.voices = {c.tracks[static_cast<std::size_t>(hi.track)].name, c.tracks[static_cast<std::size_t>(lo.track)].name};
                    JsonObject w;
                    w["tick"] = Json(onsets[k]);
                    w["higher"] = intArray(b);
                    w["lower"] = intArray(a);
                    f.witness = Json(std::move(w));
                    add(std::move(f));
                }
            }
        r.observations["voice.crossing_rate"] = obs;
    }

    // voice.spacing_wide_rate: sonorities with >= 3 pitches; the first gap above the lowest pitch wider than 12.
    {
        std::size_t n = 0;
        for (const auto& s : son) {
            if (s.pitches.size() < 3) continue;
            ++n;
            for (std::size_t i = 2; i < s.pitches.size(); ++i)
                if (s.pitches[i] - s.pitches[i - 1] > 12) {
                    MetricFinding f;
                    f.ruleId = "metric.voice.spacing_wide";
                    f.metric = "voice.spacing_wide_rate";
                    f.tick = s.tick;
                    f.voices = {"r" + std::to_string(i), "r" + std::to_string(i - 1)};
                    std::set<int> tr;
                    for (int t : tracksSounding(c, s.tick, s.pitches[i])) tr.insert(t);
                    for (int t : tracksSounding(c, s.tick, s.pitches[i - 1])) tr.insert(t);
                    f.tracks.assign(tr.begin(), tr.end());
                    JsonObject w;
                    w["tick"] = Json(s.tick);
                    w["pitches"] = intArray(s.pitches);
                    w["gap_index"] = static_cast<int>(i);
                    f.witness = Json(std::move(w));
                    add(std::move(f));
                    break;
                }
        }
        r.observations["voice.spacing_wide_rate"] = n;
    }

    // voice.unresolved_tendency: per pitched track skyline line, leading tones then dominant-seventh sevenths.
    {
        const int lt = theory::pc(c.key.tonic + 11);
        std::size_t tend = 0;
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            const auto& t = c.tracks[ti];
            if (!isPitched(t)) continue;
            const auto line = skylineLine(t);
            for (std::size_t i = 0; i + 1 < line.size(); ++i) {
                const int step = line[i + 1].pitch - line[i].pitch;
                const int p = theory::pc(line[i].pitch);
                std::string rule;
                const char* mark = nullptr;  // MG-4190: counted, not reported
                JsonObject w;
                if (p == lt) {
                    ++tend;
                    if (step != 1) rule = "metric.voice.unresolved_leading_tone";
                    // MG-4190: a leading tone followed by the same pitch is judged where the line leaves the pitch.
                    if (step == 0) {
                        std::size_t k = i + 1;
                        while (k < line.size() && line[k].pitch == line[i].pitch) ++k;
                        mark = k < line.size() && line[k].pitch - line[i].pitch == 1 ? "repeated_then_resolved" : "repeated";
                    }
                } else {
                    const ChordEvent* ch = chordSoundingAt(c, line[i].start);
                    if (!ch) continue;
                    const int root = theory::pc(ch->root);
                    bool has[12] = {};
                    for (int x : ch->pitchClasses) has[theory::pc(x)] = true;
                    if (!(has[theory::pc(root + 4)] && has[theory::pc(root + 7)] && has[theory::pc(root + 10)] && p == theory::pc(root + 10)))
                        continue;
                    ++tend;
                    if (step != -1 && step != -2) {
                        rule = "metric.voice.unresolved_seventh";
                        w["chord"] = Json(JsonObject{{"root", Json(root)}, {"symbol", Json(ch->symbol)}});
                    }
                }
                if (rule.empty()) continue;
                MetricFinding f;
                f.ruleId = rule;
                f.metric = "voice.unresolved_tendency";
                f.tick = line[i].start;
                f.tracks = {static_cast<int>(ti)};
                f.voices = {t.name};
                w["tick"] = Json(line[i].start);
                w["pitch"] = line[i].pitch;
                w["next_pitch"] = line[i + 1].pitch;
                if (mark) w["repeated"] = Json(true);
                f.witness = Json(std::move(w));
                if (mark) {
                    addCounted(std::move(f), mark);
                    continue;
                }
                add(std::move(f));
            }
        }
        r.observations["voice.unresolved_tendency"] = tend;
    }

    std::stable_sort(r.findings.begin(), r.findings.end(), [](const MetricFinding& a, const MetricFinding& b) {
        return std::tie(a.tick, a.ruleId, a.voices, a.tracks) < std::tie(b.tick, b.ruleId, b.voices, b.tracks);
    });
    std::stable_sort(r.counted.begin(), r.counted.end(), [](const CountedPlace& x, const CountedPlace& y) {
        const MetricFinding &a = x.finding, &b = y.finding;
        return std::tie(a.tick, a.ruleId, a.voices, a.tracks) < std::tie(b.tick, b.ruleId, b.voices, b.tracks);
    });
    return r;
}

}  // namespace mg::theory
