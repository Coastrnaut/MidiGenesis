// E08 kill-and-recover over real histories (MG-773, R6-026; migrated by MG-945, Round 7 M6): the scripts, kill moments
// and analysis of scripts/experiments/e08/analysis.py up to the R7 rewrite, ported literally.
//
// `entry step --step calibration-scripts` gives the calibration histories (song and the fixed four steps), `entry step
// --step history-scripts` the medians of the completed calibration durations and, per history, the seeded script
// (random.Random(SEED + h): op and song per step, the stopped step and the stop fraction) with its kill moment
// (fraction x median of the stopped operation). The step list keeps the kill-and-recover loop (the next call depends on
// the previous reply): it lists every call with its role, op, step and timeout, and every time.perf_counter() reading
// at the old points in steps.json `clock`. This file walks those recorded calls as the old run_history did: acceptance
// and heads, the stopped call, the recovery (reopen tries, read-back of every accepted revision, the head of the
// stopped branch), exclusions, histories.json and the result (Wilson interval, one-sided exact binomial p against
// 0.01, rule of three when no history lost a revision, the binomial MDE). Every constant below is the one source (B1).
#include "entry.h"
#include "m6common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/py_random.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m6::Call;
using Rng = mg::analysis::pyrandom::PyRandom;

const char* const kRawNotRepresentable =
    "binomial rate of histories with a lost or corrupted revision against 0.01 (exact one-sided binomial "
    "test, rule of three); no paired units";
const char* const kOps[] = {"commit", "branch_commit", "merge"};

struct Script {
    std::string song;
    std::vector<std::pair<std::string, std::string>> steps;  // (op, song)
    std::int64_t stopAt = 0;
    double frac = 0;
};

Script script(const EntryInput& in, std::int64_t seed, std::int64_t h) {
    const auto songs = m6::strList(in.c("ALL_SONGS"));
    const auto nSteps = in.c("STEPS").asInt();
    Rng rng(static_cast<std::uint64_t>(seed));
    Script s;
    bool draft = false;
    for (std::int64_t i = 0; i < nSteps; ++i) {
        std::string op = kOps[rng.randrange(3)];
        if (op == "merge" && !draft) op = "commit";
        draft = (draft || op == "branch_commit") && op != "merge";
        s.steps.emplace_back(op, songs[rng.randrange(songs.size())]);
    }
    s.song = songs[static_cast<std::size_t>(h % 24)];
    s.stopAt = static_cast<std::int64_t>(rng.randrange(static_cast<std::uint64_t>(nSteps))) + 1;
    s.frac = rng.random();
    return s;
}

Json stepsJson(const std::vector<std::pair<std::string, std::string>>& steps) {
    Json a = Json::array();
    for (const auto& [op, song] : steps) {
        Json p = Json::array();
        p.push(Json(op));
        p.push(Json(song));
        a.push(p);
    }
    return a;
}

std::string idOf(const char* prefix, std::int64_t n, int width) {
    char b[32];
    std::snprintf(b, sizeof b, "%s%0*lld", prefix, width, static_cast<long long>(n));
    return b;
}

Json stepCalibration(const EntryInput& in) {
    const auto songs = m6::strList(in.c("ALL_SONGS"));
    const auto calSeed = in.c("CAL_SEED").asInt();
    Json rows = Json::array();
    for (std::int64_t k = 0; k < in.c("N_CALIBRATION").asInt(); ++k) {
        const Script s = script(in, calSeed + k, k);
        Rng other(static_cast<std::uint64_t>(calSeed + k));
        const std::string o = songs[other.randrange(songs.size())];
        Json r = Json::object();
        r["id"] = Json(idOf("c", k, 2));
        r["seed"] = Json(calSeed + k);
        r["song"] = Json(s.song);
        r["steps"] = stepsJson({{"branch_commit", s.song}, {"merge", s.song}, {"commit", o}, {"branch_commit", s.song}});
        rows.push(r);
    }
    Json out = Json::object();
    out["histories"] = rows;
    return out;
}

