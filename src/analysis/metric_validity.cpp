// MG-287 metric validity study. See include/midigenesis/analysis/metric_validity.h. Pure C++20, no Qt, no network.
#include "midigenesis/analysis/metric_validity.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <set>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/paired_stats.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"
#include "midigenesis/evolution/critic_guided.h"

namespace mg::validity {

namespace {

double round6(double v) {
    if (!std::isfinite(v)) return v;
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    const double r = std::strtod(b, nullptr);
    return r == 0.0 ? 0.0 : r;
}
Json num(double v) { return std::isfinite(v) ? Json(round6(v)) : Json(nullptr); }
Json num(const std::optional<double>& v) { return v ? num(*v) : Json(nullptr); }
Json numP(double v) {
    if (!std::isfinite(v)) return Json(nullptr);
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return Json(std::strtod(b, nullptr));
}

std::optional<double> pearson(const std::vector<double>& a, const std::vector<double>& b) {
    const double n = static_cast<double>(a.size());
    const double ma = std::accumulate(a.begin(), a.end(), 0.0) / n, mb = std::accumulate(b.begin(), b.end(), 0.0) / n;
    double sab = 0, saa = 0, sbb = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        sab += (a[i] - ma) * (b[i] - mb);
        saa += (a[i] - ma) * (a[i] - ma);
        sbb += (b[i] - mb) * (b[i] - mb);
    }
    if (saa <= 0 || sbb <= 0) return std::nullopt;
    return sab / std::sqrt(saa * sbb);
}

std::map<std::string, std::optional<double>> metricValues(const Composition& c) {
    std::map<std::string, std::optional<double>> out;
    const auto all = analysis::computeSymbolicMetrics(c);
    for (const auto& id : studiedMetrics()) {
        out[id] = std::nullopt;
        for (const auto& v : all)
            if (v.id == id && !v.unknown) out[id] = v.value;
    }
    return out;
}

// Rank agreement of two vectors of arm means (Kendall-style over arm pairs; ties count 0); n >= 2.
double rankTau(const std::vector<double>& a, const std::vector<double>& b) {
    double s = 0;
    int pairs = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = i + 1; j < a.size(); ++j) {
            const double x = a[i] - a[j], y = b[i] - b[j];
            s += (x > 0 ? 1 : x < 0 ? -1 : 0) * (y > 0 ? 1 : y < 0 ? -1 : 0);
            ++pairs;
        }
    return pairs ? s / pairs : 0.0;
}

std::vector<std::string> rankingOf(const std::vector<std::string>& arms, const std::vector<double>& means) {
    std::vector<std::size_t> idx(arms.size());
    std::iota(idx.begin(), idx.end(), std::size_t{0});
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return means[a] > means[b]; });
    std::vector<std::string> out;
    for (auto i : idx) out.push_back(arms[i]);
    return out;
}

}  // namespace

// ---------------- statistics ----------------

std::vector<double> midRanks(const std::vector<double>& v) {
    std::vector<std::size_t> order(v.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return v[a] < v[b]; });
    std::vector<double> r(v.size(), 0.0);
    std::size_t i = 0;
    while (i < order.size()) {
        std::size_t j = i;
        while (j + 1 < order.size() && v[order[j + 1]] == v[order[i]]) ++j;
        const double rank = (static_cast<double>(i + 1) + static_cast<double>(j + 1)) / 2.0;
        for (std::size_t k = i; k <= j; ++k) r[order[k]] = rank;
        i = j + 1;
    }
    return r;
}

std::optional<double> spearman(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() < 3 || x.size() != y.size()) return std::nullopt;
    return pearson(midRanks(x), midRanks(y));
}

std::optional<double> kendallTauB(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() < 3 || x.size() != y.size()) return std::nullopt;
    double c = 0, d = 0, tx = 0, ty = 0;
    for (std::size_t i = 0; i < x.size(); ++i)
        for (std::size_t j = i + 1; j < x.size(); ++j) {
            const double dx = x[i] - x[j], dy = y[i] - y[j];
            if (dx == 0 && dy == 0) continue;
            if (dx == 0) tx += 1;
            else if (dy == 0) ty += 1;
            else if (dx * dy > 0) c += 1;
            else d += 1;
        }
    const double denom = std::sqrt((c + d + tx) * (c + d + ty));
    if (denom <= 0) return std::nullopt;
    return (c - d) / denom;
}

