// Qt-free MG-364 dependency invalidation check (mg_core only; every preset including core-only): a chord change in
// bar 10 makes a chorus task (bars 9..16, reads harmony) stale with reason "harmony bars 10" and leaves a verse task
// retained; read sets round-trip through JSON; a no-op change is empty.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/orchestration/dependency_invalidation.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(dependency_invalidation_check) {
    using namespace mg;
    using namespace mg::orch;
    Composition c;
    for (int b = 0; b < 16; ++b) {
        ChordEvent ch;
        ch.start = b * 1920;
        ch.duration = 1920;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    c.tracks.push_back(t);
    const auto before = ws::envelopeFromScore(c).take();
    Composition after = c;
    after.chords[9].symbol = "Am";
    after.chords[9].root = 9;
    const auto change = upstreamChange(before, ws::envelopeFromScore(after).take());
    CHECK(change.chordBars.count(10) == 1 && change.chordBars.size() == 1);
    InvalidationSubject chorus, verse;
    chorus.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    verse.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    chorus.reads = defaultReadSet("bass", ReadRegion::bars(9, 16));
    verse.reads = defaultReadSet("bass", ReadRegion::bars(1, 8));
    const auto rep = evaluateInvalidation({chorus, verse}, change);
    CHECK(rep.verdicts.size() == 2 && rep.verdicts[0].stale && !rep.verdicts[1].stale);
    CHECK(rep.verdicts[0].reasons.size() == 1 && rep.verdicts[0].reasons[0].kind == "harmony" && rep.verdicts[0].reasons[0].detail == "bars 10");
    auto back = readSetFromJson(readSetToJson(chorus.reads));
    CHECK(back.ok() && back.value() == chorus.reads);
    CHECK(upstreamChange(before, before).empty());
    std::printf("dependency_invalidation_check: OK\n");
    return 0;
}
