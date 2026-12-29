// MG-4573 core.factory_usage_estimate (Qt-free): the per-song five-hour usage estimate of a run folder and the headroom refusal.
// Settled records of 4 and 3 points give 4; unsettled records, 0 or negative uses and other arms are left out; with no
// record the arm's usage_points_per_song is the estimate, and without it there is none. 2026-12-25 (ruling 327): each song's
// rise is divided by the average number of this folder's songs going while it ran (8 overlapping songs of rise 4 give 0.5,
// so 90% + 0.5 x 8 is under 95 and sent); a before reading after the start or more than 300 s before it, an after reading
// before the end, or a length of 0 gives no estimate. The refusal: the five-hour figure plus the estimate for this song and
// each song still going reaches the arm's pause limit (paused); a song that fits alone waits for one of the run's own songs;
// an estimate that alone reaches the limit pauses with "one song needs more than the whole limit". No weekly headroom: weekly
// 97% is sent. The arm field is checked (0.1..100) and pinned in the label.
#include "mg_test_main.h"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
Arm arm(const fs::path& dir, const Json& extra = Json()) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}});
    if (extra.isObject())
        for (const auto& [k, v] : extra.asObject()) j[k] = v;
    return parseArm(j, dir).value();
}
// a song from start to end (seconds), its before reading at beforeAt and its after reading at afterAt (defaults: at the start
// and at the end); end < 0: the song has not ended (no ended_at)
void record(const fs::path& run, int cell, const std::string& label, bool settled, double fiveBefore, double fiveAfter, double weekBefore,
            double weekAfter, std::int64_t start = 1000, std::int64_t end = 1100, std::int64_t beforeAt = -1, std::int64_t afterAt = -1) {
    if (beforeAt < 0) beforeAt = start;
    if (afterAt < 0) afterAt = end < 0 ? start : end;
    Json b(JsonObject{{"settled", Json(settled)},
                      {"usage_before", Json(JsonObject{{"five_hour_percent", Json(fiveBefore)}, {"weekly_percent", Json(weekBefore)},
                                                       {"read_at", Json(beforeAt)}})},
                      {"usage_after", Json(JsonObject{{"five_hour_percent", Json(fiveAfter)}, {"weekly_percent", Json(weekAfter)},
                                                      {"read_at", Json(afterAt)}})}});  // an unsettled record may still hold a reading
    Json rec(JsonObject{{"label", Json(label)}, {"budget", b}, {"state", Json("replied")}, {"started_at", Json(start)}});
    if (end >= 0) rec["ended_at"] = Json(end);
    char name[8];
    std::snprintf(name, sizeof name, "%03d", cell);
    writeFile(run / "cells" / name / "attempt-1" / "record.json", rec.dump());
}
}  // namespace

