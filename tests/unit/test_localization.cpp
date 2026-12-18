// MG-272 metric localization: a planted dissonant cluster in bar 5 of an otherwise consonant piece is found by bar
// and track slices without mutating the composition or any song-level value; suggestions, confidence, unknown
// slices and error paths. Written before the implementation. 4/4, 120 BPM, PPQ 480.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/localization.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
constexpr Tick kBar = 1920;
const char* kDiss = "harmony.dissonance_rate";
struct Planted {
    Composition c;
    std::vector<StableId> cluster;
};
// 8 bars I-IV-V-I: Lead arpeggiates chord tones an octave up (quarters), Piano holds the triad; a separate
// "Keys" track plays the cluster C# D F# G# in bar 5 only.
Planted planted(bool withCluster = true) {
    Planted p;
    p.c = fxBase(8);
    Composition& c = p.c;
    Track lead = fxTrack(c, TrackRole::Lead, 0), piano = fxTrack(c, TrackRole::Piano, 1), keys = fxTrack(c, TrackRole::Other, 2);
    for (int b = 0; b < 8; ++b) {
        const auto& ch = c.chords[static_cast<std::size_t>(b)];
        std::vector<int> triad;
        for (int pcx : ch.pitchClasses) triad.push_back(60 + theory::pc(pcx - 60));
        std::sort(triad.begin(), triad.end());
        for (int x : triad) fxNote(c, piano, Tick(b) * kBar, 1800, x, 70);
        for (int q = 0; q < 4; ++q) fxNote(c, lead, Tick(b) * kBar + q * 480, 440, triad[static_cast<std::size_t>(q % 3)] + 12, 90);
    }
    if (withCluster)
        for (int x : {61, 62, 66, 68}) { fxNote(c, keys, 5 * kBar, 1800, x, 80); p.cluster.push_back(keys.notes.back().id); }
    c.tracks = {lead, piano, keys};
    return p;
}
const MetricSlice& sliceOf(const MetricLocalization& l, std::size_t flaggedRank) { return l.slices[l.flagged[flaggedRank].slice]; }
bool containsAll(const std::vector<StableId>& hay, const std::vector<StableId>& needles) {
    return std::all_of(needles.begin(), needles.end(), [&](StableId id) { return std::find(hay.begin(), hay.end(), id) != hay.end(); });
}
const MetricValue* registryValue(const std::vector<MetricValue>& all, const std::string& id) {
    for (const auto& m : all) if (m.id == id) return &m;
    return nullptr;
}
}  // namespace

