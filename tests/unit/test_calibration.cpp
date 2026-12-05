// MG-273 metric calibration (written before implementation). Reference material is the built-in original synthetic
// set; no corpus, no human ratings, and the protocol's sealed held-out prompts are never read.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/calibration.h"

using namespace mg;
using namespace mg::analysis;

namespace {
const CalibrationProfile& builtIn() {
    static const CalibrationProfile p = calibrateMetrics(syntheticCalibrationSet()).value();
    return p;
}
std::size_t symbolicCount() {
    std::size_t n = 0;
    for (const auto& s : metricRegistry()) if (s.family != "audio") ++n;
    return n;
}
double clamp01(double x) { return std::min(1.0, std::max(0.0, x)); }
TargetDistribution band(double lo, double hi) {
    TargetDistribution t;
    t.metricId = "harmony.dissonance_rate";
    t.sufficient = true;
    t.low = lo;
    t.high = hi;
    return t;
}
const SweepRow* row(const SensitivitySweep& s, const std::string& id) {
    for (const auto& r : s.rows) if (r.metricId == id) return &r;
    return nullptr;
}
}  // namespace

class TestCalibration : public QObject {
    Q_OBJECT
private slots:
    // ---------------- US1 ----------------
    void referenceSetLabelled() {
        auto refs = syntheticCalibrationSet();
        QCOMPARE(refs.size(), std::size_t(36));
        std::set<std::string> ids, styles;
        std::map<std::string, int> cal, held;
        for (const auto& r : refs) {
            QVERIFY2(ids.insert(r.id).second, r.id.c_str());
            styles.insert(r.style);
            (r.split == CalibrationSplit::HeldOut ? held : cal)[r.style]++;
            QVERIFY2(r.provenance.find("synthetic original") != std::string::npos, r.id.c_str());
            QVERIFY2(r.provenance.find("no human ratings") != std::string::npos, r.id.c_str());
            QVERIFY2(!r.composition.tracks.empty(), r.id.c_str());
            // held-out rule fixed before calibration: variant % 4 == 3 (id ends with the variant number)
            int variant = std::stoi(r.id.substr(r.id.rfind('_') + 1));
            QCOMPARE(r.split == CalibrationSplit::HeldOut, variant % 4 == 3);
        }
        QCOMPARE(styles, (std::set<std::string>{"common_practice", "electronic", "pop_rock"}));
        for (const auto& s : styles) { QCOMPARE(cal[s], 9); QCOMPARE(held[s], 3); }
        QCOMPARE(splitName(CalibrationSplit::Calibration), std::string("calibration"));
        QCOMPARE(splitName(CalibrationSplit::HeldOut), std::string("held_out"));
    }
    void targetsForEverySymbolicMetric() {
        const auto& p = builtIn();
        QCOMPARE(p.styles.size(), std::size_t(3));
        QCOMPARE(p.metricIds.size(), symbolicCount());
        QCOMPARE(p.targets.size(), 3 * symbolicCount());
        QCOMPARE(p.calibrationPieces, std::size_t(27));
        QCOMPARE(p.heldOutPieces, std::size_t(9));
        QCOMPARE(p.notCalibrated.size(), metricCount() - symbolicCount());
        for (const auto& id : p.notCalibrated) QCOMPARE(findMetricSpec(id)->family, std::string("audio"));
        for (const auto& style : p.styles)
            for (const auto& id : p.metricIds) QVERIFY2(findTarget(p, style, id), (style + "/" + id).c_str());
        QVERIFY(findTarget(p, "common_practice", "audio.rms_dbfs") == nullptr);
        QVERIFY(findTarget(p, "no_such_style", "harmony.dissonance_rate") == nullptr);
        QVERIFY(p.note.find("synthetic") != std::string::npos);
        int sufficient = 0;
        for (const auto& t : p.targets) sufficient += t.sufficient;
        QVERIFY(sufficient > int(p.targets.size()) / 2);  // most metrics are known on the references
    }
    void quantileDefinition() {
        // Hyndman-Fan definition 7: position (n - 1) p, linear interpolation
        QCOMPARE(quantile7({1, 2, 3, 4}, 0.1), 1.3);
        QCOMPARE(quantile7({1, 2, 3, 4}, 0.5), 2.5);
        QCOMPARE(quantile7({1, 2, 3, 4}, 0.9), 3.7);
        QCOMPARE(quantile7({1, 2, 3, 4}, 0.0), 1.0);
        QCOMPARE(quantile7({1, 2, 3, 4}, 1.0), 4.0);
        QCOMPARE(quantile7({0.25}, 0.9), 0.25);
    }
    void bandAndConfidence() {
        for (const auto& t : builtIn().targets) {
            const std::string k = t.style + "/" + t.metricId;
            QVERIFY2(t.confidence >= 0.0 && t.confidence < 1.0, k.c_str());  // 9 references -> at most 0.3
            QVERIFY2(t.confidence <= 0.3 + 1e-12, k.c_str());
            QCOMPARE(t.total, std::size_t(9));
            QCOMPARE(t.known, t.calibrationValues.size());
            QCOMPARE(t.heldOutKnown, t.heldOutValues.size());
            QCOMPARE(t.sufficient, t.known >= kCalibrationMinKnown);
            if (!t.sufficient) { QVERIFY2(!t.heldOutCoverage, k.c_str()); continue; }
            std::vector<double> v = t.calibrationValues;
            std::sort(v.begin(), v.end());
            QCOMPARE(t.q10, quantile7(v, 0.1));
            QCOMPARE(t.q50, quantile7(v, 0.5));
            QCOMPARE(t.q90, quantile7(v, 0.9));
            QCOMPARE(t.min, v.front());
            QCOMPARE(t.max, v.back());
            QCOMPARE(t.low, clamp01(t.q10 - kCalibrationBandMargin));
            QCOMPARE(t.high, clamp01(t.q90 + kCalibrationBandMargin));
            QVERIFY2(t.high > t.low, k.c_str());  // equal values still give a positive width
        }
    }
    void unknownValuesExcluded() {
        // a reference set where one style's pieces are all empty: every metric is unknown there, never zero
        auto refs = syntheticCalibrationSet();
        for (auto& r : refs) if (r.style == "electronic") r.composition = Composition{};
        auto p = calibrateMetrics(refs);
        QVERIFY(p.ok());
        for (const auto& id : p.value().metricIds) {
            const auto* t = findTarget(p.value(), "electronic", id);
            QVERIFY(t);
            QCOMPARE(t->known, std::size_t(0));
            QVERIFY(!t->sufficient);
            QCOMPARE(t->confidence, 0.0);
            QVERIFY(t->calibrationValues.empty());
        }
    }
    void deterministicReport() {
        auto a = calibrationReportJson(builtIn());
        auto b = calibrationReportJson(calibrateMetrics(syntheticCalibrationSet()).value());
        QCOMPARE(a, b);
        auto j = Json::parse(a);
        QVERIFY(j.ok());
        QCOMPARE(j.value()["schema"].asString(), std::string(kCalibrationSchemaVersion));
        QCOMPARE(j.value()["targets"].size(), builtIn().targets.size());
        QVERIFY(a.find("no human ratings") != std::string::npos);
    }