Correlation correlate(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y, int resamples,
                      std::uint64_t seed, int permutations) {
    Correlation c;
    std::vector<double> a, b;
    const std::size_t n = std::min(x.size(), y.size());
    c.excluded = static_cast<int>(std::max(x.size(), y.size()) - n);
    for (std::size_t i = 0; i < n; ++i) {
        if (x[i] && y[i] && std::isfinite(*x[i]) && std::isfinite(*y[i])) { a.push_back(*x[i]); b.push_back(*y[i]); }
        else ++c.excluded;
    }
    c.n = static_cast<int>(a.size());
    const auto rho = spearman(a, b);
    const auto tau = kendallTauB(a, b);
    if (!rho || !tau) {
        c.note = c.n < 3 ? "undefined: fewer than 3 complete pairs" : "undefined: one variable is constant";
        return c;
    }
    c.defined = true;
    c.rho = *rho;
    c.tauB = *tau;
    RandomStream rng(seed);
    std::vector<double> rs, ts;
    std::vector<double> sa(a.size()), sb(b.size());
    const int last = static_cast<int>(a.size()) - 1;
    for (int k = 0; k < resamples; ++k) {
        for (std::size_t i = 0; i < a.size(); ++i) {
            const auto j = static_cast<std::size_t>(rng.range(0, last));
            sa[i] = a[j];
            sb[i] = b[j];
        }
        const auto r = spearman(sa, sb);
        const auto t = kendallTauB(sa, sb);
        if (!r || !t) { ++c.undefinedResamples; continue; }
        rs.push_back(*r);
        ts.push_back(*t);
    }
    if (rs.empty()) { c.rhoLow = c.rhoHigh = c.rho; c.tauLow = c.tauHigh = c.tauB; }
    else {
        c.rhoLow = stats::quantile7(rs, 0.025);
        c.rhoHigh = stats::quantile7(rs, 0.975);
        c.tauLow = stats::quantile7(ts, 0.025);
        c.tauHigh = stats::quantile7(ts, 0.975);
    }
    RandomStream prng(seed ^ 0x9E3779B97F4A7C15ull);
    int extreme = 0;
    std::vector<double> perm = b;
    for (int k = 0; k < permutations; ++k) {
        for (int i = static_cast<int>(perm.size()) - 1; i > 0; --i) std::swap(perm[static_cast<std::size_t>(i)], perm[static_cast<std::size_t>(prng.range(0, i))]);
        const auto r = spearman(a, perm);
        if (r && std::abs(*r) >= std::abs(c.rho) - 1e-12) ++extreme;
    }
    c.pPermutation = static_cast<double>(1 + extreme) / static_cast<double>(1 + std::max(permutations, 0));
    return c;
}

std::string levelName(Level l) { return l == Level::Interval ? "interval" : "ordinal"; }

std::optional<double> krippendorffAlpha(const std::vector<std::vector<std::optional<double>>>& raterByUnit, Level level) {
    std::size_t units = 0;
    for (const auto& r : raterByUnit) units = std::max(units, r.size());
    std::vector<std::vector<double>> pairable;
    for (std::size_t u = 0; u < units; ++u) {
        std::vector<double> vals;
        for (const auto& r : raterByUnit) if (u < r.size() && r[u] && std::isfinite(*r[u])) vals.push_back(*r[u]);
        if (vals.size() >= 2) pairable.push_back(vals);
    }
    if (pairable.size() < 2) return std::nullopt;
    std::map<double, double> freq;
    double n = 0;
    for (const auto& vals : pairable) for (double v : vals) { freq[v] += 1; n += 1; }
    auto delta2 = [&](double a, double b) {
        if (level == Level::Interval) return (a - b) * (a - b);
        const double lo = std::min(a, b), hi = std::max(a, b);
        double s = 0;
        for (const auto& [g, f] : freq) if (g >= lo && g <= hi) s += f;
        s -= (freq[a] + freq[b]) / 2.0;
        return s * s;
    };
    double dO = 0;
    for (const auto& vals : pairable) {
        const double m = static_cast<double>(vals.size());
        for (std::size_t i = 0; i < vals.size(); ++i)
            for (std::size_t j = 0; j < vals.size(); ++j)
                if (i != j) dO += delta2(vals[i], vals[j]) / (m - 1);
    }
    double dE = 0;
    for (const auto& [c, fc] : freq)
        for (const auto& [k, fk] : freq) dE += fc * fk * delta2(c, k);
    if (dE <= 0) return std::nullopt;
    return 1.0 - (n - 1) * dO / dE;
}

// ---------------- metric versus human ratings ----------------

std::string stimulusKey(const std::string& arm, const std::string& prompt, std::uint64_t seed) { return arm + "|" + prompt + "|" + std::to_string(seed); }

