// MG-2415 Qt-free check: the batch diversity report beside the same figures over the references (R8-142).
// Fixture and hand computation: specs/2415-mg-2415-extends-mg-270-originality-and-diversity/research.md R5. One-step units,
// evenly spaced quarter notes, so a song's units are the set of its intervals after the first.
// Usage: diversity_reference_check ac01|planted|unchanged ; prints "diversity_reference_check <mode>: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/diversity.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
Composition song(const std::vector<int>& intervals) {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    Track t = fxTrack(c, TrackRole::Lead, 0);
    int p = 60;
    fxNote(c, t, 0, 420, p);
    fxNote(c, t, 480, 420, p);  // the first interval (0) is never a unit
    for (std::size_t i = 0; i < intervals.size(); ++i) {
        p += intervals[i];
        fxNote(c, t, Tick(i + 2) * 480, 420, p);
    }
    c.tracks.push_back(t);
    return c;
}
std::vector<NamedComposition> batch() {
    return {{"B1", song({1, 2, 3})}, {"B2", song({1, 2, 3})}, {"B3", song({4, 5, 6})}, {"B4", song({7, 8, 9})}};
}
std::vector<ReferencePiece> refs() {
    return {{"R1", "original", song({1, 2, 3, 4})}, {"R2", "original", song({3, 4, 5, 6})},
            {"R3", "original", song({7, 8})},       {"R4", "original", song({10, 11})}};
}
DiversityOptions options() {
    DiversityOptions o;
    o.unitSteps = 1;
    return o;
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-12; }

// The ac01 checker: every figure of research.md R5, known and equal to 1e-12; returns the failed field or "".
std::string referenceDefects(const BatchDiversityReport& r) {
    const ReferenceComparison& c = r.referenceComparison;
    if (!c.duplicateRateKnown || !near(c.duplicateRate, 0.0)) return "reference duplicate rate";
    if (!c.nearestKnown || !near(c.meanNearestDistance, 5.0 / 6.0) || !near(c.minNearestDistance, 2.0 / 3.0)) return "reference nearest";
    if (!c.batchMeanPairKnown || !near(c.batchMeanPairDistance, 5.0 / 6.0)) return "batch mean pairwise";
    if (!c.referenceMeanPairKnown || !near(c.referenceMeanPairDistance, 17.0 / 18.0)) return "reference mean pairwise";
    if (!c.betweenMeanKnown || !near(c.betweenMeanDistance, 151.0 / 192.0)) return "between-set mean";
    if (!c.duplicateRateDeltaKnown || !near(c.duplicateRateDelta, 0.25)) return "duplicate rate difference";
    if (!c.meanNearestDeltaKnown || !near(c.meanNearestDelta, -1.0 / 3.0)) return "nearest difference";
    if (!c.meanPairDeltaKnown || !near(c.meanPairDelta, -1.0 / 9.0)) return "pairwise difference";
    return "";
}
}  // namespace

