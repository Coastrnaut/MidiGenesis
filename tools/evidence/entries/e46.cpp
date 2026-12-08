// E46 performance scaling census (MG-802, R6-157; migrated by MG-949, Round 7 M8): the analysis of
// scripts/experiments/e46/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list makes the old calls (the catalog, then CENSUSES times `bench run --params {"grid", "iterations",
// "warmup"}` with the TIMEOUT) and lists them in steps.json. This file reads each census reply (a timeout, crash or
// missing envelope is excluded; an exit-0 reply without a result is refused), writes bench-census-N.json for every
// observed census, voids the run when a census, a frozen cell or a stage is missing or failed, and otherwise returns the
// least-squares slope of ln(full-pipeline median) on ln(notes) with its range over the censuses, the per-stage slopes,
// stage shares, repeat ratios (stats.median, a descriptive helper that stats.CALLS does not log), engine medians, peak
// working set per invocation and the labels, and writes cells.tsv. A descriptive census: no test, no interval, no p.
//
// Studio keys (condition 10): every key the old script read with `.get()` keeps its old default; the cell fields it
// indexed (`notes`, `stages`, a stage's `median_ms`, `bars`, `tracks`) are required once the void checks pass, as the
// old KeyError was. Timings are never compared between two real runs (the harness checks their structure only).
#include "entry.h"
#include "m4common.h"
#include "m8common.h"
#include "pyjson.h"
#include "pyfmt.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <cmath>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;
using m8::object;
using m8::truthy;

const std::vector<std::string> kStages = {"mgl_compile", "analyze_all", "critic", "export_smf", "export_musicxml",
                                          "pipeline"};
const char* const kLoad = "single-process timings taken without load control";

std::vector<std::string> components() { return {kStages.begin(), kStages.end() - 1}; }

std::vector<std::string> deviations() {
    return {
        "E46 method note: the entry asks one `studio bench run` process invocation per cell; the bench has no cell "
        "selection, so each census times all 35 cells in one process invocation.",
        "E46 method note: the entry counts seven stages; the bench reports six per-cell stages (mgl_compile, "
        "analyze_all, critic, export_smf, export_musicxml, pipeline) plus engine timings, taken as the seventh.",
        "E46 method note: per-cell peak memory, the 160 bars x 8 tracks point, the default-metric-set vs --all ablation "
        "and the R6-004 realism points cannot be measured with `studio bench run` on this build (reported "
        "not_estimable).",
        "E46 method note: the entry's contrary paper branch is never reached: the registered analysis makes no "
        "threshold comparison; stages with a slope above 1.0 in both censuses are listed under slope_above_1.",
    };
}

Json notMeasurable() {
    return object({
        {"peak_working_set_per_cell", Json("the bench reports one peak working set per invocation, not per cell")},
        {"point_160x8", Json("160 bars is not in the frozen grid the bench times")},
        {"metric_set_ablation", Json("the bench has no default-metric-set stage (analyze_all only)")},
        {"realism_points", Json("`studio bench run` takes no song, so the R6-004 songs cannot be timed by it")},
    });
}

Json intArray(std::initializer_list<std::int64_t> v) {
    Json a = Json::array();
    for (auto x : v) a.push(Json(x));
    return a;
}

