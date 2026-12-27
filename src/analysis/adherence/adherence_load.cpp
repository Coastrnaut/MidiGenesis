// MG-1878: brief adherence by constraint load over many adherence instrument reports (see brief_adherence.h).
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"

namespace mg::analysis {

namespace {

struct Tally {
    int songs = 0;
    int given = 0;
    int passed = 0;
    int allPassed = 0;
};

Json rateOf(int passed, int given) {
    if (given == 0) return Json(nullptr);
    return Json(std::round(static_cast<double>(passed) / given * 1e6) / 1e6);
}

Json tallyJson(const Tally& t) {
    Json j = Json::object();
    j["songs"] = Json(t.songs);
    j["given"] = Json(t.given);
    j["passed"] = Json(t.passed);
    j["songs_all_passed"] = Json(t.allPassed);
    j["rate"] = rateOf(t.passed, t.given);
    return j;
}

}  // namespace

Json adherenceByConstraintLoadJson(const std::vector<Json>& reports) {
    std::map<int, Tally> byLoad;
    Tally total;
    Json songs = Json::array();
    Json skipped = Json::array();
    for (std::size_t i = 0; i < reports.size(); ++i) {
        const Json& r = reports[i];
        if (!r.isObject() || !r["schema"].isString() || r["schema"].asString() != kInstrumentSchema) {
            skipped.push(Json(static_cast<std::int64_t>(i)));
            continue;
        }
        const char* part = r.contains("plan_vs_brief") && r["plan_vs_brief"].isObject() ? "plan_vs_brief" : "score_vs_plan";
        int given = 0, passed = 0;
        if (r[part].isObject()) {
            for (const auto& [name, f] : r[part].asObject()) {
                if (!f.isObject() || !f["given"].isBool() || !f["given"].asBool()) continue;
                ++given;
                if (f["pass"].isBool() && f["pass"].asBool()) ++passed;
            }
        }
        const bool all = given > 0 && passed == given;
        for (Tally* t : {&byLoad[given], &total}) {
            ++t->songs;
            t->given += given;
            t->passed += passed;
            if (all) ++t->allPassed;
        }
        Json s = Json::object();
        s["index"] = Json(static_cast<std::int64_t>(i));
        s["part"] = Json(part);
        s["load"] = Json(given);
        s["passed"] = Json(passed);
        songs.push(std::move(s));
    }
    Json rows = Json::array();
    for (const auto& [load, t] : byLoad) {
        Json row = tallyJson(t);
        row["load"] = Json(load);
        rows.push(std::move(row));
    }
    Json out = Json::object();
    out["schema"] = Json(kAdherenceLoadSchema);
    out["rows"] = std::move(rows);
    out["totals"] = tallyJson(total);
    out["songs"] = std::move(songs);
    out["skipped"] = std::move(skipped);
    out["note"] = Json(
        "descriptive: the share of given fields met at each number of simultaneous constraints; no claim that fewer "
        "constraints make better songs; no verdict changes");
    return out;
}

}  // namespace mg::analysis