// The listing's argv words a role must start with (after `midigenesis_ws studio`).
bool argvFits(const std::string& role, const std::string& op, const Json& argv) {
    auto w = [&](std::size_t i) { return argv.isArray() && argv.size() > i ? argv.asArray()[i].asString() : ""; };
    if (role == "info" || role == "reopen") return w(2) == "info";
    if (role == "accept_show" || role == "readback" || role == "head") return w(2) == "revision" && w(3) == "show";
    if (role == "branch_create") return w(2) == "branch" && w(3) == "create";
    if (role == "step" || role == "stop")
        return op == "merge" ? (w(2) == "branch" && w(3) == "merge") : (w(2) == "plan" && w(3) == "apply");
    return false;
}

struct Walker {
    const EntryInput& in;
    EntryOutput& out;
    m6::Reader rd;
    std::vector<double> clock;

    struct Reply {
        Call c;
        Json env;  // the envelope or {} (old `env or {}`)
        double dt = 0;
        std::int64_t code() const { return c.code(); }
        bool none() const { return c.timeout(); }
        Json codeJson() const { return c.timeout() ? Json() : Json(c.code()); }
    };

    Walker(const EntryInput& i, EntryOutput& o) : in(i), out(o), rd{i, o} {
        for (const auto& t : needArray(i.steps, "clock", "", "steps.json").asArray()) clock.push_back(t.asDouble());
    }

    double at(const Json& idx) const {
        if (!idx.isInt() || idx.asInt() < 0 || static_cast<std::size_t>(idx.asInt()) >= clock.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json clock index out of range");
        return clock[static_cast<std::size_t>(idx.asInt())];
    }

    // The next listed call of a history, which must have the given role; a refused read is a technical failure that
    // fails the run (the old script had the reply in memory).
    Reply next(const Json& calls, std::size_t& pos, const std::string& role, const std::string& op = "") {
        if (!calls.isArray() || pos >= calls.size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json: no " + role + " call listed");
        const Json& e = calls.asArray()[pos++];
        if (!e["role"].isString() || e["role"].asString() != role)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json: call " + e["call"].dump() + " is " + e["role"].dump() + ", the old flow makes " +
                                    role);
        Reply r;
        r.c = rd.call(e["call"]);
        if (!r.c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + r.c.refused, role + " call: " + r.c.refused + " " + r.c.path);
        const Json* ln = in.recorded->lineOfCall(e["call"].asInt());
        if (!ln || !argvFits(role, op, (*ln)["argv"]))
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json: call " + e["call"].dump() +
                                                                              " does not match its role " + role);
        r.env = r.c.env && r.c.env->isObject() ? *r.c.env : Json::object();
        const Json& ci = e["clock"];
        r.dt = at(Json(ci.asInt() + 1)) - at(ci);
        return r;
    }

    // `env.get("revision")` of an exit-0 envelope: required (written on every envelope, null kept).
    Json revisionOf(const Reply& r) const {
        if (!r.c.env) return Json();
        return need(*r.c.env, "revision", "", r.c.path);
    }

    struct Show {
        Json content, score, revision, parents;
    };
    Show showOf(const Reply& r) const {
        Show s;
        if (r.none() || r.code() != 0 || !r.c.env) return s;
        const Json& res = needObject(*r.c.env, "result", "", r.c.path);
        s.content = need(res, "content_hash", "result", r.c.path);
        s.score = need(res, "score_hash", "result", r.c.path);
        s.revision = need(res, "revision", "result", r.c.path);
        s.parents = need(res, "parents", "result", r.c.path);
        return s;
    }
};

struct History {
    Json main, draft;
    Json accepted = Json::array();
};

std::string exitStr(const Json& code) { return code.isNull() ? "None" : std::to_string(code.asInt()); }

