// MG-1065 (the refactor plan F18-c) 7/8 additive drum unit and accent groove against hand rhythm fixtures (480 PPQ, 7/8 bar =
// 1680 ticks, eighth = 240). Qt-free, offline. Usage: additive_meter_check [pattern|accents]
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/rhythm_guide.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::gen;

TimeMap sevenEight(int bars) {
    TimeMap tm{480};
    for (int b = 0; b < bars; ++b) tm.setMeter(b, 7, 8);
    return tm;
}

std::vector<Tick> onsets(const std::vector<Note>& v, int pitch) {
    std::vector<Tick> out;
    for (const auto& n : v)
        if (n.pitch == pitch) out.push_back(n.start);
    return out;
}

std::string code(const Result<std::vector<Note>>& r) { return r ? std::string("ok") : r.error().code; }

int casePattern() {
    const TimeMap tm = sevenEight(2);
    CHECK(tm.ticksPerBar(0) == 1680 && tm.ticksPerBar(1) == 1680);
    auto r = additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 240, 0, 2}, tm);
    CHECK(r);
    const auto& v = r.value();
    CHECK((onsets(v, 36) == std::vector<Tick>{0, 480, 960, 1680, 2160, 2640}));
    CHECK((onsets(v, 38) == std::vector<Tick>{960, 2640}));
    std::vector<Tick> hats;
    for (Tick t = 0; t < 3360; t += 240) hats.push_back(t);
    CHECK(onsets(v, 42) == hats);
    const std::set<Tick> groupStarts{0, 480, 960, 1680, 2160, 2640};
    Tick last = 0;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const Note& n = v[i];
        CHECK(n.duration == 60);
        last = std::max(last, n.end());
        if (i) CHECK(v[i - 1].start < n.start || (v[i - 1].start == n.start && v[i - 1].pitch <= n.pitch));
        if (n.pitch == 36) CHECK(n.velocity == (n.start % 1680 == 0 ? 110 : 96));
        if (n.pitch == 38) CHECK(n.velocity == 100);
        if (n.pitch == 42) CHECK(n.velocity == (groupStarts.count(n.start) ? 84 : 66));
    }
    CHECK(last <= 3360);  // the loop is exactly 2 x 1680 ticks
    CHECK(v.size() == 6 + 2 + 14);
    // 3+2+2.
    auto r2 = additiveDrumPattern(AdditiveDrumSpec{{3, 2, 2}, 240, 0, 1}, tm);
    CHECK(r2 && (onsets(r2.value(), 36) == std::vector<Tick>{0, 720, 1200}) && (onsets(r2.value(), 38) == std::vector<Tick>{1200}));
    // Refusals: no output, no 4/4 fallback.
    TimeMap four{480};
    auto m = additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 240, 0, 2}, four);
    CHECK(code(m) == "rhythm.meter_mismatch");
    TimeMap mixed{480};
    mixed.setMeter(0, 7, 8);
    mixed.setMeter(1, 4, 4);
    auto mm = additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 240, 0, 2}, mixed);
    CHECK(code(mm) == "rhythm.meter_mismatch" && mm.error().message.find("bar 1 ") != std::string::npos);
    CHECK(code(additiveDrumPattern(AdditiveDrumSpec{{}, 240, 0, 1}, tm)) == "gen.bad_meter");
    CHECK(code(additiveDrumPattern(AdditiveDrumSpec{{2, 0, 5}, 240, 0, 1}, tm)) == "gen.bad_meter");
    CHECK(code(additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 0, 0, 1}, tm)) == "gen.bad_meter");
    CHECK(code(additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 240, 0, 0}, tm)) == "rhythm.bad_span");
    CHECK(code(additiveDrumPattern(AdditiveDrumSpec{{2, 2, 3}, 240, -1, 1}, tm)) == "rhythm.bad_span");
    std::printf("pattern: 2+2+3 and 3+2+2 match the hand fixture; loop 3360 ticks; 4/4 and mixed meter refused\n");
    return 0;
}

int caseAccents() {
    const TimeMap tm = sevenEight(2);
    std::vector<Note> eighths;
    for (Tick t = 0; t < 3360; t += 240) eighths.push_back(Note{0, t, 200, 60, 80});
    auto r = applyAdditiveAccents(eighths, {2, 2, 3}, 240, tm);
    CHECK(r);
    const std::set<Tick> groupStarts{0, 480, 960, 1680, 2160, 2640};
    int accented = 0;
    for (std::size_t i = 0; i < eighths.size(); ++i) {
        const Note& n = r.value()[i];
        CHECK(n.start == eighths[i].start && n.duration == 200 && n.pitch == 60);
        CHECK(n.velocity == (groupStarts.count(n.start) ? 104 : 80));
        accented += groupStarts.count(n.start) ? 1 : 0;
    }
    CHECK(accented == 6 && eighths.size() == 14);
    // Clamp and off-grid.
    auto c = applyAdditiveAccents({Note{0, 0, 100, 60, 120}, Note{0, 485, 100, 60, 80}}, {2, 2, 3}, 240, tm);
    CHECK(c && c.value()[0].velocity == 127 && c.value()[1].velocity == 80);
    // Refusals; input unchanged (passed by const reference; copy compared).
    const auto before = eighths;
    TimeMap four{480};
    CHECK(code(applyAdditiveAccents(eighths, {2, 2, 3}, 240, four)) == "rhythm.meter_mismatch");
    CHECK(code(applyAdditiveAccents(eighths, {2, 2, 3}, 240, tm, 65)) == "rhythm.bad_accent");
    CHECK(code(applyAdditiveAccents(eighths, {2, 2, 3}, 240, tm, -1)) == "rhythm.bad_accent");
    CHECK(code(applyAdditiveAccents({Note{0, -10, 100, 60, 80}}, {2, 2, 3}, 240, tm)) == "rhythm.bad_tick");
    for (std::size_t i = 0; i < eighths.size(); ++i) CHECK(eighths[i].velocity == before[i].velocity);
    std::printf("accents: 6 of 14 eighths accented to 104; clamp, off-grid and refusals checked\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(additive_meter_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"pattern", casePattern}, {"accents", caseAccents}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "additive_meter_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "additive_meter_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("additive_meter_check: OK\n");
    return 0;
}