Result<HumanValidity> metricHumanValidity(const study::RatingData& d, const MetricTable& metrics, const HumanValidityConfig& cfg) {
    using R = Result<HumanValidity>;
    if (d.records.empty()) return R::fail("validity.bad_input", "no rating records");
    for (const auto& s : cfg.scales) {
        const auto* sc = study::findScale(s);
        if (!sc || sc->role == study::ScaleRole::Usability) return R::fail("validity.bad_input", "unknown stimulus scale " + s);
    }
    const auto& mids = cfg.metrics.empty() ? studiedMetrics() : cfg.metrics;
    HumanValidity h;
    h.provenance = d.provenance;
    h.humanEvidence = study::isHumanEvidence(d);
    h.label = h.humanEvidence ? study::kOwnerRunLabel : (d.provenance == "synthetic-test" ? study::kSyntheticLabel : study::kMixedLabel);
    std::set<std::string> keys, raters;
    for (const auto& r : d.records) { keys.insert(stimulusKey(r.arm, r.promptId, r.seed)); raters.insert(r.rater); }
    const std::vector<std::string> keyList(keys.begin(), keys.end());
    const std::vector<std::string> raterList(raters.begin(), raters.end());
    for (const auto& scale : cfg.scales) {
        std::map<std::string, std::vector<double>> byKey;
        std::map<std::string, std::map<std::string, double>> byRater;
        for (const auto& r : d.records) {
            auto it = r.scores.find(scale);
            if (it == r.scores.end()) continue;
            const auto k = stimulusKey(r.arm, r.promptId, r.seed);
            byKey[k].push_back(it->second);
            byRater[r.rater][k] = it->second;
        }
        std::vector<std::optional<double>> y;
        for (const auto& k : keyList) {
            auto it = byKey.find(k);
            y.push_back(it == byKey.end() ? std::nullopt : std::optional<double>(stats::mean(it->second)));
        }
        std::vector<stats::FamilyCell> family;
        const std::size_t first = h.rows.size();
        for (const auto& m : mids) {
            std::vector<std::optional<double>> x;
            for (const auto& k : keyList) {
                std::optional<double> v;
                auto it = metrics.find(k);
                if (it != metrics.end()) { auto jt = it->second.find(m); if (jt != it->second.end()) v = jt->second; }
                x.push_back(v);
            }
            HumanValidityRow row;
            row.metric = m;
            row.scale = scale;
            row.c = correlate(x, y, cfg.resamples, cfg.seed, cfg.permutations);
            stats::FamilyCell f;
            f.id = m;
            if (row.c.defined) f.p = row.c.pPermutation;
            family.push_back(f);
            h.rows.push_back(row);
        }
        const auto holm = stats::holm(family, cfg.alpha);
        for (std::size_t i = 0; i < holm.size(); ++i) { h.rows[first + i].holmAdjustedP = holm[i].adjustedP; h.rows[first + i].holmRejected = holm[i].rejected; }
        std::vector<std::vector<std::optional<double>>> matrix;
        for (const auto& rater : raterList) {
            std::vector<std::optional<double>> row;
            for (const auto& k : keyList) {
                auto it = byRater[rater].find(k);
                row.push_back(it == byRater[rater].end() ? std::nullopt : std::optional<double>(it->second));
            }
            matrix.push_back(row);
        }
        for (Level l : {Level::Interval, Level::Ordinal}) {
            ReliabilityRow rr;
            rr.scale = scale;
            rr.level = l;
            rr.units = static_cast<int>(keyList.size());
            rr.raters = static_cast<int>(raterList.size());
            rr.alpha = krippendorffAlpha(matrix, l);
            h.reliability.push_back(rr);
        }
    }
    return h;
}

Json humanValidityToJson(const HumanValidity& h) {
    Json j = Json::object();
    j["schema"] = "midigenesis.metric-human-validity";
    j["version"] = 1;
    j["provenance"] = h.provenance;
    j["human_evidence"] = h.humanEvidence;
    j["label"] = h.label;
    Json rows = Json::array();
    for (const auto& r : h.rows) {
        Json o = Json::object();
        o["metric"] = r.metric;
        o["scale"] = r.scale;
        o["n"] = r.c.n;
        o["excluded"] = r.c.excluded;
        o["defined"] = r.c.defined;
        o["note"] = r.c.note;
        if (r.c.defined) {
            o["spearman"] = num(r.c.rho);
            o["spearman_ci95"] = Json(JsonArray{num(r.c.rhoLow), num(r.c.rhoHigh)});
            o["kendall_tau_b"] = num(r.c.tauB);
            o["kendall_ci95"] = Json(JsonArray{num(r.c.tauLow), num(r.c.tauHigh)});
            o["p_permutation"] = numP(r.c.pPermutation);
            o["holm_adjusted_p"] = numP(r.holmAdjustedP);
            o["holm_rejected"] = r.holmRejected;
        }
        rows.push(o);
    }
    j["correlations"] = rows;
    Json rel = Json::array();
    for (const auto& r : h.reliability) {
        Json o = Json::object();
        o["scale"] = r.scale;
        o["level"] = levelName(r.level);
        o["units"] = r.units;
        o["raters"] = r.raters;
        o["krippendorff_alpha"] = num(r.alpha);
        rel.push(o);
    }
    j["reliability"] = rel;
    return j;
}

// ---------------- validity without humans ----------------

const std::vector<std::string>& studiedMetrics() {
    static const std::vector<std::string> m = {"harmony.cadence_coverage", "longform.final_resolution", "longform.energy_arc_fit",
                                               "melody.phrase_development", "interval.gap_fill",     "melody.leap_recovery",
                                               "harmony.chord_tone_ratio",  "rhythm.accent_alignment"};
    return m;
}