MG_TEST_MAIN(factory_usage_estimate_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_usage_estimate_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const Arm a = arm(root);
    {
        const fs::path run = root / "run1";
        // one after the other, so no song overlaps another
        record(run, 1, a.label, true, 10, 14, 20, 21, 1000, 1100);   // 4 five-hour points
        record(run, 2, a.label, true, 14, 17, 21, 23, 1100, 1200);   // 3
        record(run, 3, a.label, false, 17, 40, 23, 40, 1200, 1300);  // unsettled, with a reading of 23 points: left out
        record(run, 4, a.label, true, 30, 2, 40, 40, 1300, 1400);    // a reset (negative): left out
        record(run, 5, "other-arm", true, 0, 50, 0, 50, 1400, 1500); // another arm: left out
        {  // a song refused at the limit: its reading after it is the limit, not one song's use (core.factory_reset_wait)
            record(run, 6, a.label, true, 3, 100, 3, 100, 1500, 1600);
            const fs::path p = run / "cells" / "006" / "attempt-1" / "record.json";
            Json rec = Json::parse([&] { std::ifstream i(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }()).value();
            rec["state"] = Json("refused");
            writeFile(p, rec.dump());
        }
        const UsageEstimate e = usageEstimate(run, a);
        check(e.from == "records" && e.fiveHour && *e.fiveHour == 4 && e.songs == 2,
              "settled records of 4 and 3 points give 4; unsettled, 0/negative, refused and other arms left out (songs " +
                  std::to_string(e.songs) + ")");
    }
    {  // SC-004: 8 songs going together, each read before and after: the login rose 4 during each, so one song used 0.5
        const fs::path run = root / "run8";
        for (int c = 1; c <= 8; ++c) record(run, c, a.label, true, 90, 94, 20, 21, 1000, 1100);
        const UsageEstimate e = usageEstimate(run, a);
        check(e.from == "records" && e.fiveHour && std::abs(*e.fiveHour - 0.5) < 1e-9 && e.songs == 8,
              "8 overlapping songs of rise 4 give 0.5 (got " + (e.fiveHour ? std::to_string(*e.fiveHour) : std::string("none")) + ")");
        Arm limit = arm(root, Json(JsonObject{{"pause_limit", Json(95)}}));
        UsageReading r{90.0, 20.0, 1800000000, "planted"};
        check(usageHeadroom(r, e, limit, 7, 9).code.empty() && !usageHeadroom(r, e, limit, 7, 9).waitOwn,
              "90% + 0.5 x 8 = 94 < 95: the ninth song is sent beside 7 going");
    }
    {  // half overlap: two songs of 100 s overlapping 50 s go 1.5 songs on average; a song still going counts to the wall limit
        const fs::path run = root / "runHalf";
        record(run, 1, a.label, true, 10, 13, 20, 21, 1000, 1100);
        record(run, 2, "other-arm", true, 10, 13, 20, 21, 1050, 1150);  // another arm's song still shares the login
        const UsageEstimate e = usageEstimate(run, a);
        check(e.fiveHour && std::abs(*e.fiveHour - 2.0) < 1e-9, "a rise of 3 over 1.5 songs going gives 2");
        const fs::path run2 = root / "runOpen";
        record(run2, 1, a.label, true, 10, 14, 20, 21, 1000, 1100);
        record(run2, 2, a.label, true, 0, 0, 0, 0, 1000, -1);  // started, not ended: going the whole time
        const UsageEstimate o = usageEstimate(run2, a);
        check(o.fiveHour && std::abs(*o.fiveHour - 2.0) < 1e-9 && o.songs == 1, "a song with no end counts as going beside it");
        // research recheck fault 3: a later runner marked that song at 990 (recovery.json): it goes no longer than that, so not beside song 1
        writeFile(run2 / "cells" / "002" / "attempt-1" / "recovery.json", R"({"schema":"mg.factory.recovery/1","recovered_at":990})");
        const UsageEstimate rv = usageEstimate(run2, a);
        check(rv.fiveHour && std::abs(*rv.fiveHour - 4.0) < 1e-9, "a killed song marked at 990 does not go beside a song of 1000..1100: 4, not 2 (got " +
                                                                      (rv.fiveHour ? std::to_string(*rv.fiveHour) : std::string("none")) + ")");
    }
    {  // reading times (FR-002): no estimate from readings that do not bound the song
        const fs::path run = root / "runTimes";
        record(run, 1, a.label, true, 10, 14, 20, 21, 1000, 1100, 1000 - 301);  // before reading 301 s old
        record(run, 2, a.label, true, 10, 14, 20, 21, 2000, 2100, 2001);        // before reading after the start
        record(run, 3, a.label, true, 10, 14, 20, 21, 3000, 3100, -1, 3099);    // after reading before the end (shared)
        record(run, 4, a.label, true, 10, 14, 20, 21, 4000, 4000);              // length 0
        const UsageEstimate e = usageEstimate(run, a);
        check(e.from == "none" && !e.fiveHour && e.songs == 0, "readings that do not bound the song give no estimate (songs " + std::to_string(e.songs) + ")");
        const fs::path ok = root / "runTimesOk";
        record(ok, 1, a.label, true, 10, 14, 20, 21, 1000, 1100, 1000 - 300, 1100);  // 300 s old and read at the end: counts
        check(usageEstimate(ok, a).fiveHour.value_or(0) == 4, "a before reading 300 s old and an after reading at the end count");
    }
    {
        const UsageEstimate none = usageEstimate(root / "empty", a);
        check(none.from == "none" && !none.fiveHour, "no record and no arm field: no estimate");
        const Arm planned = arm(root, Json(JsonObject{{"usage_points_per_song", Json(2.5)}}));
        const UsageEstimate e = usageEstimate(root / "empty", planned);
        check(e.from == "arm" && e.fiveHour && *e.fiveHour == 2.5, "no record: the arm's planned (five-hour) estimate");
        check(planned.label != a.label && planned.json.contains("usage_points_per_song"), "the arm field is pinned in the label");
        for (double bad : {0.0, 0.05, 101.0})
            check(!parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")},
                                            {"usage_points_per_song", Json(bad)}}),
                            root)
                       .ok(),
                  "usage_points_per_song outside 0.1..100 is refused");
    }
    {  // MG-5323: which songs make the use of one song known: only an answer in full, never the state "held" alone
        struct Kind { const char *state, *cls; bool full; };
        for (const Kind& k : {Kind{"replied", "ok", true}, Kind{"replied", "", true}, Kind{"held", "ok", true}, Kind{"held", "refused_by_model", false},
                              Kind{"held", "truncated", false}, Kind{"held", "safety_stop", false}, Kind{"failed", "malformed", false}, Kind{"uncertain", "timeout", false}}) {
            const fs::path run = root / (std::string("full-") + k.state + "-" + k.cls);
            record(run, 1, a.label, true, 10, 14, 20, 21);
            const fs::path p = run / "cells" / "001" / "attempt-1" / "record.json";
            Json rec = Json::parse([&] { std::ifstream i(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }()).value();
            rec["state"] = Json(k.state);
            if (*k.cls) rec["class"] = Json(k.cls);
            writeFile(p, rec.dump());
            const UsageEstimate e = usageEstimate(run, a);
            check(e.fiveHour.value_or(0) == 4 && e.songs == 1 && e.full == (k.full ? 1 : 0) && usageKnown(e, a) == k.full,
                  std::string("a song ") + k.state + " (" + k.cls + ") gives its figure, and " + (k.full ? "makes" : "doesn't make") + " the use of one song known");
        }
        // ruling 531: a song that came in full and showed no five-hour figure is counted by itself, also one of length 0
        for (const bool whole : {true, false}) {
            const fs::path run = root / (whole ? "no-figure-whole" : "no-figure-failed");
            record(run, 1, a.label, true, 0, 0, 20, 21, 1000, 1000);
            const fs::path p = run / "cells" / "001" / "attempt-1" / "record.json";
            Json rec = Json::parse([&] { std::ifstream i(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }()).value();
            rec["budget"]["usage_after"]["five_hour_percent"] = Json();
            if (!whole) rec["state"] = Json("failed");
            writeFile(p, rec.dump());
            const UsageEstimate e = usageEstimate(run, a);
            check(e.fullNoFigure == (whole ? 1 : 0) && e.full == 0 && !e.fiveHour && !usageKnown(e, a), whole ? "a whole song without a figure is counted" : "a failed one isn't");
        }
        // B2: while no song came in full, a part of a song never takes the place of a larger planned use
        const Arm four = arm(root, Json(JsonObject{{"usage_points_per_song", Json(4)}}));
        struct Known { const char *state, *cls; double rise, use; const char* from; };
        for (const Known& k : {Known{"failed", "malformed", 1, 4, "arm"}, Known{"held", "truncated", 1, 4, "arm"}, Known{"failed", "malformed", 6, 6, "records"},
                               Known{"replied", "ok", 3, 3, "records"}}) {
            const fs::path run = root / (std::string("planned-") + k.cls + "-" + std::to_string(static_cast<int>(k.rise)));
            record(run, 1, four.label, true, 10, 10 + k.rise, 20, 21);
            const fs::path p = run / "cells" / "001" / "attempt-1" / "record.json";
            Json rec = Json::parse([&] { std::ifstream i(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }()).value();
            rec["state"] = Json(k.state);
            rec["class"] = Json(k.cls);
            writeFile(p, rec.dump());
            const UsageEstimate e = usageEstimate(run, four);
            check(e.fiveHour.value_or(0) == k.use && e.from == k.from, std::string("planned 4, a song ") + k.state + " (" + k.cls + ") with a rise of " + std::to_string(k.rise) +
                                                                           ": " + std::to_string(e.fiveHour.value_or(0)) + " from " + e.from);
        }
        const Arm planned = arm(root, Json(JsonObject{{"usage_points_per_song", Json(2.5)}}));
        check(!usageKnown(UsageEstimate{}, a) && usageKnown(UsageEstimate{}, planned), "without a song only the plan's figure makes it known");
    }
    {
        Arm limit = arm(root, Json(JsonObject{{"pause_limit", Json(95)}}));
        UsageEstimate e;
        e.fiveHour = 4;
        e.from = "records";
        UsageReading r{93.0, 20.0, 1800000000, "planted"};
        HeadroomRefusal h = usageHeadroom(r, e, limit, 0, 3);
        check(h.code == "factory.usage_headroom_five_hour" && h.state == "paused" &&
                  h.message == "five-hour usage 93% + about 4 points for one song (the largest share of one song so far; other programs on this "
                               "login may be in it) would reach or pass the limit 95%; cell 3 was not started; this song was not sent",
              "93% + 4 >= 95: paused with the message: " + h.message);
        r.fiveHourPercent = 85;
        check(usageHeadroom(r, e, limit, 0, 3).code.empty(), "85% + 4 < 95: the song may start");
        h = usageHeadroom(r, e, limit, 2, 3);
        const HeadroomRefusal late = usageHeadroom(r, e, limit, 2, 3, false);  // MG-5245: booked already, so it can't wait for another song
        check(late.code == "factory.usage_headroom_five_hour" && !late.waitOwn && late.message.find("2 songs still going") != std::string::npos,
              "a booked song that no longer fits beside the others is refused, with the reason");
        check(h.code.empty() && h.waitOwn && !h.wholeLimit, "85% + 4 x 3 (two songs still going) >= 95 but 85 + 4 < 95: wait for an own song, no halt");
        r.fiveHourPercent = 92;
        h = usageHeadroom(r, e, limit, 2, 3);
        check(h.code == "factory.usage_headroom_five_hour" && !h.waitOwn &&
                  h.message.find("for this song and 2 songs still going, would reach or pass the limit 95%") != std::string::npos,
              "92% + 4 >= 95 even alone: paused: " + h.message);
        r.fiveHourPercent = 85;
        r.weeklyPercent = 97;
        check(usageHeadroom(r, e, limit, 0, 3).code.empty(), "weekly 97% + 4: sent (no weekly headroom, ruling 327)");
        r.weeklyPercent = 20;
        UsageEstimate big = e;
        big.fiveHour = 96;
        r.fiveHourPercent = 0;
        h = usageHeadroom(r, big, limit, 0, 3);
        check(h.code == "factory.usage_headroom_five_hour" && h.wholeLimit && h.message.find("one song may need the whole limit 95% (about 96 points were used while one song ran, perhaps partly by other programs); "
                                                                                          "a reset does not help; make a new plan in a new folder to go on") != std::string::npos,
              "an estimate of 96 alone reaches the limit 95: whole limit: " + h.message);
        UsageEstimate planned = e;
        planned.from = "arm";
        r.fiveHourPercent = 93;
        check(usageHeadroom(r, planned, limit, 0, 3).message.find("about 4 points for one song (the planned use of one song) would reach or pass") != std::string::npos,
              "the arm's figure: about E points (the planned use of one song)");
        planned.fiveHour = 1;
        r.fiveHourPercent = 94;
        const std::string single = usageHeadroom(r, planned, limit, 0, 3).message;
        check(single.find("+ about 1 point for one song (the planned use of one song) would reach or pass") != std::string::npos, "one point is one point: " + single);
        check(usageHeadroom(r, UsageEstimate{}, limit, 5, 3).code.empty(), "no estimate: no headroom refusal (the figure check of today)");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_usage_estimate_check: OK\n");
    return failures == 0 ? 0 : 1;
}
