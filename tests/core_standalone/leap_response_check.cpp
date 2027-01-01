// MG-2630 (extends MG-667) backlog.r8_357.ac02: the per-leap response report. Planted melodies: all steps (no leaps,
// both shares null with "no leaps", the registered metrics unknown), a melody with a leap answered at once by a step
// back, a leap filled only at the third following interval and a leap that is the last move (per-leap judgements and
// the at-once and late counts), four notes (recovery unknown with its metric's reason, gap fill judged) and no melody
// (both unknown); every reference fixture song (shares equal registryReport() values exactly); more than 4,096 leaps
// (4,096 listed, all counted); a planted fault (gap fill judged at step 1 only) is caught. Qt-free.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "metric_reference_fixtures.h"
#include "midigenesis/analysis/leap_response.h"
#include "midigenesis/analysis/registry_report.h"

#define LR_CHECK(x) do { if (!(x)) { std::printf("leap_response_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

Composition melody(const std::vector<int>& pitches) {
    Composition c = testfx::fxBase(std::max<int>(1, static_cast<int>(pitches.size() / 4) + 1));
    Track t = testfx::fxTrack(c, TrackRole::Lead, 0);
    for (std::size_t i = 0; i < pitches.size(); ++i) testfx::fxNote(c, t, static_cast<Tick>(i) * 480, 480, pitches[i]);
    c.tracks.push_back(t);
    return c;
}

const MetricValue* registered(const RegistryReport& r, const std::string& id) {
    for (const auto& v : r.values)
        if (v.id == id) return &v;
    return nullptr;
}

