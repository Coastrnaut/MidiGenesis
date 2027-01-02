// MG-267 development metrics: how the melody line treats its opening motif. The line is cut into cells of four
// intervals (cell 0 = the opening motif); later cells are classified with textbook motivic transformations
// (repeat, augmentation, diminution, inversion, retrograde, retrograde inversion, small variation) and compared
// with the motif by Levenshtein distance; exact transposed returns are found by sliding search. Vocabulary after
// Caplin 1998 (register S017); Herremans & Chew 2019 (S011) motivate measuring development. Four descriptors
// and one conformance metric (an even mix of related and new cells: an uncalibrated convention, never a quality
// score). Independent implementation; Qt-free.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <map>
#include <set>

#include "metric_families.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/analysis/development_detector.h"

namespace mg::analysis {

namespace {
struct Line {
    std::vector<int> iv;
    std::vector<Tick> ioi;
    std::vector<Tick> start;  // note onsets
};
Line lineOf(const Composition& c) {
    Line l;
    const auto notes = detail::melodyLineOf(c);
    for (const auto& n : notes) l.start.push_back(n.start);
    for (std::size_t i = 1; i < notes.size(); ++i) {
        l.iv.push_back(notes[i].pitch - notes[i - 1].pitch);
        l.ioi.push_back(notes[i].start - notes[i - 1].start);
    }
    return l;
}
int levenshtein(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> prev(b.size() + 1), cur(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = int(j);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        cur[0] = int(i);
        for (std::size_t j = 1; j <= b.size(); ++j)
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] != b[j - 1] ? 1 : 0)});
        std::swap(prev, cur);
    }
    return prev[b.size()];
}
std::vector<int> sub(const std::vector<int>& v, std::size_t from) { return {v.begin() + std::ptrdiff_t(from), v.begin() + std::ptrdiff_t(from + 4)}; }
std::vector<Tick> subT(const std::vector<Tick>& v, std::size_t from) { return {v.begin() + std::ptrdiff_t(from), v.begin() + std::ptrdiff_t(from + 4)}; }

std::string classify(const std::vector<int>& iv, const std::vector<Tick>& ioi, const std::vector<int>& m, const std::vector<Tick>& mioi) {
    if (iv == m) {
        bool defined = true;
        for (Tick x : mioi) defined = defined && x > 0;
        if (defined) {
            // all ratios ioi[k] / mioi[k] equal (exact integer cross-multiplication)
            bool constant = true;
            for (std::size_t k = 1; k < 4; ++k) constant = constant && ioi[k] * mioi[0] == ioi[0] * mioi[k];
            if (constant) {
                if (ioi[0] == mioi[0]) return "repeat";
                return ioi[0] > mioi[0] ? "augmentation" : "diminution";
            }
        }
        return "variation";
    }
    std::vector<int> inv(m.size()), rev(m.rbegin(), m.rend()), retro(m.size());
    for (std::size_t k = 0; k < m.size(); ++k) inv[k] = -m[k];
    for (std::size_t k = 0; k < m.size(); ++k) retro[k] = -rev[k];
    if (iv == inv) return "inversion";
    if (iv == retro) return "retrograde";
    if (iv == rev) return "retrograde_inversion";
    if (levenshtein(iv, m) <= 1) return "variation";
    return "other";
}

MetricSpec devSpec(std::string id, MetricKind kind, std::string formula, std::string units, std::string direction, double lo, double hi,
                   std::string confidence, std::string unknownWhen, std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::Melody;
    s.family = "development";
    s.version = 1;
    s.baseline = false;
    s.kind = kind;
    s.formula = std::move(formula);
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = "melody line (MG-617: all Lead-role tracks merged, else all non-bass theme tracks, else the highest-mean pitched track; top note per onset)";
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_development.cpp known transforms, developed vs shuffled control, repeat-only melody; reference fixtures; oracle tests/oracles/metric_family";
    return s;
}
const std::string kCells =
    "melody line intervals iv (semitones) and inter-onset intervals ioi (ticks); cell j = (iv[4j..4j+3], ioi[4j..4j+3]) for full cells; M = cell 0 (opening motif); m = later cells";