// The old History.after: an accepted revision is read back once (`accept_show`).
std::string after(Walker& w, History& h, const Json& calls, std::size_t& pos, const std::string& op,
                  const Walker::Reply& r) {
    if (!r.none() && r.code() == 0) {
        const Json rev = w.revisionOf(r);
        if (m6::truthy(rev)) {
            const auto show = w.showOf(w.next(calls, pos, "accept_show"));
            Json a = Json::object();
            a["op"] = Json(op);
            a["revision"] = rev;
            a["content_hash"] = show.content;
            a["score_hash"] = show.score;
            h.accepted.push(a);
            if (op == "branch_commit") h.draft = rev;
            else h.main = rev;
            return "accepted";
        }
    }
    return "refused exit " + exitStr(r.codeJson());
}

// start(): the workspace import (a runner setup attempt) and `info`; "" or the failure reason.
std::string start(Walker& w, History& h, const Json& row, const Json& calls, std::size_t& pos) {
    const Json& imp = need(row, "import_exit", "", "steps.json");
    if (!(imp.isInt() && imp.asInt() == 0)) return "import exit " + (imp.isInt() ? std::to_string(imp.asInt()) : "None");
    const auto r = w.next(calls, pos, "info");
    if (r.none() || r.code() != 0 || !m6::truthy(w.revisionOf(r))) return "info exit " + exitStr(r.codeJson());
    after(w, h, calls, pos, "commit", r);
    return "";
}

std::string prepare(Walker& w, History& h, const std::string& op, const Json& calls, std::size_t& pos) {
    if (op == "branch_commit" && h.draft.isNull()) {
        const auto r = w.next(calls, pos, "branch_create");
        if (r.none() || r.code() != 0) return "branch create exit " + exitStr(r.codeJson());
        h.draft = h.main;
    }
    return "";
}

