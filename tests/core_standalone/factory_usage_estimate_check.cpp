// MG-4573 core.factory_usage_estimate (Qt-free): the per-song usage estimate of a run folder and the headroom refusal.
// Settled records of 4 and 3 points give 4; unsettled records, 0 or negative uses and other arms are left out; with no
// record the arm's usage_points_per_song is the estimate, and without it there is none. The refusal: figure plus the
// estimate for this song and each song still going reaches the limit (five-hour: the arm's pause limit, pause; weekly:
// 100%, stop); below it, no refusal. The arm field is checked (0.1..100) and pinned in the label.
#include "mg_test_main.h"
#include <chrono>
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
void record(const fs::path& run, int cell, const std::string& label, bool settled, double fiveBefore, double fiveAfter, double weekBefore,
            double weekAfter) {
    Json b(JsonObject{{"settled", Json(settled)},
                      {"usage_before", Json(JsonObject{{"five_hour_percent", Json(fiveBefore)}, {"weekly_percent", Json(weekBefore)}})},
                      {"usage_after", Json(JsonObject{{"five_hour_percent", Json(fiveAfter)}, {"weekly_percent", Json(weekAfter)}})}});  // an unsettled record may still hold a reading
    Json rec(JsonObject{{"label", Json(label)}, {"budget", b}, {"state", Json("replied")}});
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
        record(run, 1, a.label, true, 10, 14, 20, 21);   // 4 five-hour points, 1 weekly
        record(run, 2, a.label, true, 14, 17, 21, 23);   // 3 and 2
        record(run, 3, a.label, false, 17, 40, 23, 40);  // unsettled, with a reading of 23 points: left out
        record(run, 4, a.label, true, 30, 2, 40, 40);    // a reset (negative) and 0: left out
        record(run, 5, "other-arm", true, 0, 50, 0, 50); // another arm: left out
        {  // a song refused at the limit: its reading after it is the limit, not one song's use (core.factory_reset_wait)
            record(run, 6, a.label, true, 3, 100, 3, 100);
            const fs::path p = run / "cells" / "006" / "attempt-1" / "record.json";
            Json rec = Json::parse([&] { std::ifstream i(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }()).value();
            rec["state"] = Json("refused");
            writeFile(p, rec.dump());
        }
        const UsageEstimate e = usageEstimate(run, a);
        check(e.from == "records" && e.fiveHour && *e.fiveHour == 4 && e.weekly && *e.weekly == 2 && e.songs == 2,
              "settled records of 4 and 3 points give 4 (weekly 2); unsettled, 0/negative, refused and other arms left out (songs " +
                  std::to_string(e.songs) + ")");
    }
    {
        const UsageEstimate none = usageEstimate(root / "empty", a);
        check(none.from == "none" && !none.fiveHour && !none.weekly, "no record and no arm field: no estimate");
        const Arm planned = arm(root, Json(JsonObject{{"usage_points_per_song", Json(2.5)}}));
        const UsageEstimate e = usageEstimate(root / "empty", planned);
        check(e.from == "arm" && e.fiveHour && *e.fiveHour == 2.5 && e.weekly && *e.weekly == 2.5, "no record: the arm's planned estimate");
        check(planned.label != a.label && planned.json.contains("usage_points_per_song"), "the arm field is pinned in the label");
        for (double bad : {0.0, 0.05, 101.0})
            check(!parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")},
                                            {"usage_points_per_song", Json(bad)}}),
                            root)
                       .ok(),
                  "usage_points_per_song outside 0.1..100 is refused");
    }
    {
        Arm limit = arm(root, Json(JsonObject{{"pause_limit", Json(95)}}));
        UsageEstimate e;
        e.fiveHour = 4;
        e.weekly = 4;
        e.from = "records";
        UsageReading r{93.0, 20.0, 1800000000, "planted"};
        HeadroomRefusal h = usageHeadroom(r, e, limit, 0, 3);
        check(h.code == "factory.usage_headroom_five_hour" && h.state == "paused" &&
                  h.message == "five-hour usage 93% + about 4 points for one song (the largest use of one song so far) would pass the limit 95%; "
                               "cell 3 was not started; nothing was sent",
              "93% + 4 >= 95: paused with the message: " + h.message);
        r.fiveHourPercent = 85;
        check(usageHeadroom(r, e, limit, 0, 3).code.empty(), "85% + 4 < 95: the song may start");
        check(usageHeadroom(r, e, limit, 2, 3).code == "factory.usage_headroom_five_hour", "85% + 4 x 3 (two songs still going) >= 95: refused");
        r.weeklyPercent = 97;
        h = usageHeadroom(r, e, limit, 0, 3);
        check(h.code == "factory.usage_headroom_weekly" && h.state == "stopped", "weekly 97% + 4 >= 100: stopped (weekly first)");
        r.weeklyReported = false;
        check(usageHeadroom(r, e, limit, 0, 3).code.empty(), "weekly not reported: only the five-hour figure is checked");
        check(usageHeadroom(r, UsageEstimate{}, limit, 5, 3).code.empty(), "no estimate: no headroom refusal (the figure check of today)");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_usage_estimate_check: OK\n");
    return failures == 0 ? 0 : 1;
}