std::vector<InvarianceRow> invarianceChecks(const std::vector<analysis::CalibrationReference>& refs) {
    std::vector<InvarianceRow> rows;
    for (auto kind : {analysis::Perturbation::Tempo, analysis::Perturbation::Velocity}) {
        std::map<std::string, InvarianceRow> acc;
        for (const auto& id : studiedMetrics()) {
            InvarianceRow r;
            r.metric = id;
            r.perturbation = kind == analysis::Perturbation::Tempo ? "tempo x1.3" : "velocity x0.82";
            r.expectation = (kind == analysis::Perturbation::Velocity && id == "rhythm.accent_alignment") ? "near-invariant" : "invariant";
            r.tolerance = r.expectation == "invariant" ? 1e-9 : 0.05;
            acc[id] = r;
        }
        for (const auto& ref : refs) {
            auto sweep = analysis::sensitivitySweep(ref.composition, kind, 3);
            if (!sweep) continue;
            for (const auto& row : sweep.value().rows) {
                auto it = acc.find(row.metricId);
                if (it == acc.end()) continue;
                if (row.values.size() < 4 || !row.values[0] || !row.values[3]) { ++it->second.unknown; continue; }
                ++it->second.pieces;
                const double change = *row.values[3] - *row.values[0];
                if (std::abs(change) > std::abs(it->second.largestChange)) it->second.largestChange = change;  // MG-2420
                it->second.maxAbsChange = std::max(it->second.maxAbsChange, std::abs(change));
            }
        }
        for (const auto& id : studiedMetrics()) {
            auto r = acc[id];
            r.maxAbsChange = round6(r.maxAbsChange);
            r.largestChange = round6(r.largestChange);
            r.pass = r.pieces > 0 && r.maxAbsChange <= r.tolerance;
            rows.push_back(r);
        }
    }
    return rows;
}

// MG-717: a preset of the one planting library (pitch_order at its top level), not a second generator; the output is
// the same pitch shuffle as before (core.r6_construct_levels_labels compares it with the former algorithm).
Composition degrade(const Composition& c, std::uint64_t seed) {
    analysis::ConstructRequest req;
    req.construct = "pitch_order";
    req.level = analysis::kConstructLevels - 1;
    req.seed = seed;
    return analysis::plantConstruct(c, req).value().output;
}

std::vector<KnownGroupsRow> knownGroups(const std::vector<analysis::CalibrationReference>& refs, std::uint64_t seed) {
    static const std::set<std::string> lower = {"melody.phrase_development", "interval.gap_fill", "melody.leap_recovery", "harmony.chord_tone_ratio"};
    std::map<std::string, std::vector<double>> diffs;
    std::map<std::string, int> unknown;
    for (std::size_t i = 0; i < refs.size(); ++i) {
        const auto before = metricValues(refs[i].composition);
        const auto after = metricValues(degrade(refs[i].composition, seed + i));
        for (const auto& id : studiedMetrics()) {
            const auto& a = before.at(id);
            const auto& b = after.at(id);
            if (a && b) diffs[id].push_back(round6(*b - *a));
            else ++unknown[id];
        }
    }
    std::vector<KnownGroupsRow> rows;
    for (const auto& id : studiedMetrics()) {
        KnownGroupsRow r;
        r.metric = id;
        r.expectation = lower.count(id) ? "lower" : "unchanged";
        const auto& d = diffs[id];
        r.n = static_cast<int>(d.size());
        r.unknown = unknown[id];
        int expected = 0;
        for (double x : d) {
            r.maxAbsChange = std::max(r.maxAbsChange, std::abs(x));
            if (r.expectation == "lower" ? x < 0 : std::abs(x) <= 1e-9) ++expected;
        }
        r.shareExpected = r.n ? static_cast<double>(expected) / r.n : 0.0;
        r.meanChange = r.n ? stats::mean(d) : 0.0;
        if (r.n) {  // MG-2420
            std::vector<double> sorted = d;
            std::sort(sorted.begin(), sorted.end());
            const std::size_t h = sorted.size() / 2;
            r.medianChange = sorted.size() % 2 ? sorted[h] : (sorted[h - 1] + sorted[h]) / 2.0;
        }
        r.test = stats::wilcoxonSignedRank(d);
        r.r = stats::rankBiserial(r.test);
        const auto ci = stats::bootstrapRankBiserial(d, 2000, seed);
        r.rLow = ci.low;
        r.rHigh = ci.high;
        if (r.expectation == "lower") {
            if (r.test.n < 6) r.verdict = "inconclusive";
            else r.verdict = (r.shareExpected >= 0.7 && r.test.pTwoSided <= 0.05 && r.r < 0) ? "pass" : "fail";
        } else {
            r.verdict = r.n == 0 ? "inconclusive" : (expected == r.n ? "pass" : "fail");
        }
        rows.push_back(r);
    }
    return rows;
}