std::pair<std::map<std::string, Json>, std::map<std::string, std::int64_t>> calibrate(Walker& w) {
    std::map<std::string, std::vector<double>> durations;
    for (const char* op : kOps) durations[op];
    const Json& rows = needArray(w.in.steps, "calibration", "", "steps.json");
    const Json plan = stepCalibration(w.in)["histories"];
    if (rows.size() != plan.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json calibration does not match N_CALIBRATION");
    for (std::size_t k = 0; k < rows.size(); ++k) {
        const Json& row = rows.asArray()[k];
        const Json& calls = row["calls"];
        std::size_t pos = 0;
        History h;
        if (!start(w, h, row, calls, pos).empty()) continue;
        std::int64_t i = 0;
        for (const auto& st : plan.asArray()[k]["steps"].asArray()) {
            ++i;
            const std::string op = st.asArray()[0].asString();
            if (!prepare(w, h, op, calls, pos).empty()) break;
            const auto r = w.next(calls, pos, "step", op);
            if (!r.none() && r.code() == 0) durations[op].push_back(r.dt);
            after(w, h, calls, pos, op, r);
        }
        (void)i;
    }
    std::map<std::string, Json> d;
    std::map<std::string, std::int64_t> n;
    for (const char* op : kOps) {
        auto v = durations[op];
        n[op] = static_cast<std::int64_t>(v.size());
        if (v.empty()) {
            d[op] = Json();
            continue;
        }
        std::sort(v.begin(), v.end());
        const std::size_t m = v.size();
        d[op] = Json(m % 2 ? v[m / 2] : (v[m / 2 - 1] + v[m / 2]) / 2);
    }
    return {d, n};
}

Json opMap(const std::map<std::string, Json>& m) {
    Json o = Json::object();
    for (const auto& [k, v] : m) o[k] = v;
    return o;
}

Json stepHistories(const EntryInput& in) {
    EntryOutput scratch;
    Walker w(in, scratch);
    const auto [d, n] = calibrate(w);
    Json out = Json::object();
    out["median_s"] = opMap(d);
    Json nj = Json::object();
    for (const auto& [k, v] : n) nj[k] = Json(v);
    out["n"] = nj;
    bool complete = true;
    for (const auto& [k, v] : d) complete = complete && !v.isNull();
    out["calibration_complete"] = Json(complete);
    Json rows = Json::array();
    if (complete)
        for (std::int64_t h = 0; h < in.c("N_HISTORIES").asInt(); ++h) {
            const Script s = script(in, in.c("SEED").asInt() + h, h);
            const std::string op = s.steps[static_cast<std::size_t>(s.stopAt - 1)].first;
            Json r = Json::object();
            r["id"] = Json(idOf("h", h, 4));
            r["seed"] = Json(in.c("SEED").asInt() + h);
            r["song"] = Json(s.song);
            r["steps"] = stepsJson(s.steps);
            r["stop_at"] = Json(s.stopAt);
            r["op"] = Json(op);
            r["moment_s"] = Json(s.frac * d.at(op).asDouble());
            rows.push(r);
        }
    out["histories"] = rows;
    return out;
}

// The old recover(): {"excluded": reason} or the recovery record.
Json recover(Walker& w, History& h, const Json& row, const Json& calls, std::size_t& pos, const std::string& op,
             const Json& pre) {
    const double t0 = w.at(need(row, "recover_clock", "", "steps.json"));
    Json reopen, err;
    std::int64_t attempt = 0;
    const auto retries = w.in.c("RETRIES").asInt();
    for (attempt = 0; attempt < retries; ++attempt) {
        const auto r = w.next(calls, pos, "reopen");
        if (!r.none() && r.code() == 0) {
            reopen = Json(w.at(need(row, "reopen_clock", "", "steps.json")) - t0);
            break;
        }
        if (r.c.crashed()) {
            Json x = Json::object();
            x["excluded"] = Json(r.c.failReason());
            return x;
        }
        err = r.c.errorCode();
    }
    Json rec = Json::object();
    rec["reopen_s"] = reopen;
    rec["tries"] = Json(std::min(attempt, retries - 1) + 1);
    Json lost = Json::array();
    if (reopen.isNull()) {
        for (const auto& a : h.accepted.asArray()) {
            Json l = Json::object();
            l["revision"] = a["revision"];
            l["reason"] = Json("never reopened (" + m6::pyStr(err) + ")");
            lost.push(l);
        }
        rec["lost"] = lost;
        rec["state"] = Json(m6::truthy(err) ? "detected" : "undetected");
        return rec;
    }
    for (const auto& a : h.accepted.asArray()) {
        const auto r = w.next(calls, pos, "readback");
        if (r.none() || r.code() != 0) {
            Json l = Json::object();
            l["revision"] = a["revision"];
            l["reason"] = Json("unreadable exit " + exitStr(r.codeJson()));
            lost.push(l);
            continue;
        }
        const auto s = w.showOf(r);
        if (!m6::pyEq(s.content, a["content_hash"]) || !m6::pyEq(s.score, a["score_hash"])) {
            Json l = Json::object();
            l["revision"] = a["revision"];
            l["reason"] = Json("hash changed");
            lost.push(l);
        }
    }
    rec["lost"] = lost;
    const auto r = w.next(calls, pos, "head");
    const bool ok = !r.none() && r.code() == 0;
    const auto s = w.showOf(r);
    bool inParents = false;
    if (ok && s.parents.isArray())
        for (const auto& p : s.parents.asArray()) inParents = inParents || m6::pyEq(p, pre);
    if (ok && m6::pyEq(s.revision, pre)) rec["state"] = Json("consistent");
    else if (ok && inParents) rec["state"] = Json("consistent");
    else if (!ok && m6::truthy(r.c.errorCode())) rec["state"] = Json("detected");
    else rec["state"] = Json("undetected");
    (void)op;
    return rec;
}

Json runHistory(Walker& w, const Json& plan, const Json& row) {
    const Json& calls = row["calls"];
    std::size_t pos = 0;
    Json out = Json::object();
    out["id"] = plan["id"];
    out["seed"] = plan["seed"];
    out["song"] = plan["song"];
    out["steps"] = Json::array();
    out["stop"] = Json();
    out["recovery"] = Json();
    const std::string id = plan["id"].asString();
    History h;
    auto excluded = [&](const std::string& unit, const std::string& reason) {
        w.rd.exclude(unit, reason);
        out["excluded"] = Json(reason);
        return out;
    };
    const std::string failed = start(w, h, row, calls, pos);
    if (!failed.empty()) return excluded(id, failed);
    std::int64_t i = 0;
    for (const auto& st : plan["steps"].asArray()) {
        ++i;
        const std::string op = st.asArray()[0].asString();
        const Json song = st.asArray()[1];
        const std::string pf = prepare(w, h, op, calls, pos);
        if (!pf.empty()) return excluded(id, pf);
        if (i == plan["stop_at"].asInt()) {
            const Json pre = op == "branch_commit" ? h.draft : h.main;
            const Json moment = plan["moment_s"];
            const auto r = w.next(calls, pos, "stop", op);
            const Json& listed = calls.asArray()[pos - 1]["timeout"];
            if (!listed.isNumber() || listed.asDouble() != moment.asDouble())
                throw EvidenceError(kExitValidation, "entry.validation.steps", id + ": the stopped call's timeout is not "
                                                                                    "the kill moment");
            const bool killed = r.none();
            Json stop = Json::object();
            stop["step"] = Json(i);
            stop["op"] = Json(op);
            stop["moment_s"] = moment;
            stop["killed"] = Json(killed);
            out["stop"] = stop;
            if (!killed) {
                Json s = Json::object();
                s["op"] = Json(op);
                s["song"] = song;
                s["result"] = Json(after(w, h, calls, pos, op, r));
                s["duration_s"] = Json(r.dt);
                out["steps"].push(s);
            }
            Json rec = recover(w, h, row, calls, pos, op, pre);
            if (rec.contains("excluded")) return excluded(id + "|recovery", rec["excluded"].asString());
            if (!killed) rec["state"] = Json();
            out["recovery"] = rec;
            break;
        }
        const auto r = w.next(calls, pos, "step", op);
        if (r.c.crashed()) return excluded(id, r.c.failReason());
        Json s = Json::object();
        s["op"] = Json(op);
        s["song"] = song;
        s["result"] = Json(after(w, h, calls, pos, op, r));
        s["duration_s"] = Json(r.dt);
        out["steps"].push(s);
    }
    if (pos != calls.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", id + ": calls listed after the old flow ended "
                                                                            "(no resend after a stop)");
    out["accepted"] = h.accepted;
    return out;
}

std::string pyList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", '" : "'") + v[i] + "'";
    return s + "]";
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Walker w(in, out);
    const double p0 = in.c("P0").asDouble();
    const auto nHist = in.c("N_HISTORIES").asInt();
    const Call catalog = w.rd.callOrRefuse(in.steps["catalog_call"], "studio --help");
    const auto ids = m6::catalogIds(catalog);
    std::vector<std::string> missing;
    for (const auto& c : m6::strList(in.c("NEEDED")))
        if (!ids.count(c)) missing.push_back(c);
    if (!in.steps["has_workspace_import"].asBool(true)) missing.push_back("workspace_import");
    if (!missing.empty()) {
        std::string joined;
        for (const auto& m : missing) joined += (joined.empty() ? "" : ", ") + m;
        std::string first = missing[0];
        std::replace(first.begin(), first.end(), ' ', '_');
        Json cov = Json::object();
        cov["unit"] = Json(std::to_string(nHist) + " histories");
        cov["status"] = Json("no_" + first);
        Json covs = Json::array();
        covs.push(cov);
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("missing " + joined + " (studio catalog or runner)");
        out.result["coverage"] = covs;
        return out;
    }
    const auto [d, calN] = calibrate(w);
    std::vector<std::string> none;
    for (const auto& [op, v] : d)
        if (v.isNull()) none.push_back(op);
    if (!none.empty()) {
        // dict order of the old `d` (OPS order)
        std::vector<std::string> ordered;
        for (const char* op : kOps)
            if (d.at(op).isNull()) ordered.push_back(op);
        Json cov = Json::array();
        for (const char* op : kOps) {
            Json c = Json::object();
            c["unit"] = Json(op);
            c["status"] = Json(std::to_string(calN.at(op)) + " calibration durations");
            cov.push(c);
        }
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("calibration observed no completed " + pyList(ordered));
        out.result["coverage"] = cov;
        return out;
    }
    const Json plan = stepHistories(in)["histories"];
    const Json& listed = needArray(in.steps, "histories", "", "steps.json");
    if (listed.size() != plan.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json histories do not match N_HISTORIES");
    std::vector<Json> rows;
    for (std::size_t k = 0; k < plan.size(); ++k) {
        if (!(listed.asArray()[k]["id"] == plan.asArray()[k]["id"]))
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json history order differs");
        rows.push_back(runHistory(w, plan.asArray()[k], listed.asArray()[k]));
    }
    Json hj = Json::object();
    hj["calibration_median_s"] = opMap(d);
    Json rj = Json::array();
    for (const auto& r : rows) rj.push(r);
    hj["histories"] = rj;
    writeRunJson(in, out, "histories.json", hj);

    std::vector<const Json*> seen, killed, lostRows;
    for (const auto& r : rows)
        if (!r.contains("excluded")) seen.push_back(&r);
    for (const Json* r : seen) {
        if ((*r)["stop"]["killed"].asBool()) killed.push_back(r);
        if ((*r)["recovery"]["lost"].size()) lostRows.push_back(r);
    }
    std::vector<std::string> states;
    std::vector<double> times;
    Json undetected = Json::array();
    for (const Json* r : killed) {
        states.push_back((*r)["recovery"]["state"].asString());
        if (!(*r)["recovery"]["reopen_s"].isNull()) times.push_back((*r)["recovery"]["reopen_s"].asDouble());
        if ((*r)["recovery"]["state"].asString() == "undetected") undetected.push((*r)["id"]);
    }
    std::sort(times.begin(), times.end());
    auto count = [&](const char* s) { return static_cast<std::int64_t>(std::count(states.begin(), states.end(), s)); };
    Json rt = Json::object();
    rt["n"] = Json(static_cast<std::int64_t>(times.size()));
    if (times.empty()) {
        rt["median"] = Json();
        rt["p95"] = Json();
    } else {
        const std::size_t m = times.size();
        rt["median"] = Json(m % 2 ? times[m / 2] : (times[m / 2 - 1] + times[m / 2]) / 2);
        const auto idx = static_cast<std::int64_t>(std::ceil(0.95 * static_cast<double>(m))) - 1;
        rt["p95"] = Json(times[static_cast<std::size_t>(std::min<std::int64_t>(static_cast<std::int64_t>(m) - 1, idx))]);
    }
    Json pw = Json::object();
    const auto realStops = static_cast<std::int64_t>(states.size());
    pw["real_stops"] = Json(realStops);
    pw["consistent"] = Json(count("consistent"));
    pw["detected"] = Json(count("detected"));
    pw["undetected"] = Json(count("undetected"));
    if (realStops) {
        const auto good = count("consistent") + count("detected");
        pw["rate"] = Json(static_cast<double>(good) / static_cast<double>(realStops));
        const auto [lo, hi] = xs::wilson(good, realStops);
        Json wl = Json::array();
        wl.push(Json(lo));
        wl.push(Json(hi));
        pw["wilson"] = wl;
    } else {
        pw["rate"] = Json();
        pw["wilson"] = Json();
    }
    pw["undetected_histories"] = undetected;
    Json mk = Json::object();
    mk["k"] = Json(static_cast<std::int64_t>(seen.size() - killed.size()));
    mk["n"] = Json(static_cast<std::int64_t>(seen.size()));
    Json sbo = Json::object();
    for (const char* op : kOps) {
        std::int64_t c = 0;
        for (const Json* r : seen) c += (*r)["stop"]["op"].asString() == op;
        sbo[op] = Json(c);
    }
    Json cal = Json::object();
    cal["median_s"] = opMap(d);
    Json cn = Json::object();
    for (const auto& [k, v] : calN) cn[k] = Json(v);
    cal["n"] = cn;
    Json secondary = Json::object();
    secondary["recovery_time_s"] = rt;
    secondary["partial_write"] = pw;
    secondary["missed_kills"] = mk;
    secondary["stops_by_op"] = sbo;
    secondary["calibration"] = cal;
    secondary["not_scripted"] = in.c("NOT_SCRIPTED");
    if (seen.empty()) {
        Json cov = Json::array();
        for (const auto& r : rows) {
            Json c = Json::object();
            c["unit"] = r["id"];
            c["status"] = r["excluded"];
            cov.push(c);
        }
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no history observed");
        out.result["coverage"] = cov;
        out.result["secondary"] = secondary;
        return out;
    }
    const auto k = static_cast<std::int64_t>(lostRows.size()), n = static_cast<std::int64_t>(seen.size());
    const auto [lo, hi] = xs::wilson(k, n);
    const double p = xs::binomialExact(k, n, p0)["p_less"].asDouble();
    std::int64_t lossCount = 0;
    Json lost = Json::array();
    for (const Json* r : lostRows)
        for (const auto& x : (*r)["recovery"]["lost"].asArray()) {
            Json l = x;
            l["history"] = (*r)["id"];
            lost.push(l);
        }
    for (const Json* r : seen) lossCount += static_cast<std::int64_t>((*r)["recovery"]["lost"].size());
    const bool support = p < 0.05 && lossCount == 0;
    const std::string outcome = support ? "support" : lossCount ? "contrary" : "null";
    Json primary = Json::object();
    primary["metric"] = Json("histories with a lost or corrupted accepted revision after one stop");
    primary["estimate"] = Json(static_cast<double>(k) / static_cast<double>(n));
    primary["k"] = Json(k);
    primary["n"] = Json(n);
    primary["loss_count"] = Json(lossCount);
    Json iv = Json::array();
    iv.push(Json(lo));
    iv.push(Json(hi));
    primary["interval"] = iv;
    primary["interval_method"] = Json("wilson_ci");
    primary["p_raw"] = Json(p);
    primary["test"] = Json("exact_binomial one-sided (H1: rate < 0.01)");
    primary["p0"] = Json(p0);
    primary["support_raw"] = Json(support);
    primary["mde"] = m6::numOrNull(xs::binomialMde(n, p0));
    primary["rule_of_three"] = k == 0 ? xs::ruleOfThree(k, n)["upper"] : Json();
    primary["lost"] = lost;
    out.result["outcome"] = Json(outcome);
    out.result["primary"] = primary;
    out.result["secondary"] = secondary;
    if (outcome == "contrary")
        out.result["reason"] = Json(std::to_string(lossCount) + " accepted revision(s) lost in " + std::to_string(k) +
                                    " of " + std::to_string(n) + " histories");
    return out;
}

}  // namespace