const std::string kClasses =
    "class of a later cell (first match): iv = M.iv with one constant ioi ratio q to M (q = 1 repeat, q > 1 augmentation, q < 1 diminution; otherwise variation); iv = -M.iv inversion; iv = -reverse(M.iv) retrograde; iv = reverse(M.iv) retrograde_inversion; Levenshtein(iv, M.iv) <= 1 variation; else other";
std::string fmt(double v) { return std::to_string(v).substr(0, 6); }
}  // namespace

namespace detail {

std::vector<MetricSpec> developmentSpecs() {
    using K = MetricKind;
    return {
        devSpec("development.motif_edit_distance", K::Descriptor, kCells + "; raw = mean Levenshtein distance (unit insert/delete/substitute) between each later cell's iv and M.iv; normalized = raw / 4",
                "edits per cell (0..4)", "later cells depart further from the opening motif's intervals", 0.2, 0.7, "min(1, m / 16)", "no later cell (fewer than 8 intervals)",
                "shared-input: melody.phrase_development"),
        devSpec("development.transformation_diversity", K::Descriptor, kCells + "; " + kClasses + " (developmentCellClasses); raw = distinct classes other than other; normalized = raw / 7",
                "classes (0..7)", "more kinds of motif transformation are used", 0.15, 0.7, "min(1, m / 16)", "no later cell (fewer than 8 intervals)", "independent"),
        devSpec("development.thematic_return_timing", K::Descriptor,
                kCells + "; occurrences = interval positions p (sliding, opening included) with iv[p..p+3] = M.iv, any transposition, rhythm ignored (motifReturnTicks); raw = mean gap between consecutive occurrence onsets in quarter notes; normalized = min(1, raw / 64)",
                "quarter notes", "the opening motif returns after longer stretches", 0.03, 0.5, "min(1, occurrences / 8)", "fewer than two occurrences of the motif",
                "shared-input: longform.theme_recurrence"),
        devSpec("development.novelty_ratio", K::Descriptor, "windows w_p = iv[p..p+3]; raw = windows at p = 1..n-4 whose interval sequence occurs at no earlier position / (n - 4)",
                "share of windows", "more of the melody's four-interval figures are heard for the first time", 0.3, 0.8, "min(1, windows / 64)",
                "fewer than 5 intervals (no window after the first)", "shared-input: melody.motif_recurrence"),
        devSpec("development.repetition_balance", K::Conformance, kCells + "; r = later cells with class other than other / m; raw = 4 r (1 - r)",
                "0..1", "closer to an even mix of motif-related and new cells (uncalibrated convention of unity and variety, not a quality score)", 0.5, 1.0,
                "min(1, m / 16)", "no later cell (fewer than 8 intervals)", "shared-input: longform.repetition_balance"),
    };
}

std::vector<MetricValue> computeDevelopmentMetrics(const Composition& c) {
    if (core::guardMetricFamily("development")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    std::vector<MetricValue> out;
    const auto specs = developmentSpecs();
    const Line l = lineOf(c);
    const std::size_t n = l.iv.size();
    const auto classes = developmentCellClasses(c);
    const std::size_t m = classes.size();
    const double confM = confidenceFor(m, 16);

    if (m == 0) {
        out.push_back(unknownValue(specs[0], "no later cell (fewer than 8 melody intervals)"));
        out.push_back(unknownValue(specs[1], "no later cell (fewer than 8 melody intervals)"));
    } else {
        const auto M = sub(l.iv, 0);
        double sum = 0;
        for (std::size_t j = 1; j <= m; ++j) sum += levenshtein(sub(l.iv, 4 * j), M);
        const double ed = sum / double(m);
        out.push_back(knownValue(specs[0], ed, ed / 4.0, confM, "mean edit distance " + fmt(ed) + " to the opening motif over " + std::to_string(m) + " later cells"));
        std::set<std::string> kinds;
        for (const auto& k : classes) if (k != "other") kinds.insert(k);
        std::string list;
        for (const auto& k : kinds) list += (list.empty() ? "" : ", ") + k;
        out.push_back(knownValue(specs[1], double(kinds.size()), double(kinds.size()) / 7.0, confM,
                                 std::to_string(kinds.size()) + " transformation classes" + (list.empty() ? std::string() : " (" + list + ")")));
    }
    {
        const auto ret = motifReturnTicks(c);
        if (ret.size() < 2) out.push_back(unknownValue(specs[2], ret.empty() ? "no opening motif (fewer than 4 melody intervals)" : "the opening motif never returns"));
        else {
            const double gap = double(ret.back() - ret.front()) / double(ret.size() - 1) / double(c.timeMap.ppq());
            out.push_back(knownValue(specs[2], gap, gap / 64.0, confidenceFor(ret.size(), 8),
                                     "motif heard " + std::to_string(ret.size()) + " times, mean gap " + fmt(gap) + " quarter notes"));
        }
    }
    if (n < 5) out.push_back(unknownValue(specs[3], "fewer than 5 melody intervals"));
    else {
        std::set<std::vector<int>> seen = {sub(l.iv, 0)};
        std::size_t fresh = 0;
        for (std::size_t p = 1; p + 4 <= n; ++p) fresh += seen.insert(sub(l.iv, p)).second;
        const double r = double(fresh) / double(n - 4);
        out.push_back(knownValue(specs[3], r, r, confidenceFor(n - 4, 64), std::to_string(fresh) + " of " + std::to_string(n - 4) + " later four-interval windows are new"));
    }
    if (m == 0) out.push_back(unknownValue(specs[4], "no later cell (fewer than 8 melody intervals)"));
    else {
        const double rel = double(std::count_if(classes.begin(), classes.end(), [](const std::string& k) { return k != "other"; })) / double(m);
        const double b = 4.0 * rel * (1.0 - rel);
        out.push_back(knownValue(specs[4], b, b, confM, "related share " + fmt(rel) + " of later cells"));
    }
    return out;
}

}  // namespace detail

std::vector<std::string> developmentCellClasses(const Composition& c) {
    const Line l = lineOf(c);
    std::vector<std::string> out;
    const std::size_t cells = l.iv.size() / 4;
    if (cells < 2) return out;
    const auto M = sub(l.iv, 0);
    const auto MT = subT(l.ioi, 0);
    for (std::size_t j = 1; j < cells; ++j) out.push_back(classify(sub(l.iv, 4 * j), subT(l.ioi, 4 * j), M, MT));
    return out;
}

std::vector<Tick> motifReturnTicks(const Composition& c) {
    const Line l = lineOf(c);
    std::vector<Tick> out;
    if (l.iv.size() < 4) return out;
    const auto M = sub(l.iv, 0);
    for (std::size_t p = 0; p + 4 <= l.iv.size(); ++p)
        if (std::equal(M.begin(), M.end(), l.iv.begin() + std::ptrdiff_t(p))) out.push_back(l.start[p]);
    return out;
}

std::vector<MetricValue> computeDevelopmentDescriptors(const Composition& c) { return detail::computeDevelopmentMetrics(c); }

// ---- MG-680 (R6-016): development detector ----
// Query-by-motif over the top voice (R6-018 rule: first pitched Lead-role track, else the pitched track with the highest
// mean pitch; highest note per onset). Integer tick arithmetic only. Types and thresholds: see development_detector.h
// and specs/680-mg-680-development-detector (FR-003, FR-004).
namespace {

bool devPitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

int devTopVoice(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (devPitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    auto mean = [](const Track& t) {
        std::int64_t s = 0;
        for (const auto& n : t.notes) s += n.pitch;
        return static_cast<double>(s) / static_cast<double>(t.notes.size());
    };
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (devPitched(c.tracks[i]) && (best < 0 || mean(c.tracks[i]) > mean(c.tracks[static_cast<std::size_t>(best)]))) best = static_cast<int>(i);
    return best;
}

std::vector<Note> devSkyline(const std::vector<Note>& notes) {
    std::map<Tick, Note> top;
    for (const auto& n : notes) {
        if (n.duration <= 0) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    for (auto& [s, n] : top) out.push_back(n);
    return out;
}

std::string devChordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return ch.symbol;
    return {};
}

int devRank(const std::string& type) {
    const auto& t = developmentTypes();
    return static_cast<int>(std::find(t.begin(), t.end(), type) - t.begin());
}

struct Cand {
    DevelopmentOccurrence occ;
    int rank = 0;
};

}  // namespace

const std::vector<std::string>& developmentTypes() {
    static const std::vector<std::string> t = {"exact", "reharmonised", "transposed", "augmented", "diminished", "varied", "re_rhythmed", "fragmented"};
    return t;
}

Result<DevelopmentReport> detectDevelopments(const Composition& c, const std::vector<Note>& motifIn, const DevelopmentOptions& opt) {
    const std::vector<Note> M = devSkyline(motifIn);
    if (static_cast<int>(M.size()) < kDevelopmentMinMotifNotes || static_cast<int>(M.size()) > kDevelopmentMaxMotifNotes)
        return Result<DevelopmentReport>::fail("development.bad_motif", "motif needs " + std::to_string(kDevelopmentMinMotifNotes) + ".." +
                                                                            std::to_string(kDevelopmentMaxMotifNotes) + " notes (one per onset), got " +
                                                                            std::to_string(M.size()));
    const int top = devTopVoice(c);
    if (top < 0) return Result<DevelopmentReport>::fail("development.no_top_voice", "no pitched track");
    const Track& tr = c.tracks[static_cast<std::size_t>(top)];
    const std::vector<Note> S = devSkyline(tr.notes);
    const std::size_t n = M.size();
    const int ppq = c.timeMap.ppq();
    const Tick tolOn = opt.onsetToleranceDiv > 0 ? ppq / opt.onsetToleranceDiv : 0;

    DevelopmentReport rep;
    rep.trackIndex = top;
    rep.track = tr.name;
    rep.trackId = static_cast<std::int64_t>(tr.id);
    rep.motifNotes = static_cast<int>(n);
    rep.motifStart = M.front().start;
    rep.motifEnd = 0;
    for (const auto& m : M) rep.motifEnd = std::max(rep.motifEnd, m.end());
    rep.onsetToleranceTicks = static_cast<int>(tolOn);

    std::vector<Tick> q(n);
    for (std::size_t k = 0; k < n; ++k) q[k] = M[k].start - M[0].start;

    auto make = [&](const std::string& type, std::size_t from, std::size_t to /*inclusive*/, int semis, int matched) {
        Cand cd;
        DevelopmentOccurrence& o = cd.occ;
        o.type = type;
        o.track = tr.name;
        o.trackId = rep.trackId;
        o.startTick = S[from].start;
        o.endTick = 0;
        for (std::size_t j = from; j <= to; ++j) o.endTick = std::max(o.endTick, S[j].end());
        o.semitones = semis;
        o.matchedNotes = matched;
        o.motifNotes = static_cast<int>(n);
        cd.rank = devRank(type);
        return cd;
    };

    std::vector<Cand> cands;
    for (std::size_t i = 0; i < S.size(); ++i) {
        const int s = S[i].pitch - M[0].pitch;
        bool full = false;
        // Full-length: n consecutive line notes with the motif's intervals.
        if (i + n <= S.size()) {
            bool pitches = true;
            for (std::size_t k = 0; k < n && pitches; ++k) pitches = S[i + k].pitch - M[k].pitch == s;
            if (pitches) {
                full = true;
                std::vector<Tick> r(n);
                for (std::size_t k = 0; k < n; ++k) r[k] = S[i + k].start - S[i].start;
                bool same = true;
                for (std::size_t k = 0; k < n && same; ++k) same = r[k] == q[k] && S[i + k].duration == M[k].duration;
                std::string type;
                std::string ratio;
                if (same) {
                    if (s != 0) type = "transposed";
                    else {
                        bool chordsSame = true;
                        for (std::size_t k = 0; k < n && chordsSame; ++k) chordsSame = devChordAt(c, S[i + k].start) == devChordAt(c, M[k].start);
                        type = chordsSame ? "exact" : "reharmonised";
                    }
                } else {
                    // Constant stretch num/den (den <= stretchMaxDen) of every onset offset and of the end of the last note.
                    const Tick endOcc = r[n - 1] + S[i + n - 1].duration, endMot = q[n - 1] + M[n - 1].duration;
                    const Tick tol = opt.stretchTickTolerance;
                    int bestNum = 0, bestDen = 0;
                    for (int den = 1; den <= opt.stretchMaxDen && bestDen == 0; ++den)
                        for (int num = 1; num <= opt.maxStretch.num * den; ++num) {
                            if (num == den || std::gcd(num, den) != 1) continue;
                            if (static_cast<std::int64_t>(num) * opt.minStretch.den < static_cast<std::int64_t>(opt.minStretch.num) * den) continue;
                            if (static_cast<std::int64_t>(num) * opt.maxStretch.den > static_cast<std::int64_t>(opt.maxStretch.num) * den) continue;
                            bool fits = std::llabs(endOcc * den - endMot * num) <= tol * den;
                            for (std::size_t k = 1; k < n && fits; ++k) fits = std::llabs(r[k] * den - q[k] * num) <= tol * den;
                            if (fits) { bestNum = num; bestDen = den; break; }
                        }
                    if (bestDen > 0) {
                        type = bestNum > bestDen ? "augmented" : "diminished";
                        ratio = std::to_string(bestNum) + "/" + std::to_string(bestDen);
                    } else type = "re_rhythmed";
                }
                Cand cd = make(type, i, i + n - 1, s, static_cast<int>(n));
                cd.occ.ratio = ratio;
                cands.push_back(cd);
            }
        }
        // Varied: every motif note in order, at most maxAddedPerNote added notes before each, onsets within tolerance.
        if (opt.maxAddedPerNote > 0) {
            std::size_t j = i;
            int added = 0;
            bool ok = true;
            for (std::size_t k = 1; k < n && ok; ++k) {
                ok = false;
                for (int skip = 0; skip <= opt.maxAddedPerNote; ++skip) {
                    const std::size_t x = j + 1 + static_cast<std::size_t>(skip);
                    if (x >= S.size()) break;
                    if (S[x].pitch - M[k].pitch == s && std::llabs((S[x].start - S[i].start) - q[k]) <= tolOn) {
                        added += skip;
                        j = x;
                        ok = true;
                        break;
                    }
                }
            }
            std::size_t from = i;
            if (ok && i > 0 && S[i - 1].start >= S[i].start - tolOn && S[i - 1].end() <= S[i].start) {  // grace before the first note
                ++added;
                from = i - 1;
            }
            if (ok && added > 0) {
                Cand cd = make("varied", from, j, s, static_cast<int>(n));
                cd.occ.addedNotes = added;
                cands.push_back(cd);
            }
        }
        // Fragmented: longest contiguous run of >= minFragmentNotes and < n motif notes, same intervals and rhythm.
        if (!full) {
            std::size_t bestM = 0, bestO = 0;
            int bestS = 0;
            for (std::size_t o = 0; o + 1 < n; ++o) {
                const int so = S[i].pitch - M[o].pitch;
                if (S[i].duration != M[o].duration) continue;
                std::size_t m = 1;
                while (o + m < n && i + m < S.size() && S[i + m].pitch - M[o + m].pitch == so &&
                       S[i + m].start - S[i].start == M[o + m].start - M[o].start && S[i + m].duration == M[o + m].duration)
                    ++m;
                if (m > bestM) { bestM = m; bestO = o; bestS = so; }
            }
            if (static_cast<int>(bestM) >= opt.minFragmentNotes && bestM < n) {
                Cand cd = make("fragmented", i, i + bestM - 1, bestS, static_cast<int>(bestM));
                cd.occ.keptNotes = static_cast<int>(bestM);
                cd.occ.motifOffset = static_cast<int>(bestO);
                cands.push_back(cd);
            }
        }
    }

    // Source: the exact occurrence at the motif's own onset; drop everything else overlapping the source span.
    std::vector<Cand> kept;
    for (auto& cd : cands) {
        const bool overlapsSource = cd.occ.startTick < rep.motifEnd && cd.occ.endTick > rep.motifStart;
        if (!overlapsSource) { kept.push_back(cd); continue; }
        if (cd.occ.type == "exact" && cd.occ.startTick == rep.motifStart && cd.occ.semitones == 0) {
            cd.occ.source = true;
            cd.rank = -1;
            kept.push_back(cd);
        }
    }
    // Overlaps: more matched motif notes, then type precedence, then earlier start.
    std::stable_sort(kept.begin(), kept.end(), [](const Cand& a, const Cand& b) {
        if (a.occ.matchedNotes != b.occ.matchedNotes) return a.occ.matchedNotes > b.occ.matchedNotes;
        if (a.rank != b.rank) return a.rank < b.rank;
        return a.occ.startTick < b.occ.startTick;
    });
    for (const auto& cd : kept) {
        auto clash = std::find_if(rep.occurrences.begin(), rep.occurrences.end(), [&](const DevelopmentOccurrence& o) {
            return cd.occ.startTick < o.endTick && cd.occ.endTick > o.startTick; });
        if (clash == rep.occurrences.end()) rep.occurrences.push_back(cd.occ);
        else if (!clash->source) clash->alternatives.push_back({cd.occ.type, cd.occ.startTick, cd.occ.endTick, cd.occ.semitones, cd.occ.matchedNotes});
    }
    for (auto& o : rep.occurrences)
        std::stable_sort(o.alternatives.begin(), o.alternatives.end(), [](const DevelopmentAlternative& a, const DevelopmentAlternative& b) {
            return a.startTick != b.startTick ? a.startTick < b.startTick : devRank(a.type) < devRank(b.type); });
    std::sort(rep.occurrences.begin(), rep.occurrences.end(), [](const DevelopmentOccurrence& a, const DevelopmentOccurrence& b) {
        return a.startTick < b.startTick; });
    for (auto& o : rep.occurrences) {
        const auto p = c.timeMap.positionAt(o.startTick);
        o.bar = p.bar + 1;
        o.beat = p.beat + 1;
        o.barLast = c.timeMap.positionAt(std::max<Tick>(o.startTick, o.endTick - 1)).bar + 1;
    }
    return rep;
}

Json developmentReportJson(const DevelopmentReport& r, const DevelopmentOptions& opt) {
    Json j = Json::object();
    j["schema"] = kDevelopmentReportSchema;
    j["track"] = r.track;
    j["track_id"] = r.trackId;
    Json m = Json::object();
    m["notes"] = r.motifNotes;
    m["start_tick"] = static_cast<std::int64_t>(r.motifStart);
    m["end_tick"] = static_cast<std::int64_t>(r.motifEnd);
    j["motif"] = m;
    Json o = Json::object();
    o["min_fragment_notes"] = opt.minFragmentNotes;
    o["onset_tolerance_ticks"] = r.onsetToleranceTicks;
    o["max_added_per_note"] = opt.maxAddedPerNote;
    o["stretch_max_den"] = opt.stretchMaxDen;
    o["min_stretch"] = std::to_string(opt.minStretch.num) + "/" + std::to_string(opt.minStretch.den);
    o["max_stretch"] = std::to_string(opt.maxStretch.num) + "/" + std::to_string(opt.maxStretch.den);
    o["stretch_tick_tolerance"] = opt.stretchTickTolerance;
    j["options"] = o;
    Json occs = Json::array();
    for (const auto& x : r.occurrences) {
        Json e = Json::object();
        e["type"] = x.type;
        e["source"] = x.source;
        e["track"] = x.track;
        e["track_id"] = x.trackId;
        e["bar"] = x.bar;
        e["beat"] = x.beat;
        e["bar_last"] = x.barLast;
        e["start_tick"] = static_cast<std::int64_t>(x.startTick);
        e["end_tick"] = static_cast<std::int64_t>(x.endTick);
        e["semitones"] = x.semitones;
        e["matched_notes"] = x.matchedNotes;
        e["motif_notes"] = x.motifNotes;
        if (x.type == "augmented" || x.type == "diminished") e["ratio"] = x.ratio;
        if (x.type == "varied") e["added_notes"] = x.addedNotes;
        if (x.type == "fragmented") {
            e["kept_notes"] = x.keptNotes;
            e["motif_offset"] = x.motifOffset;
        }
        Json alts = Json::array();
        for (const auto& a : x.alternatives) {
            Json aj = Json::object();
            aj["type"] = a.type;
            aj["start_tick"] = static_cast<std::int64_t>(a.startTick);
            aj["end_tick"] = static_cast<std::int64_t>(a.endTick);
            aj["semitones"] = a.semitones;
            aj["matched_notes"] = a.matchedNotes;
            alts.push(aj);
        }
        e["alternatives"] = alts;
        occs.push(e);
    }
    j["occurrences"] = occs;
    return j;
}

}  // namespace mg::analysis