class TestLocalization : public QObject {
    Q_OBJECT
private slots:
    // US1: the planted cluster is the top-ranked bar slice and its notes include every planted note.
    void plantedDefectBar() {
        auto p = planted();
        auto r = localizeMetric(p.c, kDiss, LocalizationOptions{{SliceKind::Bar}, 0.15});
        QVERIFY(r.ok());
        const auto& l = r.value();
        QCOMPARE(l.slices.size(), std::size_t(8));
        QVERIFY(!l.flagged.empty());
        const auto& top = sliceOf(l, 0);
        QCOMPARE(int(top.kind), int(SliceKind::Bar));
        QCOMPARE(top.index, 5);
        QCOMPARE(top.label, std::string("bar 5"));
        QCOMPARE(top.startBar, 5);
        QCOMPARE(top.endBar, 6);
        QCOMPARE(top.startTick, 5 * kBar);
        QCOMPARE(top.endTick, 6 * kBar);
        QVERIFY(containsAll(top.noteIds, p.cluster));
        QCOMPARE(l.flagged.size(), std::size_t(1));  // only bar 5 deviates
        QVERIFY(l.typicalBar.has_value());
        QCOMPARE(*l.typicalBar, 0.0);
        QVERIFY(top.deviation > 0.15);
    }
    void plantedDefectTrack() {
        auto p = planted();
        auto l = localizeMetric(p.c, kDiss, LocalizationOptions{{SliceKind::Track}, 0.15}).value();
        QCOMPARE(l.slices.size(), std::size_t(3));
        QVERIFY(!l.flagged.empty());
        const auto& top = sliceOf(l, 0);
        QCOMPARE(top.track, 2);
        QCOMPARE(top.index, 2);
        QVERIFY(top.noteIds == p.cluster);
        QVERIFY(std::abs(top.value - 0.5) < 1e-12);  // 3 dissonant of 6 pairs
    }
    // US1: no global mutation; the song-level value is the registry value.
    void noGlobalMutation() {
        auto p = planted();
        const std::string before = toJson(p.c).dump(-1);
        const auto allBefore = computeAllMetrics(p.c);
        auto l = localizeMetric(p.c, kDiss).value();
        QCOMPARE(toJson(p.c).dump(-1), before);
        const auto allAfter = computeAllMetrics(p.c);
        QCOMPARE(allAfter.size(), allBefore.size());
        for (std::size_t i = 0; i < allBefore.size(); ++i) {
            QCOMPARE(allAfter[i].raw, allBefore[i].raw);
            QCOMPARE(allAfter[i].unknown, allBefore[i].unknown);
        }
        const auto* g = registryValue(allBefore, kDiss);
        QCOMPARE(l.global.value, g->value);
        QCOMPARE(l.global.confidence, g->confidence);
        QVERIFY(l.note.find("nothing was changed") != std::string::npos);
    }
    void phraseSlices() {
        Composition c = fxBase(8);
        Track lead = fxTrack(c, TrackRole::Lead, 0);
        std::vector<std::vector<StableId>> ids(3);
        for (int ph = 0; ph < 3; ++ph)
            for (int k = 0; k < 4; ++k) { fxNote(c, lead, Tick(ph) * 2 * kBar + k * 480, 400, 60 + 2 * k + ph); ids[static_cast<std::size_t>(ph)].push_back(lead.notes.back().id); }
        c.tracks = {lead};
        auto l = localizeMetric(c, "pitch.range_semitones", LocalizationOptions{{SliceKind::Phrase}, 0.15}).value();
        QCOMPARE(l.slices.size(), std::size_t(3));
        for (std::size_t i = 0; i < 3; ++i) {
            QCOMPARE(l.slices[i].index, int(i));
            QVERIFY(l.slices[i].noteIds == ids[i]);
            QCOMPARE(l.slices[i].startTick, Tick(i) * 2 * kBar);
            QCOMPARE(l.slices[i].raw, 6.0);
            QVERIFY(!l.slices[i].unknown);
        }
        QVERIFY(l.flagged.empty());
    }
    // every symbolic registry id: the localization's song-level value equals the registry's
    void familyDispatchMatchesRegistry() {
        for (const auto& [name, c] : metricReferenceFixtures()) {
            if (name == "reference_trance") continue;  // keep the suite fast; covered by the oracle and core.metric_baseline
            auto all = computeAllMetrics(c);
            // MG-3527 option a: localization reads the baseline metrics as v1 did (computeMetricsLegacyV1)
            const auto legacy = computeMetricsLegacyV1(c);
            for (auto& v : all)
                for (const auto& m : legacy)
                    if (m.id == v.id) { v.unknown = m.unknown; v.explanation = m.explanation; }
            for (const auto& s : metricRegistry()) {
                if (s.family == "audio") continue;
                auto l = localizeMetric(c, s.id, LocalizationOptions{{SliceKind::Track}, 0.15});
                QVERIFY2(l.ok(), s.id.c_str());
                const auto* g = registryValue(all, s.id);
                QVERIFY2(g, s.id.c_str());
                QVERIFY2(l.value().global.unknown == g->unknown, (name + " " + s.id).c_str());
                QVERIFY2(l.value().global.raw == g->raw && l.value().global.value == g->value, (name + " " + s.id).c_str());
            }
        }
    }
    // US2
    void suggestionText() {
        auto p = planted();
        auto l = localizeMetric(p.c, kDiss).value();
        QVERIFY(!l.flagged.empty());
        auto bar = std::find_if(l.flagged.begin(), l.flagged.end(), [&](const FlaggedSlice& f) { return l.slices[f.slice].kind == SliceKind::Bar; });
        QVERIFY(bar != l.flagged.end());
        const auto& s = bar->suggestion;
        QVERIFY2(s.find("bar 5") != std::string::npos, s.c_str());
        QVERIFY(s.find(kDiss) != std::string::npos);
        QVERIFY(s.find(findMetricSpec(kDiss)->direction) != std::string::npos);
        QVERIFY(s.find(std::to_string(p.cluster.front())) != std::string::npos);
        QVERIFY(s.find("Advisory only; nothing was changed.") != std::string::npos);
        // bar 5 outranks the Keys track slice only if its deviation is larger; both are flagged
        int kinds = 0;
        for (const auto& f : l.flagged) if (l.slices[f.slice].kind == SliceKind::Bar || l.slices[f.slice].kind == SliceKind::Track) ++kinds;
        QVERIFY(kinds >= 2);
        for (std::size_t i = 1; i < l.flagged.size(); ++i)
            QVERIFY(std::abs(l.slices[l.flagged[i - 1].slice].deviation) >= std::abs(l.slices[l.flagged[i].slice].deviation));
    }
    void flaggedConfidence() {
        auto p = planted();
        auto l = localizeMetric(p.c, kDiss).value();
        for (const auto& f : l.flagged) {
            const auto& s = l.slices[f.slice];
            QVERIFY(std::abs(f.confidence - s.confidence * std::min(1.0, std::abs(s.deviation) / 0.3)) < 1e-12);
        }
    }
    void uniformPieceNotFlagged() {
        auto p = planted(false);
        auto l = localizeMetric(p.c, kDiss).value();
        QVERIFY(l.flagged.empty());
        for (const auto& s : l.slices) if (!s.unknown) QCOMPARE(s.deviation, 0.0);
    }
    void unknownSlicesExcluded() {
        auto p = planted();
        auto l = localizeMetric(p.c, "melody.range_usage", LocalizationOptions{{SliceKind::Bar}, 0.15}).value();
        QCOMPARE(l.slices.size(), std::size_t(8));
        for (const auto& s : l.slices) {
            QVERIFY(s.unknown);  // four melody notes per bar: below the five-note minimum
            QVERIFY(s.explanation.rfind("unknown", 0) == 0);
            QCOMPARE(s.deviation, 0.0);
        }
        QVERIFY(!l.typicalBar.has_value());
        QVERIFY(l.flagged.empty());
        QVERIFY(!l.global.unknown);  // the whole melody has 32 notes
    }
    // Convergence T013: empty bars inside the piece, and ranking ties (|deviation| equal -> bar before track, then index).
    void emptyBarsAndTieBreak() {
        Composition c = fxBase(4);
        Track a = fxTrack(c, TrackRole::Lead, 0), b = fxTrack(c, TrackRole::Piano, 1);
        fxNote(c, a, 0, 400, 60);
        fxNote(c, a, 480, 400, 72);       // bar 0: range 12
        fxNote(c, b, 3 * kBar, 400, 60);
        fxNote(c, b, 3 * kBar + 480, 400, 61);  // bar 3: range 1
        c.tracks = {a, b};
        auto l = localizeMetric(c, "pitch.range_semitones", LocalizationOptions{{SliceKind::Bar, SliceKind::Track}, 0.05}).value();
        QCOMPARE(l.slices.size(), std::size_t(6));  // bars 0-3 and two tracks
        for (int bar : {1, 2}) {
            QVERIFY(l.slices[static_cast<std::size_t>(bar)].unknown);
            QVERIFY(l.slices[static_cast<std::size_t>(bar)].noteIds.empty());
        }
        QCOMPARE(l.flagged.size(), std::size_t(4));
        const std::pair<SliceKind, int> order[] = {{SliceKind::Bar, 0}, {SliceKind::Bar, 3}, {SliceKind::Track, 0}, {SliceKind::Track, 1}};
        for (std::size_t i = 0; i < 4; ++i) {
            QCOMPARE(int(l.slices[l.flagged[i].slice].kind), int(order[i].first));
            QCOMPARE(l.slices[l.flagged[i].slice].index, order[i].second);
        }
    }
    // US3
    void unknownMetric() {
        auto r = localizeMetric(planted().c, "no.such.metric");
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("localization.unknown_metric"));
    }
    void audioRefused() {
        auto r = localizeMetric(planted().c, "audio.rms_dbfs");
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("localization.unsupported_family"));
    }
    void badOptions() {
        auto c = planted().c;
        QCOMPARE(localizeMetric(c, kDiss, LocalizationOptions{{SliceKind::Bar}, 0.0}).error().code, std::string("localization.bad_options"));
        QCOMPARE(localizeMetric(c, kDiss, LocalizationOptions{{}, 0.15}).error().code, std::string("localization.bad_options"));
    }
    void emptyComposition() {
        auto r = localizeMetric(fxEmpty(), kDiss);
        QVERIFY(r.ok());
        QVERIFY(r.value().slices.empty());
        QVERIFY(r.value().global.unknown);
        QVERIFY(r.value().flagged.empty());
    }
};

MG_QTEST_GUILESS_MAIN(test_localization, TestLocalization)
#include "test_localization.moc"