std::vector<GamingRow> gamingProbe(const std::vector<analysis::CalibrationReference>& refs, int budget, std::uint64_t seed) {
    std::vector<const analysis::CalibrationReference*> pieces;
    std::map<std::string, int> perStyle;
    for (const auto& r : refs)
        if (r.split == analysis::CalibrationSplit::Calibration && perStyle[r.style] < 2) { pieces.push_back(&r); ++perStyle[r.style]; }
    std::vector<GamingRow> rows;
    for (const auto& id : studiedMetrics()) {
        GamingRow g;
        g.metric = id;
        g.budget = budget;
        double gainSum = 0, otherSum = 0;
        int pieceCount = 0;
        for (std::size_t pi = 0; pi < pieces.size(); ++pi) {
            const auto& start = pieces[pi]->composition;
            const auto before = metricValues(start);
            const evo::ScoreFn fit = [&id](const Composition& c) {
                const auto all = analysis::computeSymbolicMetrics(c);
                for (const auto& v : all) if (v.id == id) return v.unknown ? 0.0 : v.value;
                return 0.0;
            };
            auto run = evo::randomMutationSearch(start, budget, seed + pi, fit);
            if (!run) continue;
            const auto after = metricValues(run.value().best);
            const double gain = (before.at(id) && after.at(id)) ? *after.at(id) - *before.at(id) : 0.0;
            double other = 0;
            int others = 0;
            for (const auto& o : studiedMetrics()) {
                if (o == id || !before.at(o) || !after.at(o)) continue;
                other += *after.at(o) - *before.at(o);
                ++others;
            }
            gainSum += gain;
            otherSum += others ? other / others : 0.0;
            g.maxTargetGain = std::max(g.maxTargetGain, round6(gain));
            ++pieceCount;
        }
        g.pieces = pieceCount;
        g.meanTargetGain = pieceCount ? round6(gainSum / pieceCount) : 0.0;
        g.meanOtherChange = pieceCount ? round6(otherSum / pieceCount) : 0.0;
        if (g.meanTargetGain >= 0.10 && g.meanOtherChange <= -0.02) g.flag = "gameable";
        else if (g.meanTargetGain >= 0.10) g.flag = "inflatable";
        else g.flag = "resistant";
        rows.push_back(g);
    }
    return rows;
}

std::vector<RankStabilityRow> rankStability(const Json& report, int resamples, std::uint64_t seed) {
    static const std::vector<std::string> outcomeIds = {"O1", "O2", "O3", "O4", "O5"};
    std::vector<RankStabilityRow> rows;
    const bool have = report.isObject() && report["cells"].isArray() && !report["cells"].asArray().empty();
    for (const auto& oid : outcomeIds) {
        RankStabilityRow r;
        r.outcome = oid;
        if (!have) { r.status = "not run: no benchmark report"; rows.push_back(r); continue; }
        // arm -> (prompt, seed) -> value
        std::map<std::string, std::map<std::pair<std::string, std::int64_t>, double>> v;
        for (const auto& c : report["cells"].asArray()) {
            if (c["status"].asString() != "ok") continue;
            const auto& x = c["outcomes"][oid];
            if (!x.isNumber()) continue;
            v[c["arm"].asString()][{c["prompt"].asString(), c["seed"].asInt()}] = x.asDouble();
        }
        for (const auto& [arm, m] : v) r.arms.push_back(arm);
        if (r.arms.size() < 2) { r.status = "not run: fewer than 2 arms with known values"; rows.push_back(r); continue; }
        std::vector<std::pair<std::string, std::int64_t>> cases;
        for (const auto& [k, x] : v.begin()->second) {
            bool all = true;
            for (const auto& [arm, m] : v) all = all && m.count(k);
            if (all) cases.push_back(k);
        }
        r.cases = static_cast<int>(cases.size());
        if (cases.empty()) { r.status = "not run: no case complete for every arm"; rows.push_back(r); continue; }
        auto meansOf = [&](const std::vector<std::pair<std::string, std::int64_t>>& cs) {
            std::vector<double> means;
            for (const auto& arm : r.arms) {
                double s = 0;
                for (const auto& k : cs) s += v[arm][k];
                means.push_back(s / static_cast<double>(cs.size()));
            }
            return means;
        };
        const auto full = meansOf(cases);
        r.ranking = rankingOf(r.arms, full);
        std::map<std::int64_t, std::vector<std::pair<std::string, std::int64_t>>> bySeed;
        std::map<std::string, std::vector<std::pair<std::string, std::int64_t>>> byPrompt;
        for (const auto& k : cases) { bySeed[k.second].push_back(k); byPrompt[k.first].push_back(k); }
        std::vector<std::vector<double>> seedMeans;
        for (const auto& [s, cs] : bySeed) seedMeans.push_back(meansOf(cs));
        if (seedMeans.size() >= 2) {
            double sum = 0;
            int pairs = 0;
            for (std::size_t i = 0; i < seedMeans.size(); ++i)
                for (std::size_t j = i + 1; j < seedMeans.size(); ++j) { sum += rankTau(seedMeans[i], seedMeans[j]); ++pairs; }
            r.meanSeedTau = round6(sum / pairs);
        }
        std::vector<std::string> prompts;
        for (const auto& [p, cs] : byPrompt) prompts.push_back(p);
        RandomStream rng(seed);
        int agree = 0;
        for (int k = 0; k < resamples; ++k) {
            std::vector<std::pair<std::string, std::int64_t>> cs;
            for (std::size_t i = 0; i < prompts.size(); ++i) {
                const auto& p = prompts[static_cast<std::size_t>(rng.range(0, static_cast<int>(prompts.size()) - 1))];
                cs.insert(cs.end(), byPrompt[p].begin(), byPrompt[p].end());
            }
            if (rankingOf(r.arms, meansOf(cs)) == r.ranking) ++agree;
        }
        if (resamples > 0) r.bootstrapAgreement = round6(static_cast<double>(agree) / resamples);
        r.status = "run";
        rows.push_back(r);
    }
    return rows;
}

