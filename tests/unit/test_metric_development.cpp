// MG-267 development metrics: known transforms of an opening motif, developed vs shuffled controls, returns,
// novelty, balance and unknowns (worked values in comments). Written before the implementation.
// Melodies are built from cells of four intervals with explicit inter-onset intervals (ticks, PPQ 480).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <utility>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
const MetricValue* get(const std::vector<MetricValue>& v, const std::string& id) {
    for (auto& m : v) if (m.id == id) return &m;
    return nullptr;
}
double raw(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && !m->unknown ? m->raw : -1.0; }
bool unknown(const std::vector<MetricValue>& v, const char* id) { auto* m = get(v, id); return m && m->unknown; }
bool near(double a, double b, double eps = 1e-12) { return std::abs(a - b) < eps; }
const char* kIds[] = {"development.motif_edit_distance", "development.transformation_diversity", "development.thematic_return_timing",
                      "development.novelty_ratio", "development.repetition_balance"};

struct Cell { std::vector<int> iv; std::vector<Tick> ioi; };
const std::vector<int> M = {2, 2, -4, 7};
Cell cell(std::vector<int> iv, Tick ioi = 240) { return {std::move(iv), std::vector<Tick>(4, ioi)}; }

// Lead melody starting at C4 on tick 0; each cell appends four notes; legato, last note a quarter.
Composition melody(const std::vector<Cell>& cells, const std::vector<int>& perm = {}) {
    std::vector<std::pair<Tick, int>> notes = {{0, 60}};
    Tick t = 0;
    int p = 60;
    for (const auto& c : cells)
        for (int k = 0; k < 4; ++k) {
            t += c.ioi[std::size_t(k)];
            p += c.iv[std::size_t(k)];
            notes.push_back({t, p});
        }
    if (!perm.empty()) {  // keep onsets, take pitches in permuted order
        auto orig = notes;
        for (std::size_t i = 0; i < notes.size(); ++i) notes[i].second = orig[std::size_t(perm[i])].second;
    }
    Composition comp;
    comp.key = {0, "major"};
    comp.timeMap.setTempo(0, 120);
    Track tr = fxTrack(comp, TrackRole::Lead, 0);
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const Tick dur = i + 1 < notes.size() ? notes[i + 1].first - notes[i].first : 480;
        fxNote(comp, tr, notes[i].first, dur, notes[i].second);
    }
    comp.tracks.push_back(tr);
    return comp;
}
// Motif, repeat, inversion, retrograde, retrograde inversion, augmentation, diminution, variation, other.
std::vector<Cell> developed() {
    return {cell(M), cell(M), cell({-2, -2, 4, -7}), cell({-7, 4, -2, -2}), cell({7, -4, 2, 2}), cell(M, 480), cell(M, 120), cell({2, 2, -4, 5}), cell({1, 1, 1, 1})};
}
const std::vector<int> kPerm = {0, 13, 27, 5, 31, 19, 2, 36, 8, 22, 15, 33, 1, 29, 11, 24, 6, 35, 17, 3, 26, 10, 32, 20, 7, 14, 30, 4, 23, 12, 34, 18, 9, 28, 16, 25, 21};
}  // namespace

