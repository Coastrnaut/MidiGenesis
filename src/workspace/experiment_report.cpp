// MG-3633 (F24): experiment reporting (see include/midigenesis/workspace/experiment_report.h).
#include "midigenesis/workspace/experiment_report.h"

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/title_memory.h"

namespace mg::exper {

namespace fs = std::filesystem;

namespace {
int rankOf(const std::string& state) {
    if (state == "completed" || state == "refused") return 4;
    if (state == "failed" || state == "timeout") return 3;
    if (state == "skipped") return 2;
    if (state == "alias") return 1;
    return 0;  // pending, running, unresolved, invalid handled apart
}
std::string bucketOf(const std::string& state) {
    if (state == "completed" || state == "refused") return "completed";
    if (state == "failed" || state == "timeout") return "failed";
    if (state == "skipped") return "skipped";
    return "pending";  // pending, running, unresolved
}
Json rate(double count, const std::optional<double>& hours) {
    if (!hours || *hours <= 0) return Json("unknown");
    return Json(count / *hours);
}
}  // namespace

namespace {
// Owner decision 144 (reporting only): accept.py's field names. Never read by a ranking or a verdict.
const char* const kEditKinds[] = {"pitch", "onset", "length", "velocity"};

Json editRow(const std::string& title, const std::string& step, const Json& o) {
    Json row = Json::object();
    row["title"] = title;
    row["step"] = step;
    row["chart_points"] = 100.0 * o["chart_delta"].asDouble();
    row["edit_size"] = o["edit_size"];
    return row;
}

Json editTotal(const std::vector<Json>& rows) {
    Json t = Json::object();
    std::int64_t total = 0;
    double points = 0;
    std::set<std::string> lanes;
    std::map<std::string, std::int64_t> byKind;
    for (const auto& r : rows) {
        const Json& e = r["edit_size"];
        total += e["notes_changed"].asInt();
        points += r["chart_points"].asDouble();
        for (const char* k : kEditKinds) byKind[k] += e[k].asInt();
        if (e["lanes_touched"].isArray())
            for (const auto& l : e["lanes_touched"].asArray()) lanes.insert(l.isString() ? l.asString() : l.dump());
    }
    t["notes_changed"] = total;
    for (const char* k : kEditKinds) t[k] = byKind[k];
    Json lt = Json::array();
    for (const auto& l : lanes) lt.push(l);
    t["lanes_touched"] = lt;
    t["chart_points"] = points;
    t["points_per_100_changes"] = total > 0 ? Json(100.0 * points / static_cast<double>(total)) : Json();
    t["note"] = "decision 144: reporting only; never affects a verdict";
    return t;
}
}  // namespace

Result<Json> buildReport(const ReportInput& in) {
    Json editSteps = Json::array(), editChains = Json::array();
    struct Step {
        std::string state, title;
        bool control = false, cached = false, excluded = false, eligible = false, strict = false, scored = false;
        std::string midi, pair, cause;
    };
    std::map<std::string, Step> distinct;  // title|plan|step -> best state across runs
    std::size_t rawObservations = 0, rawRequests = 0;
    std::set<std::string> titles, plans, credited, proposals, audioQualified;
    std::map<std::string, int> retainedReasons, stops;
    double wall = 0, cpu = 0;
    std::int64_t peakScratch = 0;
    std::optional<double> firstEligible;
    int evaluations = 0, cacheHits = 0, reusedReceipts = 0;
    std::map<std::string, std::set<std::string>> routesByQuestion;
    std::map<std::string, int> reopenByQuestion;
    std::error_code ec;
    for (const auto& ws : in.workspaces) {
        auto result = readJson(ws / "result.json");
        auto run = readJson(ws / "run.json");
        if (!result.ok() || !run.ok()) return Error{"report.workspace", "unreadable run in " + pathToUtf8(ws)};
        const Json& r = result.value();
        const std::string title = r["title"].asString();
        const std::string plan = r["plan_sha256"].asString();
        titles.insert(title);
        plans.insert(title + "|" + plan);
        ++stops[r["stop"].asString()];
        if (r["state"].asString() == "retained") ++retainedReasons[r["stop"].asString()];
        std::map<std::string, bool> cachedStep;
        for (int n = 1; fs::exists(ws / ("metrics-" + std::to_string(n) + ".json"), ec); ++n) {
            auto m = readJson(ws / ("metrics-" + std::to_string(n) + ".json"));
            if (!m.ok()) continue;
            wall += m.value()["wall_seconds"].asDouble();
            cpu += m.value()["cpu_seconds"].asDouble();
            evaluations += static_cast<int>(m.value()["evaluated"].asInt());
            reusedReceipts += static_cast<int>(m.value()["reused_receipts"].asInt());
            if (m.value()["first_eligible_seconds"].isNumber()) {
                const double fe = m.value()["first_eligible_seconds"].asDouble();
                firstEligible = firstEligible ? std::min(*firstEligible, fe) : fe;
            }
            for (const auto& [id, sm] : m.value()["steps"].asObject()) {
                if (sm["cached"].asBool()) { cachedStep[id] = true; ++cacheHits; }
                peakScratch = std::max<std::int64_t>(peakScratch, sm["scratch_bytes"].asInt());
            }
        }
        std::vector<Json> chainRows;
        for (const auto& s : r["steps"].asArray()) {
            if (s["state"].asString() == "completed" && s["observation"]["edit_size"].isObject()) {
                chainRows.push_back(editRow(title, s["id"].asString(), s["observation"]));
                editSteps.push(chainRows.back());
            }
            ++rawRequests;
            Step st;
            st.title = title;
            st.state = s["state"].asString();
            st.control = s["control"].asBool();
            const Json& o = s["observation"];
            if (o.isObject()) {
                ++rawObservations;
                st.scored = o["scored"].asBool();
                st.excluded = o["measurement_excluded"].asBool();
                st.eligible = o["eligible"].asBool();
                st.strict = o["strict"].asBool() && o["chart"].asDouble() > 0.90 && o["chart_delta"].asDouble() > 1e-9 &&
                            o["midi_delta"].asDouble() > 1e-9;
                st.midi = o["midi_sha256"].asString();
                if (st.scored) st.pair = o["chart"].dump() + "/" + o["midi"].dump();
                st.cause = o["cause"].asString();
            } else {
                st.cause = s["reason"].asString();
            }
            st.cached = cachedStep[s["id"].asString()];
            const std::string key = title + "|" + plan + "|" + s["id"].asString();
            auto it = distinct.find(key);
            if (st.state == "invalid") {
                if (it == distinct.end()) distinct[key] = st;
                continue;
            }
            if (it == distinct.end() || it->second.state == "invalid" || rankOf(st.state) > rankOf(it->second.state)) {
                const bool wasCached = it != distinct.end() && it->second.cached;
                distinct[key] = st;
                if (wasCached) distinct[key].cached = true;
            } else if (st.cached) {
                it->second.cached = true;
            }
        }
        if (!chainRows.empty()) {
            Json chain = Json::object();
            chain["title"] = title;
            chain["plan_sha256"] = plan;
            chain["workspace"] = pathToUtf8(ws.filename());
            chain["edit_size_total"] = editTotal(chainRows);
            editChains.push(chain);
        }
        if (fs::exists(ws / "proposal.json", ec)) proposals.insert(title);
        if (fs::exists(ws / "credit.json", ec)) {
            auto c = readJson(ws / "credit.json");
            if (c.ok()) {
                credited.insert(title);
                const std::string snd = c.value()["sound"].asString();
                if (snd == "pass" || snd == "not_required") audioQualified.insert(title);
            }
        }
        const std::string route = run.value()["route"].asString();
        if (!route.empty()) {
            auto planJ = readJson(ws / "plan.json");
            const std::string q = planJ.ok() ? memory::questionKey(planJ.value()["question"].asString()) : std::string();
            routesByQuestion[title + "|" + q].insert(route);
            if (run.value()["memory_as"].asString() == "reopen") ++reopenByQuestion[title + "|" + q];
        }
    }

    // ---- request partitions (over distinct requests; repeats are reported separately)
    int preflight = 0, aliases = 0, unique = 0;
    std::map<std::string, int> part{{"completed", 0}, {"failed", 0}, {"skipped", 0}, {"pending", 0}};
    int primary = 0, diagnostic = 0, cached = 0, excluded = 0, refused = 0, eligible = 0, strict = 0, computed = 0;
    std::set<std::string> midis, pairs, causes;
    for (const auto& [key, st] : distinct) {
        if (st.state == "invalid") { ++preflight; continue; }
        if (st.state == "alias") { ++aliases; continue; }
        ++unique;
        ++part[bucketOf(st.state)];
        (st.control ? diagnostic : primary) += 1;
        cached += st.cached;
        if (st.state == "refused") ++refused;
        if (st.scored && st.state == "completed") {
            ++computed;
            if (st.excluded) ++excluded;
            midis.insert(st.midi);
            pairs.insert(st.pair);
        }
        eligible += st.eligible;
        strict += st.strict;
        if (!st.cause.empty()) causes.insert(st.cause);
    }
    if (part["completed"] + part["failed"] + part["skipped"] + part["pending"] != unique ||
        preflight + aliases + unique != static_cast<int>(distinct.size()))
        return Error{"report.partition", "the request partitions do not add up"};

    Json out = Json::object();
    out["schema"] = "mg.experiment.report/1";
    Json req = Json::object();
    req["raw_request_rows"] = static_cast<std::int64_t>(rawRequests);
    req["distinct_requests"] = static_cast<std::int64_t>(distinct.size());
    req["correlated_repeats"] = static_cast<std::int64_t>(rawRequests - distinct.size());
    req["preflight_rejected"] = preflight;
    req["aliases"] = aliases;
    req["unique"] = unique;
    Json up = Json::object();
    for (const auto& [k, v] : part) up[k] = v;
    req["unique_by_state"] = up;
    req["primary"] = primary;
    req["diagnostic"] = diagnostic;
    req["source"] = "result.json steps, merged by title, plan and step id";
    out["requests"] = req;
    Json attr = Json::object();
    attr["note"] = "overlapping attributes of the unique requests, never extra states";
    attr["cache_reused"] = cached;
    attr["measurement_excluded"] = excluded;
    attr["refused"] = refused;
    attr["eligible"] = eligible;
    attr["strict"] = strict;
    attr["computed_choices"] = computed;
    attr["comparable"] = computed - excluded;
    out["attributes"] = attr;
    Json den = Json::object();
    den["raw_observations"] = static_cast<std::int64_t>(rawObservations);
    den["distinct_credited_midi"] = static_cast<std::int64_t>(midis.size());
    den["distinct_score_pairs"] = static_cast<std::int64_t>(pairs.size());
    den["independent_causes"] = static_cast<std::int64_t>(causes.size());
    den["unique_qualifying_titles"] = static_cast<std::int64_t>(credited.size());
    out["denominators"] = den;

    std::set<std::string> fresh;
    for (const auto& t : credited)
        if (!in.startingStrict.count(t)) fresh.insert(t);
    int entering = static_cast<int>(fresh.size()), leaving = 0;
    Json tr = Json::object();
    std::map<std::string, int> kinds;
    Json missing = Json::array();
    for (const auto& t : in.transitions) {
        ++kinds[t.kind];
        if (t.kind == "left") ++leaving;
        if (t.evidence.empty()) missing.push(t.title + " " + t.kind);
    }
    for (const auto& k : {"rotated", "unresolved", "reopened", "entered", "left"}) tr[k] = kinds[k];
    tr["without_evidence"] = missing;
    Json ti = Json::object();
    ti["unique_titles"] = static_cast<std::int64_t>(titles.size());
    ti["distinct_plans"] = static_cast<std::int64_t>(plans.size());
    ti["first_time_strict"] = static_cast<std::int64_t>(fresh.size());
    ti["entering_qualification"] = entering;
    ti["leaving_qualification"] = leaving;
    ti["verified_private_selections"] = static_cast<std::int64_t>(proposals.size());
    ti["audio_qualified"] = static_cast<std::int64_t>(audioQualified.size());
    ti["installations"] = 0;
    ti["installations_source"] = "the controller never installs; installations are recorded by the owner";
    ti["transitions"] = tr;
    Json retained = Json::object();
    for (const auto& [k, v] : retainedReasons) retained[k] = v;
    ti["retained_reasons"] = retained;
    out["titles"] = ti;

    Json rates = Json::object();
    const double nNew = static_cast<double>(fresh.size());
    rates["first_time_strict_per_engineer_hour"] = rate(nNew, in.engineerHours);
    rates["first_time_strict_per_elapsed_hour"] = rate(nNew, in.elapsedHours);
    if (!in.engineerHours || !in.elapsedHours) rates["forecast"] = "withheld: a denominator is unknown";
    else if (nNew == 0) rates["forecast"] = "withheld: the rate of new strict titles is zero";
    else if (!in.qaHours) rates["forecast"] = "withheld: no separate QA estimate";
    else {
        const double remaining = 200.0 - static_cast<double>(in.startingStrict.size()) - nNew;
        rates["forecast"] = "measured rate only; remaining titles " + std::to_string(static_cast<int>(remaining));
        rates["remaining_elapsed_hours_at_measured_rate"] = remaining / (nNew / *in.elapsedHours);
    }
    rates["note"] = "never derived from evaluations per second";
    out["rates"] = rates;

    Json res = Json::object();
    res["evaluations"] = evaluations;
    res["cache_hits"] = cacheHits;
    res["fresh_evaluations"] = evaluations - cacheHits;
    res["reused_receipts"] = reusedReceipts;
    res["cache_rate"] = evaluations > 0 ? Json(static_cast<double>(cacheHits) / evaluations) : Json("unknown");
    res["wall_seconds"] = wall;
    res["cpu_seconds"] = cpu;
    res["peak_step_scratch_bytes"] = peakScratch;
    res["first_eligible_seconds"] = firstEligible ? Json(*firstEligible) : Json("unknown");
    res["qa_hours"] = in.qaHours ? Json(*in.qaHours) : Json("unknown");
    res["source"] = "metrics-<n>.json of each workspace";
    out["resources"] = res;

    // The same question charged twice: two routes for one title and question without a documented reopening.
    Json twice = Json::array();
    for (const auto& [q, routes] : routesByQuestion)
        if (static_cast<int>(routes.size()) > 1 + reopenByQuestion[q]) twice.push(q);
    out["charged_twice"] = twice;
    Json edit = Json::object();
    edit["steps"] = editSteps;
    edit["chains"] = editChains;
    edit["note"] = "decision 144: reporting only; never read by a ranking, a proposal or a verdict";
    out["edit_size"] = edit;
    Json stopJ = Json::object();
    for (const auto& [k, v] : stops) stopJ[k] = v;
    out["stops"] = stopJ;
    return out;
}

}  // namespace mg::exper