    // ---------------- US2 ----------------
    void heldOutDoesNotMoveBands() {
        auto refs = syntheticCalibrationSet();
        for (auto& r : refs) if (r.split == CalibrationSplit::HeldOut && r.style == "pop_rock") { r.composition = Composition{}; break; }
        auto p = calibrateMetrics(refs).value();
        const auto& base = builtIn();
        QCOMPARE(p.targets.size(), base.targets.size());
        for (std::size_t i = 0; i < p.targets.size(); ++i) {
            const auto &x = p.targets[i], &y = base.targets[i];
            QCOMPARE(x.metricId, y.metricId);
            QCOMPARE(x.calibrationValues, y.calibrationValues);
            QCOMPARE(x.low, y.low);
            QCOMPARE(x.high, y.high);
            QCOMPARE(x.q50, y.q50);
            QCOMPARE(x.confidence, y.confidence);
        }
        // removing a held-out piece: bands unchanged as well
        auto fewer = syntheticCalibrationSet();
        for (auto it = fewer.begin(); it != fewer.end(); ++it)
            if (it->split == CalibrationSplit::HeldOut) { fewer.erase(it); break; }
        auto q = calibrateMetrics(fewer).value();
        QCOMPARE(q.heldOutPieces, base.heldOutPieces - 1);
        for (std::size_t i = 0; i < q.targets.size(); ++i) {
            QCOMPARE(q.targets[i].low, base.targets[i].low);
            QCOMPARE(q.targets[i].high, base.targets[i].high);
            QCOMPARE(q.targets[i].q50, base.targets[i].q50);
            QCOMPARE(q.targets[i].confidence, base.targets[i].confidence);
        }
    }
    void heldOutCoverageReported() {
        const auto& p = builtIn();
        QVERIFY(p.heldOutCoverage.has_value());
        QVERIFY(*p.heldOutCoverage >= 0.0 && *p.heldOutCoverage <= 1.0);
        std::size_t in = 0, n = 0;
        for (const auto& t : p.targets) {
            if (!t.sufficient) continue;
            std::size_t inside = 0;
            for (double v : t.heldOutValues) inside += (v >= t.low && v <= t.high);
            QCOMPARE(t.heldOutInside, inside);
            if (t.heldOutKnown) QCOMPARE(*t.heldOutCoverage, double(inside) / double(t.heldOutKnown));
            in += inside;
            n += t.heldOutKnown;
        }
        QCOMPARE(*p.heldOutCoverage, double(in) / double(n));
        // stated expectation for these synthetic pieces (measured value recorded in docs/lab/reference/metrics/calibration.md)
        QVERIFY2(*p.heldOutCoverage >= 0.5, std::to_string(*p.heldOutCoverage).c_str());
    }
    void duplicateReferenceRefused() {
        auto refs = syntheticCalibrationSet();
        refs.push_back(refs.front());
        auto r = calibrateMetrics(refs);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("calibration.duplicate_reference"));
        auto both = syntheticCalibrationSet();
        both.push_back(both.front());
        both.back().split = CalibrationSplit::HeldOut;  // same id in both splits
        QCOMPARE(calibrateMetrics(both).error().code, std::string("calibration.duplicate_reference"));
    }
    void emptyReferenceRefused() {
        QCOMPARE(calibrateMetrics({}).error().code, std::string("calibration.empty_reference"));
        auto refs = syntheticCalibrationSet();
        std::vector<CalibrationReference> heldOnly;
        for (auto& r : refs) if (r.style != "electronic" || r.split == CalibrationSplit::HeldOut) heldOnly.push_back(r);
        auto e = calibrateMetrics(heldOnly);
        QVERIFY(!e.ok());
        QCOMPARE(e.error().code, std::string("calibration.empty_reference"));
        QVERIFY(e.error().message.find("electronic") != std::string::npos);
    }

    // ---------------- US3 ----------------
    void fitTwoSided() {
        auto t = band(0.2, 0.4);
        QCOMPARE(*calibratedFitValue(0.3, t), 1.0);
        QCOMPARE(*calibratedFitValue(0.2, t), 1.0);
        QCOMPARE(*calibratedFitValue(0.4, t), 1.0);
        QVERIFY(std::abs(*calibratedFitValue(0.5, t) - 0.5) < 1e-12);  // d 0.1, w 0.2
        QVERIFY(std::abs(*calibratedFitValue(0.1, t) - 0.5) < 1e-12);
        QCOMPARE(*calibratedFitValue(1.0, t), 0.0);
        auto narrow = band(0.5, 0.52);  // width floor 0.1
        QVERIFY(std::abs(*calibratedFitValue(0.57, narrow) - 0.5) < 1e-12);
        MetricValue unknown{"harmony.dissonance_rate", 0, "", 0.3, 0, true, "unknown"};
        QVERIFY(!calibratedFit(unknown, t));
        MetricValue known{"harmony.dissonance_rate", 0.3, "", 0.3, 1, false, ""};
        QCOMPARE(*calibratedFit(known, t), 1.0);
        auto insufficient = t;
        insufficient.sufficient = false;
        QVERIFY(!calibratedFit(known, insufficient));
        QVERIFY(!calibratedFitValue(0.3, insufficient));
    }
    void maximumVectorFitsWorse() {
        const auto& p = builtIn();
        for (const auto& style : p.styles) {
            double atMax = 0, atMedian = 0;
            int n = 0, belowMax = 0;
            for (const auto& t : p.targets) {
                if (t.style != style || !t.sufficient) continue;
                atMax += *calibratedFitValue(1.0, t);
                atMedian += *calibratedFitValue(t.q50, t);
                ++n;
                if (t.high < 1.0) {
                    ++belowMax;
                    QVERIFY2(*calibratedFitValue(1.0, t) < 1.0, t.metricId.c_str());
                    QVERIFY2(*calibratedFitValue(1.0, t) < *calibratedFitValue(t.high, t), t.metricId.c_str());
                }
            }
            QVERIFY(n > 0);
            QVERIFY2(belowMax > n / 2, style.c_str());
            QVERIFY2(atMax / n < atMedian / n, style.c_str());
            QCOMPARE(atMedian / n, 1.0);
        }
    }
    void interpretCalibratedFallsBack() {
        const auto& p = builtIn();
        auto advisoryBefore = styleTargets().size();
        const TargetDistribution* t = nullptr;
        for (const auto& x : p.targets) if (x.style == "pop_rock" && x.sufficient && x.high < 1.0) { t = &x; break; }
        QVERIFY(t);
        MetricValue above{t->metricId, 1.0, "", 1.0, 1.0, false, ""};
        MetricValue inside{t->metricId, t->q50, "", t->q50, 1.0, false, ""};
        QCOMPARE(interpretCalibrated(above, p, "pop_rock"), TargetFit::Above);
        QCOMPARE(interpretCalibrated(inside, p, "pop_rock"), TargetFit::Within);
        // unknown style: MG-261 advisory interpretation, unchanged
        QCOMPARE(interpretCalibrated(above, p, "no_such_style"), interpretMetric(above, "no_such_style"));
        MetricValue unknown{t->metricId, 0, "", 0, 0, true, "unknown"};
        QCOMPARE(interpretCalibrated(unknown, p, "pop_rock"), TargetFit::Unknown);
        QCOMPARE(styleTargets().size(), advisoryBefore);
    }

    // ---------------- US4 ----------------
    void transposeSweep() {
        auto base = syntheticCalibrationSet().front().composition;
        auto s = sensitivitySweep(base, Perturbation::Transpose, 5);
        QVERIFY(s.ok());
        QCOMPARE(s.value().steps, 5);
        QCOMPARE(s.value().rows.size(), symbolicCount());
        for (const auto& r : s.value().rows) QCOMPARE(r.values.size(), std::size_t(6));
        for (const char* id : {"pitch.class_entropy_weighted", "interval.mean_abs", "melody.stepwise_ratio", "pitch.unique_count"}) {
            const auto* r = row(s.value(), id);
            QVERIFY2(r, id);
            QCOMPARE(r->classification, std::string("invariant"));
            QCOMPARE(r->maxAbsChange, 0.0);
        }
        QVERIFY(row(s.value(), "harmony.scale_alignment")->classification == "sensitive");  // the key is not transposed
        QCOMPARE(perturbationName(Perturbation::Transpose), std::string("transpose"));
    }
    void velocitySweep() {
        auto base = syntheticCalibrationSet().front().composition;
        auto s = sensitivitySweep(base, Perturbation::Velocity, 4).value();
        for (const char* id : {"pitch.range_semitones", "pitch.class_entropy_weighted", "interval.mean_abs"})
            QCOMPARE(row(s, id)->classification, std::string("invariant"));
        int sensitive = 0;
        for (const auto& r : s.rows)
            if ((r.metricId.rfind("expression.", 0) == 0 || r.metricId.rfind("expressive.", 0) == 0) && r.classification == "sensitive") ++sensitive;
        QVERIFY(sensitive >= 1);
    }
    void thinSweep() {
        auto base = syntheticCalibrationSet()[12].composition;  // pop_rock variant 0
        auto s = sensitivitySweep(base, Perturbation::Thin, 3).value();
        int sensitive = 0;
        for (const auto& r : s.rows) sensitive += r.classification == "sensitive";
        QVERIFY(sensitive >= 5);
        auto tempo = sensitivitySweep(base, Perturbation::Tempo, 2).value();
        QCOMPARE(row(tempo, "pitch.range_semitones")->classification, std::string("invariant"));
    }
    void sweepBadOptions() {
        auto base = syntheticCalibrationSet().front().composition;
        QCOMPARE(sensitivitySweep(base, Perturbation::Thin, 0).error().code, std::string("calibration.bad_options"));
        QCOMPARE(sensitivitySweep(base, Perturbation::Thin, 13).error().code, std::string("calibration.bad_options"));
        QVERIFY(sensitivitySweep(base, Perturbation::Thin, 12).ok());
    }
    void sweepDoesNotMutate() {
        auto base = syntheticCalibrationSet().front().composition;
        auto before = toJson(base).dump();
        for (auto k : {Perturbation::Transpose, Perturbation::Tempo, Perturbation::Velocity, Perturbation::Thin}) QVERIFY(sensitivitySweep(base, k, 3).ok());
        QCOMPARE(toJson(base).dump(), before);
    }
    void symbolicMetricsMatchRegistry() {
        auto c = syntheticCalibrationSet()[5].composition;
        auto sym = computeSymbolicMetrics(c);
        auto all = computeAllMetrics(c);
        QCOMPARE(sym.size(), symbolicCount());
        std::size_t j = 0;
        for (const auto& v : all) {
            if (findMetricSpec(v.id)->family == "audio") continue;
            QCOMPARE(sym[j].id, v.id);
            QCOMPARE(sym[j].value, v.value);
            QCOMPARE(sym[j].unknown, v.unknown);
            QCOMPARE(sym[j].confidence, v.confidence);
            ++j;
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_calibration, TestCalibration)
#include "test_calibration.moc"
