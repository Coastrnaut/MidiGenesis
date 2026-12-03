// Qt-free exact time and musical position check (MG-513): links only mg_core, runs in every preset.
// Hand-checked probes from the reference fixture (tests/fixtures/tempo_map/reference_v1.json).
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/core/time.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

int checkTempoStep() {
    TimeMap m(480);
    m.setTempoMicros(960, 1000000);  // 120 -> 60 BPM at beat 3
    CHECK(m.tickToMicros(1440) == Rational(2000000));
    CHECK(m.tickToMicros(3000) == Rational(5250000));
    CHECK(m.tickToMicros(1441) == Rational(6006250, 3));
    CHECK(m.microsToTick(2002083) == 1440);
    CHECK(m.microsToTick(2000000) == 1440);
    CHECK(m.microsToTickExact(Rational(6006250, 3)) == 1441);
    CHECK(formatPosition(m.positionAt(3000)) == "2.3.120");
    return 0;
}

int checkMeters() {
    TimeMap m(480);
    m.setMeter(1, 7, 8);
    m.setMeter(3, 3, 4);
    CHECK(formatPosition(m.positionAt(2650)) == "2.4.10");
    CHECK(formatPosition(m.positionAt(5280)) == "4.1.0");
    auto t = m.tickAt(parsePosition("4.3.5").value());
    CHECK(t.ok() && t.value() == 6245);
    CHECK(!m.tickAt({1, 7, 0}).ok());
    for (Tick k = 0; k < m.barToTick(12); ++k) {
        CHECK(m.tickAt(m.positionAt(k)).value() == k);
        CHECK(m.microsToTickExact(m.tickToMicros(k)) == k);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(tempo_position_core_check) {
    if (checkTempoStep()) return 1;
    if (checkMeters()) return 1;
    std::printf("tempo_position_check: OK\n");
    return 0;
}
