// MG-270 originality and diversity: original synthetic overlap fixtures (melodies written for this test, interval
// vocabularies chosen so the expected overlaps can be counted by hand), batch statistics, provenance and unknowns.
// Written before the implementation. 4/4, PPQ 480, quarter notes unless stated.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/diversity.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
// Interval vocabularies: M uses |iv| 1..4, U 5..7, V 8..10, Z 11..12, so units of different melodies never coincide.
const std::vector<int> kM = {2, 2, 1, 2, -1, -2, 3, -1, 2, -3, 1, 1, -2, 4, -1, -2, 2, -4, 1, 3, -2, -1, 2};
const std::vector<int> kU = {5, -7, 6, -5, 7, -6, 5, 5, -7, -7, 6, 6, -5, -6, 7, 5, -6, -7, 5, 6, -5, 7, -6};
const std::vector<int> kV = {8, -9, 10, -8, 9, -10, 8, 8, -9, -9, 10, 10, -8, -10, 9, 8, -10, -9, 8, 10, -8, 9, -10};
const std::vector<int> kZ = {11, -12, 11, -11, 12, -11, -12, 12, 11, -11, -11, 12, -12, 11, 12, -11, -12, 11, -12, -11, 12, 11, -12};

Composition line(const std::vector<int>& iv, int start = 60, Tick step = 480, int bpm = 120, TrackRole role = TrackRole::Lead) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, bpm);
    Track t = fxTrack(c, role, role == TrackRole::Drums ? 9 : 0);
    int p = start;
    fxNote(c, t, 0, step - step / 8, p);
    for (std::size_t i = 0; i < iv.size(); ++i) {
        p += iv[i];
        fxNote(c, t, Tick(i + 1) * step, step - step / 8, p);
    }
    c.tracks.push_back(t);
    return c;
}
std::vector<int> half() {  // first 12 notes of M (11 intervals), a joining leap, then Z material
    std::vector<int> h(kM.begin(), kM.begin() + 11);
    h.push_back(11);
    h.insert(h.end(), kZ.begin(), kZ.begin() + 11);
    return h;
}
bool hasDisclaimer(const std::string& s) { return s.find("not a legal determination") != std::string::npos && s == kSimilarityDisclaimer; }
}  // namespace