// ---------------- report ----------------

Result<ValidityReport> runValidityStudy(const ValidityConfig& cfg, const Json* benchmarkReport) {
    ValidityReport r;
    r.config = cfg;
    const auto refs = analysis::syntheticCalibrationSet();
    r.referencePieces = static_cast<int>(refs.size());
    r.invariance = invarianceChecks(refs);
    r.knownGroups = knownGroups(refs, cfg.seed);
    r.gaming = gamingProbe(refs, cfg.gamingBudget, cfg.seed);
    r.rankStability = rankStability(benchmarkReport ? *benchmarkReport : Json::object(), cfg.rankResamples, cfg.seed);
    for (const auto& x : r.invariance)
        if (!x.pass) r.failures.push_back("invariance: " + x.metric + " under " + x.perturbation + " changed by up to " + std::to_string(x.maxAbsChange).substr(0, 8) +
                                          " (expected " + x.expectation + ")" + (x.pieces == 0 ? "; no known value" : ""));
    for (const auto& x : r.knownGroups)
        if (x.verdict != "pass") r.failures.push_back("known groups: " + x.metric + " " + x.verdict + " (expected " + x.expectation + ", " +
                                                      std::to_string(static_cast<int>(std::lround(100 * x.shareExpected))) + "% of " + std::to_string(x.n) + " pieces as expected)");
    for (const auto& x : r.gaming)
        if (x.flag == "gameable") r.failures.push_back("gaming: " + x.metric + " rises by " + std::to_string(x.meanTargetGain).substr(0, 6) +
                                                       " under single-metric search while the other studied metrics fall");
    for (const auto& x : r.rankStability)
        if (x.status == "run" && x.bootstrapAgreement && *x.bootstrapAgreement < 0.8)
            r.failures.push_back("rank stability: " + x.outcome + " arm ranking reproduced in only " + std::to_string(static_cast<int>(std::lround(100 * *x.bootstrapAgreement))) + "% of prompt resamples");
        else if (x.status != "run") r.failures.push_back("rank stability: " + x.outcome + " " + x.status);
    r.limitations = {
        "No human rating exists: metric-versus-human correlation and inter-rater reliability are not run (tooling verified on synthetic data only).",
        "Invariance, known-groups and gaming checks use 36 original synthetic reference pieces (MG-273), not real music; passing them does not show that a metric tracks what listeners hear.",
        "The degradation (pitch shuffle within each pitched track) is one constructed contrast; metrics may respond to it for reasons other than musical quality.",
        "Gaming uses a uniform random-mutation search with a small budget; a stronger optimiser could inflate metrics flagged resistant here.",
        "Rank stability uses the MG-286 tuning-set report (exploratory development data; failed and unknown cells excluded)."};
    return r;
}