class TestMetricDevelopment : public QObject {
    Q_OBJECT
private slots:
    void registered() {
        for (const char* id : kIds) {
            auto* s = findMetricSpec(id);
            QVERIFY2(s, id);
            QCOMPARE(s->family, std::string("development"));
            QCOMPARE(int(s->category), int(MetricCategory::Melody));
            QVERIFY2(s->direction.find("better") == std::string::npos, id);
        }
        for (const char* id : {kIds[0], kIds[1], kIds[2], kIds[3]}) QCOMPARE(int(findMetricSpec(id)->kind), int(MetricKind::Descriptor));
        QCOMPARE(int(findMetricSpec(kIds[4])->kind), int(MetricKind::Conformance));
        QCOMPARE(std::count_if(metricRegistry().begin(), metricRegistry().end(), [](const MetricSpec& s) { return s.family == "development"; }), std::ptrdiff_t(5));
        QVERIFY(metricCount() >= kBaselineMetricCount + 58);
        auto ext = computeExtendedMetrics(melody(developed()));
        auto d = computeDevelopmentDescriptors(melody(developed()));
        QCOMPARE(d.size(), std::size_t(5));
        for (std::size_t i = 0; i < d.size(); ++i) {
            QCOMPARE(d[i].id, std::string(kIds[i]));
            QCOMPARE(get(ext, kIds[i])->raw, d[i].raw);
        }
    }
    void knownTransforms() {
        const std::vector<std::pair<Cell, std::string>> cases = {
            {cell(M), "repeat"}, {cell(M, 480), "augmentation"}, {cell(M, 120), "diminution"}, {cell({-2, -2, 4, -7}), "inversion"},
            {cell({-7, 4, -2, -2}), "retrograde"}, {cell({7, -4, 2, 2}), "retrograde_inversion"}, {cell({2, 2, -4, 5}), "variation"},
        };
        for (std::size_t i = 0; i < cases.size(); ++i) {
            auto cls = developmentCellClasses(melody({cell(M), cases[i].first}));
            QCOMPARE(cls.size(), std::size_t(1));
            QCOMPARE(cls[0], cases[i].second);
        }
        // same intervals with an irregular rhythm -> variation; one substituted interval -> variation; two -> other
        QCOMPARE(developmentCellClasses(melody({cell(M), Cell{M, {240, 480, 240, 240}}}))[0], std::string("variation"));
        QCOMPARE(developmentCellClasses(melody({cell(M), cell({2, 2, -3, 7})}))[0], std::string("variation"));
        QCOMPARE(developmentCellClasses(melody({cell(M), cell({2, 3, -3, 7})}))[0], std::string("other"));
        QCOMPARE(developmentCellClasses(melody({cell(M), cell({1, 1, 1, 1})}))[0], std::string("other"));
        // transposition never matters: the same melody a fifth higher gives the same classes
        auto up = melody(developed());
        for (auto& n : up.tracks[0].notes) n.pitch += 7;
        QCOMPARE(developmentCellClasses(up), developmentCellClasses(melody(developed())));
    }
    void developedVsShuffled() {
        // edit distances 0 4 4 4 0 0 1 4 -> 17/8 = 2.125; seven classes
        auto cls = developmentCellClasses(melody(developed()));
        const std::vector<std::string> expect = {"repeat", "inversion", "retrograde", "retrograde_inversion", "augmentation", "diminution", "variation", "other"};
        QCOMPARE(cls, expect);
        auto d = computeExtendedMetrics(melody(developed()));
        QVERIFY(near(raw(d, "development.motif_edit_distance"), 2.125));
        QVERIFY(near(get(d, "development.motif_edit_distance")->value, 2.125 / 4));
        QCOMPARE(raw(d, "development.transformation_diversity"), 7.0);
        QCOMPARE(get(d, "development.transformation_diversity")->value, 1.0);
        // shuffled control: same onsets and pitches, pitch order permuted -> 31/8 edits, no related cell
        auto s = computeExtendedMetrics(melody(developed(), kPerm));
        QVERIFY(near(raw(s, "development.motif_edit_distance"), 3.875));
        QCOMPARE(raw(s, "development.transformation_diversity"), 0.0);
    }
    void returnNoveltyBalance() {
        // motif at 0, 960, 4800, 6720 ticks -> gaps 2, 8, 4 quarter notes -> 14/3; 23 of 32 later windows new; r = 7/8 -> 0.4375
        auto dev = melody(developed());
        const std::vector<Tick> ret = {0, 960, 4800, 6720};
        QCOMPARE(motifReturnTicks(dev), ret);
        auto d = computeExtendedMetrics(dev);
        QVERIFY(near(raw(d, "development.thematic_return_timing"), 14.0 / 3));
        QVERIFY(near(get(d, "development.thematic_return_timing")->value, 14.0 / 3 / 64));
        QVERIFY(near(raw(d, "development.novelty_ratio"), 23.0 / 32));
        QVERIFY(near(raw(d, "development.repetition_balance"), 0.4375));
        auto s = computeExtendedMetrics(melody(developed(), kPerm));
        QVERIFY(unknown(s, "development.thematic_return_timing"));
        QCOMPARE(raw(s, "development.novelty_ratio"), 1.0);
        QCOMPARE(raw(s, "development.repetition_balance"), 0.0);
    }
    void repeatOnly() {
        // M four times: windows 1..12 new only for the three rotations -> 3/12; all related -> balance 0; returns every 2 quarters
        auto m = computeExtendedMetrics(melody({cell(M), cell(M), cell(M), cell(M)}));
        QVERIFY(near(raw(m, "development.novelty_ratio"), 0.25));
        QCOMPARE(raw(m, "development.repetition_balance"), 0.0);
        QCOMPARE(raw(m, "development.transformation_diversity"), 1.0);
        QCOMPARE(raw(m, "development.motif_edit_distance"), 0.0);
        QVERIFY(near(raw(m, "development.thematic_return_timing"), 2.0));
    }
    void unknownHandling() {
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxEmpty()), id), id);
        // motif only (four intervals): no later cell, no later window, a single occurrence
        auto one = computeExtendedMetrics(melody({cell(M)}));
        for (const char* id : kIds) QVERIFY2(unknown(one, id), id);
        QVERIFY(developmentCellClasses(melody({cell(M)})).empty());
        // a trailing partial cell is ignored: motif + 3 intervals still has no later cell, but 7 intervals give 3 later windows
        auto partial = melody({cell(M), cell({1, 1, 1, 1})});
        partial.tracks[0].notes.pop_back();
        auto p = computeExtendedMetrics(partial);
        QVERIFY(unknown(p, "development.motif_edit_distance"));
        QVERIFY(!unknown(p, "development.novelty_ratio"));
        // drums only: no melody line
        for (const char* id : kIds) QVERIFY2(unknown(computeExtendedMetrics(fxDrumsOnly()), id), id);
        QVERIFY(get(one, "development.thematic_return_timing")->explanation.rfind("unknown:", 0) == 0);
    }
    void palindromicPriority() {
        // motif +2 -2 -2 +2: retrograde (-reverse) = -2 +2 +2 -2 = inversion; priority reports inversion
        auto cls = developmentCellClasses(melody({cell({2, -2, -2, 2}), cell({-2, 2, 2, -2})}));
        QCOMPARE(cls.size(), std::size_t(1));
        QCOMPARE(cls[0], std::string("inversion"));
    }
    void distinctFromBaseline() {
        // motif then its inversion: no recurring four-interval figure (baseline motif recurrence 0), but a related cell
        auto inv = computeAllMetrics(melody({cell(M), cell({-2, -2, 4, -7})}));
        QVERIFY(!unknown(inv, "melody.motif_recurrence"));
        QCOMPARE(get(inv, "melody.motif_recurrence")->value, 0.0);
        QCOMPARE(raw(inv, "development.transformation_diversity"), 1.0);
        QCOMPARE(raw(inv, "development.repetition_balance"), 0.0);
        // developed fixture: the baseline counts recurring exact 4-grams (not all), diversity sees all seven classes
        auto dev = computeAllMetrics(melody(developed()));
        QVERIFY(!unknown(dev, "melody.motif_recurrence"));
        QVERIFY(get(dev, "melody.motif_recurrence")->value < 1.0);
        QCOMPARE(get(dev, "development.transformation_diversity")->value, 1.0);
        // augmentation is invisible to exact interval-gram recurrence timing but recognised here
        QCOMPARE(developmentCellClasses(melody({cell(M), cell(M, 480)}))[0], std::string("augmentation"));
    }
};

MG_QTEST_GUILESS_MAIN(test_metric_development, TestMetricDevelopment)
#include "test_metric_development.moc"