EntryDef e08Entry() {
    EntryDef e;
    e.id = "E08";
    e.summary = "kill-and-recover over real histories: one stop per history, every accepted revision read back (MG-773)";
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        songs.push(Json(b));
    }
    Json ops = Json::array();
    for (const char* o : kOps) ops.push(Json(o));
    e.constants = {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"ALL_SONGS", songs, false},
        {"OPS", ops, false},
        {"N_HISTORIES", Json(1000), true},
        {"N_CALIBRATION", Json(20), true},
        {"STEPS", Json(4), false},
        {"P0", Json(0.01), false},
        {"SEED", Json(20261203), true},
        {"CAL_SEED", Json(20262203), true},
        {"RETRIES", Json(3), false},
        {"RETRY_WAIT", Json(1.0), true},
        {"CALL_TIMEOUT", Json(120), false},
        {"NEEDED", m6::strArray({"info", "plan apply", "branch create", "branch merge", "revision show"}), false},
        {"NOT_SCRIPTED", m6::strArray({"autosave (GUI timer)", "promote (needs an assistant candidate)"}), false},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
    e.methods = {"wilson_ci", "exact_binomial", "binomial_mde", "rule_of_three"};
    e.analyze = analyze;
    e.steps["calibration-scripts"] = stepCalibration;
    e.steps["history-scripts"] = stepHistories;
    return e;
}

}  // namespace mgevidence::entries