class TestDiversity : public QObject {
    Q_OBJECT
private slots:
    void fixturePreconditions() {
        QCOMPARE(invariantFingerprint(line(kM)).units.size(), std::size_t(19));  // 22 steps, 19 distinct units
        QCOMPARE(invariantFingerprint(line(half())).units.size(), std::size_t(19));
        QCOMPARE(invariantFingerprint(line(kZ)).units.size(), std::size_t(19));
    }
    void transpositionInvariant() {
        auto a = invariantFingerprint(line(kM)), b = invariantFingerprint(line(kM, 65));
        auto r = compareFingerprints(a, b);
        QVERIFY(r.known);
        QCOMPARE(r.similarity, 1.0);
        QCOMPARE(r.distance, 0.0);
        QCOMPARE(r.matches.size(), std::size_t(19));
    }
    void tempoInvariant() {
        auto a = invariantFingerprint(line(kM));
        QCOMPARE(compareFingerprints(a, invariantFingerprint(line(kM, 60, 960))).similarity, 1.0);  // every tick doubled
        QCOMPARE(compareFingerprints(a, invariantFingerprint(line(kM, 60, 480, 90))).similarity, 1.0);  // another tempo
        auto changing = line(kM);
        changing.timeMap.setTempo(4 * 480, 140);
        QCOMPARE(compareFingerprints(a, invariantFingerprint(changing)).similarity, 1.0);
        // a rhythm change is not invariant: dotted rhythm on M differs
        auto dotted = line(kM);
        for (std::size_t i = 0; i < dotted.tracks[0].notes.size(); ++i) dotted.tracks[0].notes[i].start = Tick(i) * 480 + (i % 2 ? 240 : 0);
        QVERIFY(compareFingerprints(a, invariantFingerprint(dotted)).similarity < 0.5);
    }
    void halfOverlap() {
        auto r = compareFingerprints(invariantFingerprint(line(kM)), invariantFingerprint(line(half())));
        QVERIFY(r.known);
        QVERIFY(std::abs(r.similarity - 7.0 / 31.0) < 1e-15);
        QVERIFY(std::abs(r.containmentAinB - 7.0 / 19.0) < 1e-15);
        QVERIFY(std::abs(r.containmentBinA - 7.0 / 19.0) < 1e-15);
        QCOMPARE(r.matches.size(), std::size_t(7));
    }
    void unrelated() {
        auto r = compareFingerprints(invariantFingerprint(line(kM)), invariantFingerprint(line(kU)));
        QVERIFY(r.known);
        QCOMPARE(r.similarity, 0.0);
        QCOMPARE(r.distance, 1.0);
        QVERIFY(r.matches.empty());
    }
    void matchLocations() {
        auto h = line(half());
        auto r = compareFingerprints(invariantFingerprint(line(kM)), invariantFingerprint(h));
        const Tick endOfNote11 = h.tracks[0].notes[11].end();
        for (const auto& m : r.matches) {
            QCOMPARE(m.inA.size(), std::size_t(1));
            QCOMPARE(m.inB.size(), std::size_t(1));
            QVERIFY(m.inB[0].end <= endOfNote11);
            QCOMPARE(m.inB[0].noteIds.size(), std::size_t(6));
            QCOMPARE(m.inA[0].start, m.inB[0].start);  // same positions: the half starts like M
            QCOMPARE(m.inB[0].track, 0);
        }
        // first match covers notes 0..5
        QCOMPARE(r.matches.empty() ? Tick(-1) : std::min_element(r.matches.begin(), r.matches.end(), [](auto& x, auto& y) { return x.inB[0].start < y.inB[0].start; })->inB[0].start, Tick(0));
    }
    void disclaimer() {
        auto r = compareFingerprints(invariantFingerprint(line(kM)), invariantFingerprint(line(kU)));
        QVERIFY(hasDisclaimer(r.disclaimer));
        auto b = analyzeBatchDiversity({{"m", line(kM)}, {"u", line(kU)}}, {});
        QVERIFY(b.ok());
        QVERIFY(hasDisclaimer(b.value().disclaimer));
        auto u = compareFingerprints(InvariantFingerprint{}, invariantFingerprint(line(kU)));
        QVERIFY(hasDisclaimer(u.disclaimer));
    }
    // US2: two transposed copies of the first item -> duplicate rate 2/5, copies at distance 0.
    void batchDuplicates() {
        auto r = analyzeBatchDiversity({{"m", line(kM)}, {"u", line(kU)}, {"m+5", line(kM, 65)}, {"v", line(kV)}, {"m-3", line(kM, 57)}}, {});
        QVERIFY(r.ok());
        const auto& rep = r.value();
        QVERIFY(rep.duplicateRateKnown);
        QCOMPARE(rep.duplicateRate, 2.0 / 5.0);
        QCOMPARE(rep.items[2].duplicateOf, 0);
        QCOMPARE(rep.items[4].duplicateOf, 0);
        QCOMPARE(rep.items[0].duplicateOf, -1);
        QCOMPARE(rep.items[1].duplicateOf, -1);
        QCOMPARE(rep.items[2].nearestDistance, 0.0);
        QCOMPARE(rep.items[4].nearestDistance, 0.0);
        QCOMPARE(rep.items[0].nearestDistance, 0.0);
        QCOMPARE(rep.items[1].nearestDistance, 1.0);
        QCOMPARE(rep.items[3].nearestDistance, 1.0);
        QVERIFY(rep.nearestKnown);
        QVERIFY(std::abs(rep.meanNearestDistance - 0.4) < 1e-15);
        QCOMPARE(rep.minNearestDistance, 0.0);
        QCOMPARE(rep.similarity[0][2], 1.0);
        QCOMPARE(rep.similarity[1][3], 0.0);
    }
    void nearestNeighbors() {
        auto r = analyzeBatchDiversity({{"m", line(kM)}, {"u", line(kU)}, {"v", line(kV)}, {"h", line(half())}}, {});
        QVERIFY(r.ok());
        const auto& rep = r.value();
        QCOMPARE(rep.duplicateRate, 0.0);
        QVERIFY(std::abs(rep.items[0].nearestDistance - 24.0 / 31.0) < 1e-15);
        QCOMPARE(rep.items[0].nearest, 3);
        QVERIFY(std::abs(rep.items[3].nearestDistance - 24.0 / 31.0) < 1e-15);
        QCOMPARE(rep.items[1].nearestDistance, 1.0);
        QCOMPARE(rep.items[2].nearestDistance, 1.0);
        QVERIFY(std::abs(rep.meanNearestDistance - (2 * 24.0 / 31.0 + 2.0) / 4.0) < 1e-15);
    }
    // References U, V, M; the batch reproduces M transposed plus unrelated Z material: coverage 1/3.
    void coverage() {
        std::vector<ReferencePiece> refs = {{"u", "original", line(kU)}, {"v", "project:fixture:v", line(kV)}, {"m", "project:output:42", line(kM)}};
        auto r = analyzeBatchDiversity({{"m+5", line(kM, 65)}, {"z", line(kZ)}}, refs);
        QVERIFY(r.ok());
        const auto& rep = r.value();
        QVERIFY(rep.coverageKnown);
        QCOMPARE(rep.referencesWithFingerprint, std::size_t(3));
        QVERIFY(std::abs(rep.coverage - 1.0 / 3.0) < 1e-15);
        QVERIFY(rep.coveredReferences == std::vector<std::string>{"m"});
        QVERIFY(rep.items[0].referenceKnown);
        QCOMPARE(rep.items[0].nearestReference, std::string("m"));
        QCOMPARE(rep.items[0].nearestReferenceDistance, 0.0);
        QCOMPARE(rep.items[1].nearestReferenceDistance, 1.0);
        // the half-overlap piece lies inside M's radius (1): it covers M too, not U or V
        auto h = analyzeBatchDiversity({{"h", line(half())}}, refs);
        QVERIFY(std::abs(h.value().coverage - 1.0 / 3.0) < 1e-15);
    }
    // US3
    void unapprovedReferenceRefused() {
        auto r = analyzeBatchDiversity({{"m", line(kM)}}, {{"x", "downloaded:corpus", line(kU)}});
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("originality.unapproved_reference"));
        QVERIFY(!analyzeBatchDiversity({{"m", line(kM)}}, {{"x", "", line(kU)}}).ok());
        QVERIFY(!analyzeBatchDiversity({{"m", line(kM)}}, {{"x", "project:elsewhere", line(kU)}}).ok());
    }
    void badOptions() {
        for (DiversityOptions o : {DiversityOptions{0, 0.8, 1}, DiversityOptions{4, 0.0, 1}, DiversityOptions{4, 1.5, 1}, DiversityOptions{4, 0.8, 0}}) {
            auto r = analyzeBatchDiversity({{"m", line(kM)}}, {}, o);
            QVERIFY(!r.ok());
            QCOMPARE(r.error().code, std::string("originality.bad_options"));
        }
    }
    void shortAndDrumsUnknown() {
        auto shortLine = line({2, 2, 1, 2});  // five notes: no unit
        QVERIFY(invariantFingerprint(shortLine).empty());
        auto drums = line(kM, 36, 480, 120, TrackRole::Drums);
        QVERIFY(invariantFingerprint(drums).empty());
        QVERIFY(!compareFingerprints(invariantFingerprint(shortLine), invariantFingerprint(line(kM))).known);
        auto r = analyzeBatchDiversity({{"short", shortLine}, {"m", line(kM)}, {"m2", line(kM, 62)}}, {});
        QVERIFY(r.ok());
        QVERIFY(!r.value().items[0].hasFingerprint);
        QCOMPARE(r.value().items[0].nearest, -1);
        QCOMPARE(r.value().similarity[0][1], -1.0);
        QCOMPARE(r.value().duplicateRate, 0.5);  // m2 duplicates m; the short item is not counted
    }
    void singleItemBatch() {
        auto r = analyzeBatchDiversity({{"m", line(kM)}}, {});
        QVERIFY(r.ok());
        QVERIFY(!r.value().duplicateRateKnown);
        QVERIFY(!r.value().nearestKnown);
        QCOMPARE(r.value().items[0].nearest, -1);
        QVERIFY(!r.value().coverageKnown);
    }
    void fewReferences() {
        auto r = analyzeBatchDiversity({{"m", line(kM)}, {"u", line(kU)}}, {{"m", "original", line(kM)}});
        QVERIFY(r.ok());
        QVERIFY(!r.value().coverageKnown);
        QVERIFY(r.value().items[0].referenceKnown);  // nearest reference is still reported
    }
    void screenOriginalityUnchanged() {
        // MG-085 screening keeps its own fingerprint and disclaimer
        ReferenceCorpus corpus;
        auto m = line(kM);
        QVERIFY(corpus.add("m", "original", m.tracks[0].notes).ok());
        auto rep = screenOriginality(m, corpus);
        QCOMPARE(rep.maxOverlap, 1.0);
        QVERIFY(rep.flagged);
        QCOMPARE(rep.disclaimer, std::string("Similarity screening against the approved reference corpus only; not a legal determination of originality or noninfringement."));
        QVERIFY(!corpus.add("x", "downloaded", m.tracks[0].notes).ok());
    }
    // Convergence T012: clamped classes and set semantics with every occurrence kept.
    void clampingAndRepeats() {
        QCOMPARE(compareFingerprints(invariantFingerprint(line({1, 19, 1, 1, 1})), invariantFingerprint(line({1, 12, 1, 1, 1}))).similarity, 1.0);
        auto starts = [](std::vector<Tick> s) {
            Composition c;
            c.timeMap.setTempo(0, 120);
            Track t = fxTrack(c, TrackRole::Lead, 0);
            for (std::size_t i = 0; i < s.size(); ++i) fxNote(c, t, s[i], 20, 60 + int(i));
            c.tracks.push_back(t);
            return c;
        };
        auto a = invariantFingerprint(starts({0, 30, 510, 990, 1470, 1950}));   // IOI ratio 16 -> class 8, clamped to 6
        auto b = invariantFingerprint(starts({0, 60, 540, 1020, 1500, 1980}));  // IOI ratio 8 -> class 6
        QCOMPARE(compareFingerprints(a, b).similarity, 1.0);
        QCOMPARE(a.units.begin()->first.front().rhythm, 6);
        int sum = 0;
        for (int x : kM) sum += x;
        std::vector<int> twice = kM;
        twice.push_back(-sum);
        twice.insert(twice.end(), kM.begin(), kM.end());
        auto m = invariantFingerprint(line(kM)), t2 = invariantFingerprint(line(twice));
        auto r = compareFingerprints(m, t2);
        QCOMPARE(r.containmentAinB, 1.0);
        QCOMPARE(r.matches.size(), std::size_t(19));
        for (const auto& match : r.matches) QCOMPARE(match.inB.size(), std::size_t(2));
    }
    // Convergence T013: every pitched track is fingerprinted and matches name their track.
    void accompanimentTrack() {
        auto combo = line(kU);
        Track bass = fxTrack(combo, TrackRole::Bass, 1);
        int p = 36;
        fxNote(combo, bass, 0, 400, p);
        for (std::size_t i = 0; i < kM.size(); ++i) {
            p += kM[i];
            fxNote(combo, bass, Tick(i + 1) * 480, 400, p);
        }
        combo.tracks.push_back(bass);
        auto r = compareFingerprints(invariantFingerprint(line(kM)), invariantFingerprint(combo));
        QCOMPARE(r.containmentAinB, 1.0);
        QVERIFY(r.similarity > 0.0 && r.similarity < 1.0);
        for (const auto& match : r.matches)
            for (const auto& o : match.inB) QCOMPARE(o.track, 1);
    }
    void inputsNotMutated() {
        auto m = line(kM);
        const std::string before = toJson(m).dump(-1);
        (void)analyzeBatchDiversity({{"m", m}}, {{"r", "original", m}});
        QCOMPARE(toJson(m).dump(-1), before);
    }
};

MG_QTEST_GUILESS_MAIN(test_diversity, TestDiversity)
#include "test_diversity.moc"
