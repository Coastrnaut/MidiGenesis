// MG-267 development metrics: how the melody line treats its opening motif. The line is cut into cells of four
// intervals (cell 0 = the opening motif); later cells are classified with textbook motivic transformations
// (repeat, augmentation, diminution, inversion, retrograde, retrograde inversion, small variation) and compared
// with the motif by Levenshtein distance; exact transposed returns are found by sliding search. Vocabulary after
// Caplin 1998 (register S017); Herremans & Chew 2019 (S011) motivate measuring development. Four descriptors
// and one conformance metric (an even mix of related and new cells: an uncalibrated convention, never a quality
// score). Independent implementation; Qt-free.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "metric_families.h"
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
    s.scope = "melody line (Lead track, else the pitched track with the highest mean pitch; top note per onset)";
    s.confidence = std::move(confidence);
    s.unknownWhen = std::move(unknownWhen);
    s.overlap = std::move(overlap);
    s.fixture = "tests/unit/test_metric_development.cpp known transforms, developed vs shuffled control, repeat-only melody; reference fixtures; oracle tests/oracles/metric_family_oracle.py";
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

// ---- MG-680 (R6-016): development detector (red-phase stub) ----
const std::vector<std::string>& developmentTypes() {
    static const std::vector<std::string> t = {"exact", "reharmonised", "transposed", "augmented", "diminished", "varied", "re_rhythmed", "fragmented"};
    return t;
}
Result<DevelopmentReport> detectDevelopments(const Composition&, const std::vector<Note>&, const DevelopmentOptions&) { return DevelopmentReport{}; }
Json developmentReportJson(const DevelopmentReport&, const DevelopmentOptions&) { return Json::object(); }

}  // namespace mg::analysis