MG_TEST_MAIN_ARGS(diversity_reference_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    auto rep = analyzeBatchDiversity(batch(), refs(), options());
    CHECK(rep.ok());
    const BatchDiversityReport& r = rep.value();
    if (mode == "ac01") {
        CHECK(r.duplicateRateKnown && near(r.duplicateRate, 0.25));
        const std::string why = referenceDefects(r);
        if (!why.empty()) std::fprintf(stderr, "wrong: %s\n", why.c_str());
        CHECK(why.empty());
        CHECK(r.referenceComparison.meanNearestDelta < 0.0);
        // One fingerprinted reference: every reference figure and difference unknown; the batch pairwise mean stays known.
        auto one = analyzeBatchDiversity(batch(), {refs()[0]}, options());
        CHECK(one.ok());
        const ReferenceComparison& u = one.value().referenceComparison;
        CHECK(!u.duplicateRateKnown && !u.nearestKnown && !u.referenceMeanPairKnown);
        CHECK(!u.duplicateRateDeltaKnown && !u.meanNearestDeltaKnown && !u.meanPairDeltaKnown);
        CHECK(u.batchMeanPairKnown && u.betweenMeanKnown);
        // One fingerprinted batch song: the batch's own figures and every difference are unknown; the reference figures and
        // the mean between the sets stay known.
        auto single = analyzeBatchDiversity({batch()[0]}, refs(), options());
        CHECK(single.ok() && !single.value().duplicateRateKnown && !single.value().nearestKnown);
        const ReferenceComparison& b = single.value().referenceComparison;
        CHECK(!b.duplicateRateDeltaKnown && !b.meanNearestDeltaKnown && !b.meanPairDeltaKnown && !b.batchMeanPairKnown);
        CHECK(b.duplicateRateKnown && b.nearestKnown && b.referenceMeanPairKnown && b.betweenMeanKnown);
        // A reference without a fingerprint (one note) is left out: the result equals the run without it.
        auto withShort = refs();
        Composition tiny;
        tiny.timeMap.setTempo(0, 120);
        Track t = fxTrack(tiny, TrackRole::Lead, 0);
        fxNote(tiny, t, 0, 480, 60);
        tiny.tracks.push_back(t);
        withShort.push_back({"R5", "original", tiny});
        auto s = analyzeBatchDiversity(batch(), withShort, options());
        CHECK(s.ok() && referenceDefects(s.value()).empty());
        // No reference at all: the between-set mean is unknown too.
        auto none = analyzeBatchDiversity(batch(), {}, options());
        CHECK(none.ok() && !none.value().referenceComparison.betweenMeanKnown && none.value().referenceComparison.batchMeanPairKnown);
    } else if (mode == "planted") {
        // The MG-270 behaviour (no reference figures): the ac01 checker must reject it.
        BatchDiversityReport reverted = r;
        reverted.referenceComparison = {};
        CHECK(!referenceDefects(reverted).empty());
        std::printf("diversity_reference_check planted: OK (1 rejected)\n");
        return 0;
    } else if (mode == "unchanged") {
        // Every MG-270 value on this fixture, by hand (research.md R5).
        CHECK(r.items.size() == 4);
        CHECK(r.items[1].duplicateOf == 0 && r.items[0].duplicateOf == -1 && r.items[2].duplicateOf == -1 && r.items[3].duplicateOf == -1);
        CHECK(r.nearestKnown && near(r.meanNearestDistance, 0.5) && near(r.minNearestDistance, 0.0));
        CHECK(near(r.similarity[0][1], 1.0) && near(r.similarity[2][3], 0.0));
        const char* nearestRef[] = {"R1", "R1", "R2", "R3"};
        const double nearestRefD[] = {0.25, 0.25, 0.25, 1.0 / 3.0};
        for (std::size_t i = 0; i < 4; ++i) {
            CHECK(r.items[i].hasFingerprint && r.items[i].units == 3);
            CHECK(r.items[i].referenceKnown && r.items[i].nearestReference == nearestRef[i] && near(r.items[i].nearestReferenceDistance, nearestRefD[i]));
        }
        CHECK(r.referencesWithFingerprint == 4);
        CHECK(r.coverageKnown && near(r.coverage, 0.75));
        CHECK((r.coveredReferences == std::vector<std::string>{"R1", "R2", "R3"}));
        CHECK(r.disclaimer == kSimilarityDisclaimer);
        auto refused = analyzeBatchDiversity(batch(), {{"X", "downloaded", song({1, 2})}}, options());
        CHECK(!refused.ok() && refused.error().code == "originality.unapproved_reference");
    } else {
        std::fprintf(stderr, "usage: diversity_reference_check ac01|planted|unchanged\n");
        return 2;
    }
    std::printf("diversity_reference_check %s: OK\n", mode.c_str());
    return 0;
}
