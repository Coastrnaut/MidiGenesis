// MG-3348 core.screen_alerts: Qt-free check of the originality alerts (midigenesis/analysis/screen_alerts.h). A 12-note
// lead screened against itself, a +5 copy and an unrelated line: two alerts in report order, each naming the song and
// reference passages (track, bars, ticks), both features that fired, the reference set (3 labels with provenance), the
// threshold 0.35 uncalibrated and the stage; the unrelated source gives none. A caller threshold is named caller_set;
// a clear report gives no alert but still names the set, threshold and stage; an unlocated passage is said so with its
// reason and never given bars. Planted: 5 alerts each missing one item are refused by checkScreenAlert; an empty, long or
// control-character stage and a non-report are refused. Output is deterministic.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/screen_alerts.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

Composition lead(const std::vector<int>& pitches, const std::vector<Tick>& durations, int shift = 0) {
    Composition c;
    Track t;
    t.name = "lead";
    t.role = TrackRole::Lead;
    Tick at = 0;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(i + 1);
        n.start = at;
        n.duration = durations[i % durations.size()];
        n.pitch = pitches[i] + shift;
        t.notes.push_back(n);
        at += n.duration;
    }
    c.tracks.push_back(t);
    return c;
}

analysis::ScreenSource source(const std::string& label, const std::string& provenance, const Composition& c) {
    return {label, provenance, Json(), analysis::screenLinesOf(c), std::nullopt};
}

const std::vector<int> kPitches = {72, 74, 76, 79, 81, 79, 76, 74, 72, 76, 74, 72};
const std::vector<Tick> kDurations = {240, 240, 480, 240, 240, 480, 480, 240, 240, 240, 240, 480};
}  // namespace