std::vector<Constant> constants() {
    return {
        {"GRID", Json("full"), true},
        {"ITERATIONS", Json(std::int64_t{30}), true},
        {"WARMUP", Json(std::int64_t{2}), true},
        {"BARS", intArray({8, 16, 32, 64, 128, 256, 512}), true},
        {"TRACKS", intArray({1, 2, 4, 8, 16}), true},
        {"STAGES", m4::strArray(kStages), false},
        {"COMPONENTS", m4::strArray(components()), false},
        {"CENSUSES", Json(std::int64_t{2}), false},
        {"TIMEOUT", Json(std::int64_t{86400}), false},
        {"LOAD", Json(kLoad), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
        {"NOT_MEASURABLE", notMeasurable(), false},
    };
}

[[noreturn]] void keyType(const std::string& what) {
    throw EvidenceError(kExitValidation, "entry.validation.key_type", what);
}

Json get(const Json& obj, const char* key) {
    if (!obj.isObject()) keyType(std::string("a value read with .get(\"") + key + "\") is not an object");
    return obj.asObject().count(key) ? obj[key] : Json();
}

// A number as Python compares and logs it (bool is an int); anything else is the old TypeError.
double num(const Json& v, const std::string& what) {
    if (v.isBool()) return v.asBool() ? 1.0 : 0.0;
    if (!v.isNumber()) keyType(what + " is not a number");
    return v.asDouble();
}

bool isNumber(const Json& v) { return v.isNumber() || v.isBool(); }  // isinstance(v, (int, float))

// json.dumps of a dict key (str, number, bool, null); `kinds` collects the key kinds so mixed keys fail as sort_keys.
std::string dictKey(const Json& k, std::set<int>& kinds) {
    if (k.isString()) {
        kinds.insert(0);
        return k.asString();
    }
    if (k.isBool()) {
        kinds.insert(1);
        return k.asBool() ? "true" : "false";
    }
    if (k.isNumber()) {
        kinds.insert(1);
        return m4::pyStr(k);
    }
    if (k.isNull()) {
        kinds.insert(2);
        return "null";
    }
    keyType("a dict key is not a scalar");
}

// {(c.get("bars"), c.get("tracks")): c for c in cells}.get((b, t)): the last matching cell (Python == on the keys).
const Json* cellAt(const Json& cells, const Json& b, const Json& t) {
    const Json* hit = nullptr;
    for (const auto& c : cells.asArray()) {
        const Json cb = get(c, "bars"), ct = get(c, "tracks");
        if (m8::pyEq(cb, b) && m8::pyEq(ct, t)) hit = &c;
    }
    return hit;
}

std::string cellName(const Json& b, const Json& t) { return m4::pyStr(b) + "x" + m4::pyStr(t); }

std::vector<std::string> voidReasons(const EntryInput& in, std::size_t n, const Json& rep) {
    const std::string tag = "census " + std::to_string(n) + ": ";
    const Json outcome = get(rep, "outcome"), failed = get(rep, "failed_stages");
    if (!(outcome == Json("ok")) || truthy(failed))
        return {tag + "bench outcome " + ::mgevidence::pyStr(outcome) + " failed stages " + ::mgevidence::pyStr(failed)};
    std::vector<std::string> bad;
    const Json cellsV = get(rep, "cells");
    const Json& cells = m8::orArray(cellsV);
    if (!cells.isArray()) keyType("the bench cells are not a list");
    for (const auto& b : in.c("BARS").asArray())
        for (const auto& t : in.c("TRACKS").asArray()) {
            const Json* c = cellAt(cells, b, t);
            if (!c) {
                bad.push_back(tag + "cell " + cellName(b, t) + " absent");
                continue;
            }
            const Json stagesV = get(*c, "stages");
            const Json& stages = m8::orObject(stagesV);
            for (const auto& s : kStages) {
                const Json st = get(stages, s.c_str());
                if (!truthy(st) || !truthy(get(st, "ok")) || !isNumber(get(st, "median_ms")))
                    bad.push_back(tag + "cell " + cellName(b, t) + " stage " + s + " missing or failed");
            }
        }
    return bad;
}

const Json& stage(const Json& cell, const std::string& s, const std::string& file) {
    return needObject(needObject(cell, "stages", "bench cell", file), s, "bench cell stages", file);
}

const Json& median(const Json& cell, const std::string& s, const std::string& file) {
    return need(stage(cell, s, file), "median_ms", "bench stage " + s, file);
}

struct Fit {
    Json slope;  // null = None
    std::size_t used = 0;
    std::vector<std::pair<Json, Json>> out;
};

// Least squares of ln(y) on ln(x) over the points with x > 0 and y > 0 (the old slope()).
Fit slope(const std::vector<std::pair<Json, Json>>& points) {
    Fit f;
    std::vector<double> lx, ly;
    for (const auto& [x, y] : points) {
        const double dx = num(x, "notes"), dy = num(y, "median_ms");
        if (dx > 0 && dy > 0) {
            lx.push_back(std::log(dx));
            ly.push_back(std::log(dy));
        } else {
            f.out.push_back({x, y});
        }
    }
    f.used = lx.size();
    if (lx.size() < 2) return f;
    double sx = 0.0, sy = 0.0;
    for (double a : lx) sx += a;
    for (double b : ly) sy += b;
    const double mx = sx / static_cast<double>(lx.size()), my = sy / static_cast<double>(ly.size());
    double sxx = 0.0, sxy = 0.0;
    for (double a : lx) sxx += std::pow(a - mx, 2);
    if (sxx == 0) return f;
    for (std::size_t i = 0; i < lx.size(); ++i) sxy += (lx[i] - mx) * (ly[i] - my);
    f.slope = Json(pyRound(sxy / sxx, 6));
    return f;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    if (in.steps["release"] == Json(false)) {
        out.result = object({{"outcome", Json("not_estimable")}, {"reason", Json("no binaries for configuration release")},
                             {"coverage", Json(mg::JsonArray{object({{"arm", Json("release")},
                                                                     {"status", Json("no_binaries")}})})}});
        return out;
    }
    if (!m8::catalogIds(rd, in.steps["help_call"]).count("bench run")) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("midigenesis_ws (release) has no studio bench run")},
                             {"coverage", Json(mg::JsonArray{object({{"arm", Json("release")},
                                                                     {"status", Json("missing bench run")}})})}});
        return out;
    }
    const Json& calls = needArray(in.steps, "census_calls", "steps", "steps.json");
    if (static_cast<std::int64_t>(calls.size()) != in.c("CENSUSES").asInt())
        throw EvidenceError(kExitValidation, "entry.validation.input",
                            "steps.json lists " + std::to_string(calls.size()) + " census calls, the plan has " +
                                std::to_string(in.c("CENSUSES").asInt()));
    std::vector<Json> reports;
    std::vector<std::string> files;  // the recorded reply of each report (for key errors)
    Json coverage = Json::array();
    for (std::size_t i = 0; i < calls.size(); ++i) {
        const std::int64_t n = static_cast<std::int64_t>(i) + 1;
        const std::string unit = "census " + std::to_string(n);
        const Call c = rd.call(calls.asArray()[i]);
        std::string status;
        Json rep;
        if (!c.ok()) {
            rd.exclude(unit, "recorded input " + c.refused);
            status = "excluded:recorded input " + c.refused;
        } else {
            if (!c.timeout && c.code == 0) rep = get(c.env ? m8::orObject(*c.env) : m8::orObject(Json()), "result");
            if (c.timeout || c.code == 1 || (c.code != 0 && !c.env)) {
                rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
                status = c.timeout ? "excluded:timeout" : "excluded:exit " + c.codeText();
            } else {
                status = truthy(rep) ? "observed" : "refused:exit " + c.codeText();
            }
        }
        coverage.push(object({{"census", Json(n)}, {"status", Json(status)}}));
        if (c.ok() && truthy(rep)) {
            writeRunJson(in, out, "bench-census-" + std::to_string(n) + ".json", rep);
            reports.push_back(rep);
            files.push_back(c.path);
        }
    }
    std::vector<std::string> voids;
    for (const auto& cv : coverage.asArray())
        if (!(cv["status"] == Json("observed")))
            voids.push_back("census " + m4::pyStr(cv["census"]) + ": " + cv["status"].asString());
    for (std::size_t i = 0; i < reports.size(); ++i)
        for (auto& v : voidReasons(in, i + 1, reports[i])) voids.push_back(std::move(v));
    if (!voids.empty()) {
        for (const auto& v : voids) coverage.push(object({{"void", Json(v)}}));
        const std::string more = voids.size() > 1 ? " (+" + std::to_string(voids.size() - 1) + " more)" : "";
        out.result = object({{"outcome", Json("not_estimable")}, {"reason", Json("void: " + voids[0] + more)},
                             {"coverage", coverage}});
        return out;
    }

    const Json& first = reports[0];
    const Json load = get(first, "load");
    const Json labels = object({{"load", Json(kLoad)}, {"load_note", get(m8::orObject(load), "note")},
                                {"host", get(first, "host")}, {"build", get(first, "build")},
                                {"grid", get(first, "grid")}, {"warmup", get(first, "warmup")},
                                {"iterations", get(first, "iterations")}, {"seed", get(first, "seed")}});
    std::vector<std::string> rows = {std::string("# E46 cell medians (") + kLoad + "); host " + pyDumpsLine(labels["host"]),
                                     "census\tbars\ttracks\tnotes\tstage\tmedian_ms\tp95_ms\tsamples"};
    std::vector<const Json*> cellsOf;
    for (std::size_t i = 0; i < reports.size(); ++i)
        cellsOf.push_back(&needArray(reports[i], "cells", "bench report", files[i]));
    Json slopes = Json::object();
    for (const auto& s : kStages) {
        Json per = Json::array(), left = Json::array();
        std::size_t used = 0;
        for (std::size_t i = 0; i < reports.size(); ++i) {
            std::vector<std::pair<Json, Json>> pts;
            for (const auto& c : cellsOf[i]->asArray())
                pts.push_back({need(c, "notes", "bench cell", files[i]), median(c, s, files[i])});
            const Fit f = slope(pts);
            per.push(f.slope);
            used = f.used;
            for (const auto& [x, y] : f.out)
                left.push(object({{"census", Json(static_cast<std::int64_t>(i) + 1)}, {"notes", x}, {"median_ms", y}}));
        }
        Json range;  // [min(ks), max(ks)] over the slopes that are not None
        std::optional<double> lo, hi;
        for (const auto& k : per.asArray())
            if (!k.isNull()) {
                const double v = k.asDouble();
                if (!lo || v < *lo) lo = v;
                if (!hi || v > *hi) hi = v;
            }
        if (lo) range = Json(mg::JsonArray{Json(*lo), Json(*hi)});
        slopes[s] = object({{"slopes", per}, {"range", range}, {"cells_used", Json(static_cast<std::int64_t>(used))},
                            {"left_out", left}});
    }
    Json shares = Json::array(), ratios = Json::object();
    for (std::size_t i = 0; i < reports.size(); ++i) {
        Json tot = Json::object();
        Json whole(std::int64_t{0});
        for (const auto& s : components()) {
            Json sum(std::int64_t{0});
            for (const auto& c : cellsOf[i]->asArray()) {
                const Json& m = median(c, s, files[i]);
                num(m, "median_ms");
                sum = m4::pyAdd(sum, m);
            }
            tot[s] = sum;
            whole = m4::pyAdd(whole, sum);
        }
        Json sh = Json::object();
        for (const auto& s : components())
            sh[s] = truthy(whole) ? Json(pyRound(num(tot[s], "total") / num(whole, "total"), 6)) : Json();
        shares.push(sh);
        for (const auto& c : cellsOf[i]->asArray())
            for (const auto& s : kStages) {
                const Json& st = stage(c, s, files[i]);
                rows.push_back(std::to_string(i + 1) + "\t" + m4::pyStr(need(c, "bars", "bench cell", files[i])) + "\t" +
                               m4::pyStr(need(c, "tracks", "bench cell", files[i])) + "\t" +
                               m4::pyStr(need(c, "notes", "bench cell", files[i])) + "\t" + s + "\t" +
                               ::mgevidence::pyStr(need(st, "median_ms", "bench stage " + s, files[i])) + "\t" +
                               ::mgevidence::pyStr(get(st, "p95_ms")) + "\t" + ::mgevidence::pyStr(get(st, "samples")));
            }
    }
    if (reports.size() == 2) {
        const Json& second = *cellsOf[1];
        for (const auto& s : kStages) {
            std::vector<double> r;
            for (const auto& c : cellsOf[0]->asArray()) {
                const double m1 = num(median(c, s, files[0]), "median_ms");
                if (!(m1 > 0)) continue;
                const Json* c2 = cellAt(second, need(c, "bars", "bench cell", files[0]),
                                        need(c, "tracks", "bench cell", files[0]));
                if (!c2)
                    throw EvidenceError(kExitValidation, "entry.validation.missing_key",
                                        "census 2 has no cell " + cellName(c["bars"], c["tracks"]) + " in " + files[1]);
                r.push_back(num(median(*c2, s, files[1]), "median_ms") / m1);
            }
            Json row = object({{"median", Json()}, {"min", Json()}, {"max", Json()},
                               {"cells", Json(static_cast<std::int64_t>(r.size()))}});
            if (!r.empty()) {
                double lo = r[0], hi = r[0];
                for (double v : r) {
                    if (v < lo) lo = v;
                    if (v > hi) hi = v;
                }
                row["median"] = Json(pyRound(mg::xstats::median(r), 6));
                row["min"] = Json(pyRound(lo, 6));
                row["max"] = Json(pyRound(hi, 6));
            }
            ratios[s] = row;
        }
    }
    std::string tsv;
    for (const auto& r : rows) tsv += r + "\n";
    m8::writeRunText(in, out, "cells.tsv", tsv);
    Json above = Json::array();
    for (const auto& s : kStages) {
        bool all = true;
        for (const auto& k : slopes[s]["slopes"].asArray()) all = all && !k.isNull() && k.asDouble() > 1.0;
        if (all) above.push(Json(s));
    }
    Json engines = Json::array(), peaks = Json::array();
    for (const auto& rep : reports) {
        std::set<int> kinds;
        Json e = Json::object();
        const Json engs = get(rep, "engines");
        for (const auto& eng : m8::orArray(engs).asArray()) e[dictKey(get(eng, "id"), kinds)] = get(eng, "median_ms");
        if (kinds.size() > 1) keyType("engine ids mix key types");
        engines.push(e);
        peaks.push(get(rep, "peak_working_set_bytes"));
    }
    const Json& pipe = slopes["pipeline"];
    Json secondary = object({{"stage_slopes", slopes}, {"stage_share", shares}, {"repeat_ratio", ratios},
                             {"engines", engines}, {"peak_working_set_per_invocation", peaks},
                             {"slope_above_1", above}, {"labels", labels},
                             {"logical_processors", get(m8::orObject(labels["host"]), "logical_processors")}});
    for (const auto& [k, v] : in.c("NOT_MEASURABLE").asObject())
        secondary[k] = object({{"status", Json("not_estimable")}, {"reason", v}});
    out.result = object({
        {"outcome", Json("support")},
        {"primary",
         object({{"metric", Json("log-log slope of full-pipeline median wall time against note count (least squares "
                                 "over the cell medians, census 1)")},
                 {"estimate", pipe["slopes"].asArray()[0]},
                 {"range", pipe["range"]},
                 {"n_units", Json(static_cast<std::int64_t>(cellsOf[0]->size()))},
                 {"mde", Json(std::string("not_applicable: descriptive census (") + kLoad + "; no interval, no p)")}})},
        {"secondary", secondary},
        {"coverage", coverage},
    });
    return out;
}

}  // namespace

EntryDef e46Entry() {
    EntryDef e;
    e.id = "E46";
    e.summary = "performance scaling census (MG-802, R6-157; migrated by MG-949)";
    e.constants = constants();
    e.methods = {};
    e.deviations = deviations();
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