Json reportToJson(const ValidityReport& r) {
    Json j = Json::object();
    j["schema"] = kReportSchema;
    j["version"] = kReportVersion;
    j["provenance"] = "original constructed fixtures (MG-273 synthetic reference set) and the project's MG-286 benchmark report; no human data";
    Json human = Json::object();
    human["metric_vs_human_correlation"] = kHumanBlocked;
    human["inter_rater_reliability"] = kHumanBlocked;
    human["tool"] = "validity_tool human RATINGS.json METRICS.json (owner-run data only)";
    j["human"] = human;
    Json sm = Json::array();
    for (const auto& m : studiedMetrics()) sm.push(m);
    j["studied_metrics"] = sm;
    Json cfg = Json::object();
    cfg["gaming_budget"] = r.config.gamingBudget;
    cfg["rank_resamples"] = r.config.rankResamples;
    cfg["seed"] = static_cast<std::int64_t>(r.config.seed);
    cfg["reference_pieces"] = r.referencePieces;
    j["config"] = cfg;
    Json inv = Json::array();
    for (const auto& x : r.invariance) {
        Json o = Json::object();
        o["metric"] = x.metric;
        o["perturbation"] = x.perturbation;
        o["expectation"] = x.expectation;
        o["tolerance"] = x.tolerance;
        o["pieces"] = x.pieces;
        o["unknown"] = x.unknown;
        o["max_abs_change"] = num(x.maxAbsChange);
        o["pass"] = x.pass;
        inv.push(o);
    }
    j["invariance"] = inv;
    Json kg = Json::array();
    for (const auto& x : r.knownGroups) {
        Json o = Json::object();
        o["metric"] = x.metric;
        o["expectation"] = x.expectation;
        o["rule"] = x.expectation == "lower" ? ">= 70% lower, exact Wilcoxon p <= 0.05, r < 0; < 6 non-zero pairs = inconclusive"
                                             : "every piece unchanged (|change| <= 1e-9)";
        o["n"] = x.n;
        o["unknown"] = x.unknown;
        o["share_expected"] = num(x.shareExpected);
        o["mean_change"] = num(x.meanChange);
        o["max_abs_change"] = num(x.maxAbsChange);
        o["n_nonzero"] = x.test.n;
        o["p"] = numP(x.test.pTwoSided);
        o["rank_biserial"] = num(x.r);
        o["ci95"] = Json(JsonArray{num(x.rLow), num(x.rHigh)});
        o["verdict"] = x.verdict;
        kg.push(o);
    }
    j["known_groups"] = kg;
    Json gm = Json::array();
    for (const auto& x : r.gaming) {
        Json o = Json::object();
        o["metric"] = x.metric;
        o["pieces"] = x.pieces;
        o["budget"] = x.budget;
        o["mean_target_gain"] = num(x.meanTargetGain);
        o["max_target_gain"] = num(x.maxTargetGain);
        o["mean_other_change"] = num(x.meanOtherChange);
        o["flag"] = x.flag;
        gm.push(o);
    }
    j["gaming"] = gm;
    Json rs = Json::array();
    for (const auto& x : r.rankStability) {
        Json o = Json::object();
        o["outcome"] = x.outcome;
        o["status"] = x.status;
        Json arms = Json::array();
        for (const auto& a : x.arms) arms.push(a);
        o["arms"] = arms;
        o["cases"] = x.cases;
        Json rk = Json::array();
        for (const auto& a : x.ranking) rk.push(a);
        o["ranking"] = rk;
        o["mean_seed_rank_agreement"] = num(x.meanSeedTau);
        o["bootstrap_agreement"] = num(x.bootstrapAgreement);
        rs.push(o);
    }
    j["rank_stability"] = rs;
    Json f = Json::array();
    for (const auto& x : r.failures) f.push(x);
    j["failures"] = f;
    j["failure_count"] = static_cast<std::int64_t>(r.failures.size());
    Json lim = Json::array();
    for (const auto& x : r.limitations) lim.push(x);
    j["limitations"] = lim;
    return j;
}

// ---------------- MG-2420 extension block ----------------

std::string statedDirection(const std::string& expectation) {
    if (expectation == "invariant" || expectation == "near-invariant" || expectation == "unchanged") return "unchanged";
    if (expectation == "lower") return "down";
    return "none stated";
}

namespace {
DirectionReading reading(const std::string& metric, const std::string& perturbation, const std::string& expectation, bool unchanged, double sign) {
    DirectionReading d;
    d.metric = metric;
    d.perturbation = perturbation;
    d.stated = statedDirection(expectation);
    d.observed = unchanged ? "unchanged" : (sign > 0 ? "up" : "down");
    d.agree = d.stated != "none stated" && d.stated == d.observed;
    return d;
}
}  // namespace

DirectionReading directionOf(const InvarianceRow& row) {
    return reading(row.metric, row.perturbation, row.expectation, row.maxAbsChange <= row.tolerance, row.largestChange);
}

DirectionReading directionOf(const KnownGroupsRow& row) {
    return reading(row.metric, "pitch shuffle", row.expectation, std::abs(row.medianChange) <= 1e-9, row.medianChange);
}

std::vector<StratifiedRanking> stratifiedRanking(const Json& report, const std::vector<RankStabilityRow>& pooled) {
    static const std::vector<std::string> outcomeIds = {"O1", "O2", "O3", "O4", "O5"};
    const bool have = report.isObject() && report["cells"].isArray() && !report["cells"].asArray().empty();
    std::vector<StratifiedRanking> out;
    for (const auto& oid : outcomeIds) {
        StratifiedRanking s;
        s.outcome = oid;
        for (const auto& p : pooled)
            if (p.outcome == oid) s.pooledOrder = p.ranking;
        if (!have) {
            s.status = "not run: no benchmark report";
            out.push_back(s);
            continue;
        }
        // prompt -> arm -> values over seeds
        std::map<std::string, std::map<std::string, std::vector<double>>> v;
        for (const auto& c : report["cells"].asArray()) {
            if (c["status"].asString() != "ok") continue;
            const auto& x = c["outcomes"][oid];
            if (!x.isNumber()) continue;
            v[c["prompt"].asString()][c["arm"].asString()].push_back(x.asDouble());
        }
        std::map<std::string, std::pair<double, int>> rankSum;  // arm -> (sum of ranks, strata)
        for (const auto& [prompt, arms] : v) {
            if (arms.size() < 2) {
                s.excluded.push_back(prompt);
                continue;
            }
            s.strata.push_back(prompt);
            std::vector<std::string> ids;
            std::vector<double> negMeans;  // rank 1 = highest mean
            for (const auto& [arm, xs] : arms) {
                ids.push_back(arm);
                negMeans.push_back(-std::accumulate(xs.begin(), xs.end(), 0.0) / static_cast<double>(xs.size()));
            }
            const auto ranks = midRanks(negMeans);
            for (std::size_t i = 0; i < ids.size(); ++i) {
                rankSum[ids[i]].first += ranks[i];
                ++rankSum[ids[i]].second;
            }
        }
        for (const auto& [arm, sum] : rankSum) s.arms.push_back({arm, sum.first / sum.second, sum.second});
        std::stable_sort(s.arms.begin(), s.arms.end(), [](const StratifiedArm& a, const StratifiedArm& b) {
            return a.meanRank != b.meanRank ? a.meanRank < b.meanRank : a.arm < b.arm;
        });
        for (const auto& a : s.arms) s.order.push_back(a.arm);
        s.status = s.strata.empty() ? "not run: no prompt with two valued arms" : "run";
        out.push_back(s);
    }
    return out;
}