MG_TEST_MAIN(screen_alerts_check) {
    const Composition song = lead(kPitches, kDurations);
    const Composition unrelated = lead({60, 64, 67, 72, 67, 64, 60, 64, 67, 72, 67, 64}, {480});
    const std::vector<analysis::ScreenSource> sources = {source("self", "original", song), source("up a fourth", "approved:fixture", lead(kPitches, kDurations, 5)),
                                                         source("unrelated", "original", unrelated)};
    auto report = analysis::originalityScreenJson(song, sources);
    CHECK(report.ok() && report.value()["outcome"].asString() == "hit");
    auto built = analysis::screenAlertsJson(report.value(), "studio screen");
    CHECK(built.ok());
    const Json& set = built.value();
    std::printf("%s\n", set.dump(1).c_str());
    CHECK(set["schema"].asString() == analysis::kScreenAlertsSchema && set["stage"].asString() == "studio screen");
    CHECK(set["reference_set"]["count"].asInt() == 3 && set["reference_set"]["sources"].asArray()[1]["provenance"].asString() == "approved:fixture");
    CHECK(set["threshold"]["value"].asDouble() == 0.35 && set["threshold"]["status"].asString() == "uncalibrated");
    CHECK(set["statement"].asString() == analysis::kScreenStatement);
    CHECK(set["count"].asInt() == 2 && set["alerts"].size() == 2);
    const auto& a0 = set["alerts"].asArray()[0];
    const auto& a1 = set["alerts"].asArray()[1];
    CHECK(a0["source"].asString() == "self" && a1["source"].asString() == "up a fourth");
    for (const auto* a : {&a0, &a1}) {
        CHECK(analysis::checkScreenAlert(*a).ok());
        CHECK((*a)["song_passage"]["track"].asString() == "lead" && (*a)["reference_passage"]["track"].asString() == "lead");
        CHECK((*a)["song_passage"]["bars"].size() == 2 && (*a)["song_passage"]["start_tick"].asInt() == 0 && (*a)["song_passage"]["end_tick"].asInt() > 0);
        CHECK((*a)["reference_passage"]["source"].asString() == (*a)["source"].asString());
        CHECK((*a)["features"].size() == 2 && (*a)["features"].asArray()[0]["name"].asString() == analysis::kScreenAlertOverlapFeature &&
              (*a)["features"].asArray()[1]["name"].asString() == analysis::kScreenAlertRunFeature);
        CHECK((*a)["reference_set"].size() == 3 && (*a)["stage"].asString() == "studio screen");
        const std::string text = (*a)["text"].asString();
        for (const char* part : {"song lead bars 1-", "matches reference ", "feature: top-line 6-note sequence overlap 1 (at least 0.35) and shared exact run of 12 notes",
                                 "reference set: 3 source(s) (self (original), up a fourth (approved:fixture), unrelated (original))",
                                 "threshold 0.35 (uncalibrated)", "stage studio screen"})
            CHECK(text.find(part) != std::string::npos);
    }
    // Deterministic.
    CHECK(analysis::screenAlertsJson(report.value(), "studio screen").value().dump() == set.dump());

    // Caller threshold; clear report.
    auto caller = analysis::originalityScreenJson(song, sources, 0.9, true);
    CHECK(caller.ok());
    auto ca = analysis::screenAlertsJson(caller.value(), "bundle export");
    CHECK(ca.ok() && ca.value()["threshold"]["status"].asString() == "caller_set" && ca.value()["alerts"].asArray()[0]["text"].asString().find("(caller_set); stage bundle export") != std::string::npos);
    auto clear = analysis::originalityScreenJson(song, {source("unrelated", "original", unrelated)});
    CHECK(clear.ok() && clear.value()["outcome"].asString() == "clear");
    auto cl = analysis::screenAlertsJson(clear.value(), "studio screen");
    CHECK(cl.ok() && cl.value()["count"].asInt() == 0 && cl.value()["reference_set"]["count"].asInt() == 1 && cl.value()["stage"].asString() == "studio screen" &&
          cl.value()["threshold"]["value"].isNumber());

    // An overlap hit whose passage the report did not locate: said so with the reason, no bars.
    Json planted = report.value();
    Json m = planted["matches"].asArray()[0];
    Json p = Json::object();
    p["located"] = false;
    p["reason"] = "no exact shared run";
    m["passage"] = p;
    m["run_hit"] = false;
    Json ms = Json::array();
    ms.push(m);
    planted["matches"] = ms;
    auto un = analysis::screenAlertsJson(planted, "studio screen");
    CHECK(un.ok() && un.value()["count"].asInt() == 1);
    const Json& ua = un.value()["alerts"].asArray()[0];
    CHECK(analysis::checkScreenAlert(ua).ok() && ua["song_passage"]["located"].isBool() && !ua["song_passage"].contains("bars") &&
          ua["passage_reason"].asString() == "no exact shared run" && ua["features"].size() == 1);
    CHECK(ua["text"].asString().find("song lead, passage not located (no exact shared run)") != std::string::npos);

    // Planted incomplete alerts: each missing one of the five items is refused with its code.
    struct Planted {
        const char* code;
        void (*cut)(Json&);
    };
    const Planted cuts[] = {
        {"screen.alert.passage", [](Json& a) { a["song_passage"] = Json(); }},
        {"screen.alert.passage", [](Json& a) { a["reference_passage"]["bars"] = Json(); }},
        {"screen.alert.feature", [](Json& a) { a["features"] = Json::array(); }},
        {"screen.alert.reference_set", [](Json& a) { a["reference_set"] = Json::array(); }},
        {"screen.alert.threshold", [](Json& a) { a["threshold"]["status"] = ""; }},
        {"screen.alert.stage", [](Json& a) { a["stage"] = ""; }},
    };
    int caught = 0;
    for (const auto& c : cuts) {
        Json a = a0;
        c.cut(a);
        const auto st = analysis::checkScreenAlert(a);
        CHECK(!st.ok() && st.error().code == c.code);
        ++caught;
    }
    // Bad stage and a non-report.
    CHECK(analysis::screenAlertsJson(report.value(), "").error().code == "screen.alert.stage");
    CHECK(analysis::screenAlertsJson(report.value(), std::string(65, 's')).error().code == "screen.alert.stage");
    CHECK(analysis::screenAlertsJson(report.value(), "stage\nnext").error().code == "screen.alert.stage");
    CHECK(analysis::screenAlertsJson(Json::object(), "studio screen").error().code == "screen.alert.report");

    std::printf("screen_alerts_check: 2 alerts, %d planted incomplete alerts refused\n", caught);
    std::printf("screen_alerts_check: OK\n");
    return 0;
}
