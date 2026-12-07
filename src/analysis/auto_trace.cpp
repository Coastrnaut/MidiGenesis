// MG-922: the E29 trace of an autonomous run (see midigenesis/analysis/auto_trace.h).
#include "midigenesis/analysis/auto_trace.h"

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace mg::analysis {

namespace {

bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

std::string idOf(const Json& c) { return c["id"].isString() ? c["id"].asString() : std::string(); }

bool satisfied(const Json& c) { return c["satisfied"].isBool() && c["satisfied"].asBool(); }

double num(const Json& v) {
    if (v.isInt()) return static_cast<double>(v.asInt());
    if (v.isNumber()) return v.asDouble();
    return 0.0;
}

struct Eval {
    Json row;
    long long hard = 0;
    double negDistance = 0.0;
    std::optional<double> noteShare;
};

Eval summary(const Json& ev) {
    Eval e;
    static const JsonArray kNone;
    const JsonArray& checks = ev["checks"].isArray() ? ev["checks"].asArray() : kNone;
    long long noteN = 0, noteOk = 0;
    std::vector<std::string> noteFailed, failed;
    bool planOk = true;
    for (const auto& c : checks) {
        const std::string id = idOf(c);
        const bool ok = satisfied(c);
        if (id == "brief.key" || startsWith(id, "chord_fit.")) {
            ++noteN;
            noteOk += ok ? 1 : 0;
            if (!ok) noteFailed.push_back(id);
        }
        if (!ok) failed.push_back(id);
        if ((id == "brief.tempo" || id == "brief.metre" || id == "brief.length" || id == "brief.sections") && !ok) planOk = false;
    }
    std::sort(noteFailed.begin(), noteFailed.end());
    std::sort(failed.begin(), failed.end());
    if (noteN > 0) e.noteShare = static_cast<double>(noteOk) / static_cast<double>(noteN);
    e.hard = ev["satisfied_hard"].isInt() ? ev["satisfied_hard"].asInt() : 0;
    e.negDistance = -num(ev["failed_distance"]);
    Json r = Json::object();
    r["revision"] = ev["revision"];
    r["note_share"] = e.noteShare ? Json(*e.noteShare) : Json();
    Json nf = Json::array(), fl = Json::array();
    for (const auto& s : noteFailed) nf.push(s);
    for (const auto& s : failed) fl.push(s);
    r["note_failed"] = nf;
    r["failed"] = fl;
    r["plan_ok"] = planOk;
    Json obj = Json::array();
    obj.push(Json(static_cast<std::int64_t>(e.hard)));
    obj.push(Json(e.negDistance));
    r["objective"] = obj;
    r["guard_flagged"] = ev["guard_flagged"].isBool() && ev["guard_flagged"].asBool();
    e.row = r;
    return e;
}

double shareOf(const Eval* e) { return e && e->noteShare ? *e->noteShare : 0.0; }

// e29 stop_index(trace, ("D",)): patience 2, margin 0.01, cap min(8, n), or the first full share
int stopD(const std::vector<double>& vals) {
    const int n = static_cast<int>(vals.size());
    const int cap = std::min(8, n);
    for (int t = 1; t <= n; ++t) {
        if (vals[static_cast<std::size_t>(t - 1)] == 1.0) return t;
        if (t > 2 && vals[static_cast<std::size_t>(t - 1)] - vals[static_cast<std::size_t>(t - 3)] <= 0.01) return t;
        if (t >= cap) return t;
    }
    return n;
}

}  // namespace

Json autoTrace(const Json& records, int budget) {
    std::vector<Eval> evals;
    if (records.isArray())
        for (const auto& rec : records.asArray()) {
            const Json& step = rec["step"];
            if (step["kind"].isString() && step["kind"].asString() == "check" && step["evaluation"].isObject())
                evals.push_back(summary(step["evaluation"]));
        }
    Json evRows = Json::array();
    for (const auto& e : evals) evRows.push(e.row);
    // best_trace(evals, budget)
    std::vector<const Eval*> best;
    const Eval* b = nullptr;
    for (std::size_t i = 0; i < evals.size() && static_cast<int>(i) < budget; ++i) {
        const Eval& e = evals[i];
        if (!b || std::make_pair(e.hard, e.negDistance) > std::make_pair(b->hard, b->negDistance)) b = &e;
        best.push_back(b);
    }
    while (!best.empty() && static_cast<int>(best.size()) < budget) best.push_back(best.back());
    std::vector<double> vals;
    for (const Eval* e : best) vals.push_back(shareOf(e));
    Json trace = Json::array();
    const int stop = vals.empty() ? 0 : stopD(vals);
    std::optional<int> firstFull;
    double total = 0.0;
    for (std::size_t i = 0; i < vals.size(); ++i) {
        total += vals[i];  // stats.mean: left to right
        if (!firstFull && vals[i] == 1.0) firstFull = static_cast<int>(i + 1);
        Json t = Json::object();
        t["i"] = static_cast<std::int64_t>(i + 1);
        t["best_so_far"] = best[i]->row["revision"];
        t["share"] = vals[i];
        t["stop_rule_fired"] = static_cast<int>(i + 1) == stop;
        trace.push(t);
    }
    Json j = Json::object();
    j["schema"] = kAutoTraceSchema;
    j["budget"] = budget;
    j["evaluations"] = evRows;
    j["trace"] = trace;
    j["anytime_auc"] = vals.empty() ? Json() : Json(total / static_cast<double>(vals.size()));
    j["first_full"] = firstFull ? Json(*firstFull) : Json();
    j["stop_rule"] = "D: patience 2, margin 0.01, at most 8 evaluations, or the first full share";
    j["stop_at"] = vals.empty() ? Json() : Json(stop);
    Json bc = Json::object();
    bc["plan_ok_at_first"] = evals.empty() ? Json() : evals.front().row["plan_ok"];
    j["by_construction"] = bc;
    return j;
}

Json autoTraceCensus(const std::vector<std::pair<long long, Json>>& traces) {
    std::set<double> shares;
    Json rows = Json::array();
    Json firstRevisions;
    for (std::size_t k = 0; k < traces.size(); ++k) {
        const Json& t = traces[k].second;
        Json revisions = Json::array();
        for (const auto& e : t["evaluations"].asArray()) {
            shares.insert(e["note_share"].isNull() ? 0.0 : num(e["note_share"]));
            revisions.push(e["revision"]);
        }
        if (k == 0) firstRevisions = revisions;
        Json r = Json::object();
        r["run"] = static_cast<std::int64_t>(traces[k].first);
        r["evaluations"] = static_cast<std::int64_t>(revisions.size());
        r["label"] = k == 0 ? Json() : Json(revisions.dump() == firstRevisions.dump() ? "by_construction" : "contrast");
        rows.push(r);
    }
    Json sh = Json::array();
    for (double s : shares) sh.push(Json(s));
    Json j = Json::object();
    j["runs"] = rows;
    j["distinct_shares"] = sh;
    j["seed_sensitive"] = shares.size() > 1;
    return j;
}

}  // namespace mg::analysis