Result<PerTrackReading> perTrackRhythm(const Composition& c, const std::string& metric) {
    using R = Result<PerTrackReading>;
    if (metric.rfind("rhythm.", 0) != 0) return R::fail("validity.not_rhythm_metric", "'" + metric + "' is not a rhythm-family metric");
    analysis::LocalizationOptions o;
    o.kinds = {analysis::SliceKind::Track};
    auto loc = analysis::localizeMetric(c, metric, o);
    if (!loc) return R::fail(loc.error().code, loc.error().message);
    PerTrackReading p;
    p.metric = metric;
    if (loc.value().global.unknown) p.combinedReason = loc.value().global.explanation;
    else p.combined = loc.value().global.value;
    for (const auto& s : loc.value().slices) {
        TrackReading t;
        t.track = s.track;
        t.name = s.label;
        if (s.unknown) t.reason = s.explanation.empty() ? "unknown" : s.explanation;
        else t.value = s.value;
        p.tracks.push_back(t);
    }
    return p;
}

ValidityExtension validityExtension(const ValidityReport& report, const Json* benchmarkReport, const std::vector<analysis::CalibrationReference>& refs) {
    ValidityExtension e;
    for (const auto& r : report.invariance) e.directions.push_back(directionOf(r));
    for (const auto& r : report.knownGroups) e.directions.push_back(directionOf(r));
    e.stratified = stratifiedRanking(benchmarkReport ? *benchmarkReport : Json::object(), report.rankStability);
    for (const auto& id : studiedMetrics()) {
        if (id.rfind("rhythm.", 0) != 0) continue;
        for (const auto& ref : refs)
            if (auto p = perTrackRhythm(ref.composition, id)) {
                p.value().piece = ref.id;
                e.perTrack.push_back(p.value());
            }
    }
    return e;
}

Json extensionToJson(const ValidityExtension& e) {
    Json j = Json::object();
    Json directions = Json::array();
    for (const auto& d : e.directions) {
        Json o = Json::object();
        o["metric"] = d.metric;
        o["perturbation"] = d.perturbation;
        o["stated"] = d.stated;
        o["observed"] = d.observed;
        o["agree"] = Json(d.agree);
        directions.push(o);
    }
    j["directions"] = directions;
    auto strings = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& s : v) a.push(Json(s));
        return a;
    };
    Json stratified = Json::array();
    for (const auto& s : e.stratified) {
        Json o = Json::object();
        o["outcome"] = s.outcome;
        o["status"] = s.status;
        o["strata"] = strings(s.strata);
        o["excluded"] = strings(s.excluded);
        Json arms = Json::array();
        for (const auto& a : s.arms) {
            Json x = Json::object();
            x["arm"] = a.arm;
            x["meanRank"] = num(a.meanRank);
            x["strata"] = Json(a.strata);
            arms.push(x);
        }
        o["arms"] = arms;
        o["order"] = strings(s.order);
        o["pooledOrder"] = strings(s.pooledOrder);
        stratified.push(o);
    }
    j["stratified"] = stratified;
    Json perTrack = Json::array();
    for (const auto& p : e.perTrack) {
        Json o = Json::object();
        if (!p.piece.empty()) o["piece"] = p.piece;
        o["metric"] = p.metric;
        o["combined"] = num(p.combined);
        if (!p.combinedReason.empty()) o["reason"] = p.combinedReason;
        Json tracks = Json::array();
        for (const auto& t : p.tracks) {
            Json x = Json::object();
            x["track"] = Json(t.track);
            x["name"] = t.name;
            if (t.value) x["value"] = num(*t.value);
            else {
                x["unknown"] = Json(true);
                x["reason"] = t.reason;
            }
            tracks.push(x);
        }
        o["tracks"] = tracks;
        perTrack.push(o);
    }
    j["perTrack"] = perTrack;
    return j;
}

}  // namespace mg::validity