// Each rule's share equals its registered metric's value when known, and is null exactly when it is unknown.
int sharesMatch(const std::string& name, const Composition& c) {
    const LeapReport rep = leapResponses(c);
    const RegistryReport reg = registryReport(c);
    LR_CHECK(rep.rules.size() == 2);
    for (const auto& rule : rep.rules) {
        const MetricValue* v = registered(reg, rule.metric);
        LR_CHECK(v);
        const bool known = !v->unknown && std::isfinite(v->value);
        if (known != rule.share.has_value() || known == rule.unknown || (known && *rule.share != v->value)) {
            std::printf("leap_response_check: FAIL %s %s share %s registered %s\n", name.c_str(), rule.metric.c_str(),
                        rule.share ? std::to_string(*rule.share).c_str() : "null", known ? std::to_string(v->value).c_str() : "unknown");
            return 1;
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(leap_response_check) {
    // All steps: no leaps; coverage and share null with "no leaps", never 0; the registered metrics are unknown.
    {
        const Composition c = melody({60, 62, 64, 65, 67, 65, 64, 62, 60});
        const LeapReport r = leapResponses(c);
        LR_CHECK(r.leapsTotal == 0 && r.leaps.empty() && r.reason.empty());
        for (const auto& rule : r.rules) {
            LR_CHECK(!rule.coverage && !rule.share && rule.reason == "no leaps" && rule.unknown);
        }
        LR_CHECK(sharesMatch("all-step", c) == 0);
        const Json j = leapReportToJson(r);
        LR_CHECK(j["rules"].asArray()[0]["share"].isNull() && j["rules"].asArray()[1]["coverage"].isNull());
    }
    // A leap answered at once (recovery step 1; gap fill step 2: a step of at most 2 cannot fill half of a fourth),
    // a leap filled only at the third following interval, and a last-move leap.
    // intervals: +7 -2 -2 | +7 +2 -2 -4 | +7
    const Composition planted = melody({60, 67, 65, 63, 70, 72, 70, 66, 73});
    {
        const LeapReport r = leapResponses(planted);
        std::printf("planted: %s\n", leapReportToJson(r).dump().c_str());
        LR_CHECK(r.leapsTotal == 3 && r.leaps.size() == 3);
        const auto& a = r.leaps[0];
        const auto& b = r.leaps[1];
        const auto& last = r.leaps[2];
        LR_CHECK(a.index == 0 && a.interval == 7 && formatPosition(a.position) == "1.1.0");
        LR_CHECK(a.recovery.qualified && a.recovery.answered && a.recovery.step == 1);
        LR_CHECK(a.gapFill.qualified && a.gapFill.answered && a.gapFill.step == 2);
        LR_CHECK(b.index == 3 && b.recovery.qualified && !b.recovery.answered && !b.recovery.step);
        LR_CHECK(b.gapFill.qualified && b.gapFill.answered && b.gapFill.step == 3);
        LR_CHECK(last.index == 7 && last.recovery.qualified && !last.recovery.answered);
        LR_CHECK(!last.gapFill.qualified && !last.gapFill.answered && !last.gapFill.step);
        const auto& rec = r.rules[0];
        const auto& gap = r.rules[1];
        LR_CHECK(rec.metric == "melody.leap_recovery" && rec.leaps == 3 && rec.qualified == 3 && rec.answered == 1);
        LR_CHECK(rec.answeredAtOnce == 1 && rec.answeredLate == 0 && rec.coverage == 1.0);
        LR_CHECK(gap.metric == "interval.gap_fill" && gap.leaps == 3 && gap.qualified == 2 && gap.answered == 2);
        LR_CHECK(gap.answeredAtOnce == 0 && gap.answeredLate == 2);
        LR_CHECK(gap.coverage && std::fabs(*gap.coverage - 2.0 / 3.0) < 1e-12);
        LR_CHECK(sharesMatch("planted", planted) == 0);
        // Planted fault: gap fill judged at step 1 only gives 0 of 2 and does not equal the registered value.
        const MetricValue* v = registered(registryReport(planted), "interval.gap_fill");
        const double stepOneOnly = static_cast<double>(gap.answeredAtOnce) / static_cast<double>(gap.qualified);
        const bool caught = v && !v->unknown && stepOneOnly != v->value;
        std::printf("planted fault (gap fill judged at step 1 only): %s\n", caught ? "caught" : "MISSED");
        LR_CHECK(caught);
    }
    // Four notes (three intervals): recovery unknown with its metric's reason; gap fill judged as its metric judges it.
    {
        const Composition c = melody({60, 67, 65, 63});
        const LeapReport r = leapResponses(c);
        LR_CHECK(r.rules[0].unknown && !r.rules[0].share && r.rules[0].reason.find("shorter than five notes") != std::string::npos);
        LR_CHECK(!r.rules[1].unknown && r.rules[1].share == 1.0);
        LR_CHECK(sharesMatch("four-note", c) == 0);
    }
    // No melody line: both unknown, the leap list empty and the top-level reason set.
    {
        const Composition c = testfx::fxBase();
        const LeapReport r = leapResponses(c);
        LR_CHECK(!r.reason.empty() && r.leaps.empty() && r.rules[0].unknown && r.rules[1].unknown);
        LR_CHECK(leapReportToJson(r).contains("reason"));
        LR_CHECK(sharesMatch("no-melody", c) == 0);
        // A song with drums only: every rule gives the melody reason of the top level, not "no leaps".
        Composition drums = testfx::fxBase();
        Track t = testfx::fxTrack(drums, TrackRole::Drums, 0);
        for (int i = 0; i < 4; ++i) testfx::fxNote(drums, t, static_cast<Tick>(i) * 480, 240, 36);
        drums.tracks.push_back(t);
        for (const Composition* song : {&c, static_cast<const Composition*>(&drums)}) {
            const LeapReport s = leapResponses(*song);
            LR_CHECK(s.reason.starts_with("no melody line"));
            for (const auto& rule : s.rules) LR_CHECK(rule.reason == s.reason && rule.unknown && !rule.coverage && !rule.share);
        }
    }
    // Every metric reference fixture song.
    std::size_t songs = 0;
    for (const auto& [name, c] : testfx::metricReferenceFixtures()) {
        if (sharesMatch(name, c) != 0) return 1;
        ++songs;
    }
    // More than 4,096 leaps: 4,096 listed, all counted.
    {
        std::vector<int> p;
        for (int i = 0; i < 4102; ++i) p.push_back(i % 2 ? 72 : 60);
        const LeapReport r = leapResponses(melody(p));
        LR_CHECK(r.leapsTotal == 4101 && r.leaps.size() == kMaxListedLeaps);
        const Json j = leapReportToJson(r);
        LR_CHECK(j["leaps_total"].asInt() == 4101 && j["leaps_listed"].asInt() == 4096);
    }
    // Deterministic JSON.
    LR_CHECK(leapReportToJson(leapResponses(planted)).dump() == leapReportToJson(leapResponses(planted)).dump());
    std::printf("leap_response: %zu reference songs match their registered shares\n", songs);
    std::printf("leap_response_check: OK\n");
    return 0;
}
