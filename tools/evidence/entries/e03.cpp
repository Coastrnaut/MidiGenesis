// E03 X3b compiled-song parameter adherence (MG-784, R6-054; migrated by MG-938, Round 7 M3): the analysis of
// scripts/experiments/e03/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list reads the studio catalog (`--help`), sets each parameter with `studio plan set --probe` (MG-918, the
// old edit_plan) per song, parameter and level and each TENSION x ENERGY cell, keeps the old `export --format mid
// --seed S` call per cell and dumps each realisation with `studio smf dump --notes` (MG-917, the old smf.read/notes).
// This file reads those recorded results: measures (density, energy, velocity on channel 9, swing on E03_SWING,
// TENSION components and the MG-673 index), per-song Spearman rho, dead zones by the dump's input sha256, per-song.json
// and the decision (exact Wilcoxon or the sign test under fallback, intersection-union p, percentile bootstrap of the
// median, permutation secondaries, the MDE search, RT-C16-2 and the interaction coefficient). Constants: one source (B1).
#include "entry.h"
#include "m3common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <array>
#include <optional>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m3::Call;
using m3::Reader;

const char* const kRawNotRepresentable =
    "intersection-union primary over five parameters (the smallest per-parameter median of a per-song "
    "Spearman rho computed across all seeds and levels); the estimate is a level, not a signed paired "
    "difference, and no single reference reproduces it";

Json floats(const std::vector<double>& v) {
    Json a = Json::array();
    for (double x : v) a.push(Json(x));
    return a;
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    std::vector<double> grid, vel;
    for (int i = 0; i <= 10; ++i) grid.push_back(static_cast<double>(i) / 10.0);  // Python i / 10
    for (int i = 0; i <= 10; ++i) vel.push_back(0.25 + 0.125 * static_cast<double>(i));
    Json params = Json::object();
    params["density"] = floats(grid);
    params["energy"] = floats(grid);
    params["swing"] = floats(grid);
    params["velocity"] = floats(vel);
    params["tension"] = floats(grid);
    Json seeds = Json::array();
    for (std::int64_t s : {20261203, 20261204, 20261205}) seeds.push(Json(s));
    return {
        {"SONGS", songs, true},
        {"SEEDS", seeds, true},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"GRID", floats(grid), false},
        {"PARAMS", params, true},
        // the insertion order of the old PARAMS dict (a JSON object is printed sorted): calls, coverage, secondaries
        {"PARAM_ORDER", m3::strArray({"density", "energy", "swing", "velocity", "tension"}), false},
        {"CROSS", floats({0.0, 0.5, 1.0}), true},
        {"THRESHOLD", Json(0.9), false},
        {"ALPHA", Json(0.05), false},
        {"DEAD_ZONE_UPHELD", Json(0.25), false},
        {"SWING_PROBE", Json("TRACK E03_SWING { ENGINE groove_swing_riff; ROLE LEAD; PARAM swing = %s }"), false},
        {"DRUM_PROBE", Json("TRACK E03_DRUMS { ENGINE drums_rock; ROLE DRUMS; PARAM velocity = %s }"), false},
        {"DRUM_CHANNEL", Json(std::int64_t{9}), false},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
}

// ------------------------------------------------------------------------------------------------------- measures
struct Note {
    std::int64_t track, onset, pitch, duration, velocity, channel;
};

struct Dump {
    std::vector<Note> notes;
    std::vector<std::string> trackNames;
    std::int64_t ppq = 0;
    std::string sha256;
};

Dump readDump(const Reader& rd, const Call& c) {
    const Json& r = rd.result(c, "smf dump");
    Dump d;
    const Json& ppq = need(r, "ppq", "result", c.path);
    if (!ppq.isInt()) throw EvidenceError(kExitValidation, "entry.validation.key_type", "key result.ppq in " + c.path + " is not an int");
    d.ppq = ppq.asInt();
    for (const auto& t : needArray(r, "tracks", "result", c.path).asArray())
        d.trackNames.push_back(needString(t, "name", "result.tracks[]", c.path).asString());
    for (const auto& n : needArray(r, "notes", "result", c.path).asArray()) {
        if (!n.isArray() || n.size() != 6)
            throw EvidenceError(kExitValidation, "entry.validation.key_type", "result.notes[] in " + c.path + " is not a 6-tuple");
        const auto& a = n.asArray();
        d.notes.push_back({a[0].asInt(), a[1].asInt(), a[2].asInt(), a[3].asInt(), a[4].asInt(), a[5].asInt()});
    }
    d.sha256 = needString(needObject(r, "input", "result", c.path), "sha256", "result.input", c.path).asString();
    return d;
}

using Comps = std::vector<std::pair<std::int64_t, std::array<double, 3>>>;  // track -> (onsets, mean pitch, mean vel)

struct Measure {
    bool known = false;
    double value = 0.0;
    bool isInt = false;
    Comps comps;  // tension
};

double meanOf(const std::vector<double>& v) { return xs::mean(v); }

Measure measure(const std::string& param, const Dump& d, std::int64_t drum) {
    Measure m;
    const auto& notes = d.notes;
    if (param == "density") {
        m.known = true;
        m.isInt = true;
        m.value = static_cast<double>(notes.size());
        return m;
    }
    std::vector<double> v;
    if (param == "energy") {
        for (const auto& n : notes) v.push_back(static_cast<double>(n.velocity));
    } else if (param == "velocity") {
        for (const auto& n : notes)
            if (n.channel == drum) v.push_back(static_cast<double>(n.velocity));
    } else if (param == "swing") {
        std::int64_t idx = -1;
        for (std::size_t i = 0; i < d.trackNames.size(); ++i)
            if (d.trackNames[i] == "E03_SWING") {
                idx = static_cast<std::int64_t>(i);
                break;
            }
        for (const auto& n : notes)
            if (idx >= 0 && n.track == idx && n.onset % d.ppq)
                v.push_back(static_cast<double>(n.onset % d.ppq) / static_cast<double>(d.ppq));
    } else {  // tension
        std::set<std::int64_t> tracks;
        for (const auto& n : notes)
            if (n.channel != drum) tracks.insert(n.track);
        for (auto t : tracks) {
            std::set<std::int64_t> onsets;
            std::vector<double> p, vel;
            for (const auto& n : notes)
                if (n.track == t) {
                    onsets.insert(n.onset);
                    p.push_back(static_cast<double>(n.pitch));
                    vel.push_back(static_cast<double>(n.velocity));
                }
            m.comps.push_back({t, {static_cast<double>(onsets.size()), meanOf(p), meanOf(vel)}});
        }
        m.known = !m.comps.empty();
        return m;
    }
    if (v.empty()) return m;
    m.known = true;
    m.value = meanOf(v);
    return m;
}

// MG-673 FR-003 index over grid points (tension_index).
std::vector<double> tensionIndex(const std::vector<const Comps*>& points) {
    const std::size_t n = points.size();
    std::vector<std::int64_t> tracks;
    for (const auto& [t, c] : *points[0]) {
        bool all = true;
        for (const auto* p : points)
            all = all && std::any_of(p->begin(), p->end(), [&](const auto& x) { return x.first == t; });
        if (all) tracks.push_back(t);
    }
    auto at = [](const Comps* p, std::int64_t t, int k) {
        for (const auto& [tt, c] : *p)
            if (tt == t) return c[static_cast<std::size_t>(k)];
        return 0.0;
    };
    std::vector<std::vector<double>> comp;
    for (int k = 0; k < 3; ++k) {
        std::vector<std::vector<double>> per;
        for (auto t : tracks) {
            std::vector<double> vals;
            for (const auto* p : points) vals.push_back(at(p, t, k));
            const double m = xs::mean(vals);
            std::vector<double> row;
            for (double x : vals) row.push_back(k == 1 ? x - m : (m != 0.0 ? x / m : 0.0));
            per.push_back(std::move(row));
        }
        if (per.empty()) {
            comp.push_back(std::vector<double>(n, 0.0));
            continue;
        }
        std::vector<double> means;
        for (std::size_t i = 0; i < n; ++i) {
            std::vector<double> col;
            for (const auto& row : per) col.push_back(row[i]);
            means.push_back(xs::mean(col));
        }
        comp.push_back(xs::ranks(means));
    }
    std::vector<double> out;
    for (std::size_t i = 0; i < n; ++i) out.push_back(xs::mean({comp[0][i], comp[1][i], comp[2][i]}));
    return out;
}

// ------------------------------------------------------------------------------------------------------- analysis
struct Point {
    double level;
    std::int64_t seed;
    Measure m;
};

const Json& stepArr(const Json& obj, const char* key, const std::string& where) {
    const Json& v = obj[key];
    if (!v.isArray())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json " + where + "." + key + " is not a list");
    return v;
}

void expectSame(const Json& got, const Json& want, const std::string& what) {
    if (!m3::pyEq(got, want))
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json " + what + " does not follow the constants");
}

struct E03 {
    const EntryInput& in;
    EntryOutput& out;
    Reader rd{in, out};
    Json coverage = Json::array();
    std::int64_t drum = 9;

    std::vector<std::string> params() const {
        std::vector<std::string> v;
        const Json& p = in.c("PARAMS");
        for (const auto& name : m3::strList(in.c("PARAM_ORDER")))
            if (p.contains(name)) v.push_back(name);
        for (const auto& [name, levels] : p.asObject())
            if (std::find(v.begin(), v.end(), name) == v.end())
                throw EvidenceError(kExitValidation, "entry.validation.override_name", "PARAMS: unknown parameter " + name);
        return v;
    }

    // probe_track of a plan set call (required key; the plan set call itself must succeed)
    bool probe(const Json& number, const std::string& what) {
        const Call c = rd.call(number, what);
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "plan set " + what + ": " + c.refused + " " + c.path);
        if (c.timeout() || c.code() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.plan_set", "plan set " + what + " did not succeed in " + c.path);
        return !need(rd.result(c, "plan set " + what), "probe_track", "result", c.path).isNull();
    }

    // (status, dump) of one cell, as realise() and measure() classed it
    std::string cell(const Json& s, const std::string& unit, std::optional<Dump>& dump) {
        dump.reset();
        const Call c = rd.call(s["export"], unit);
        const std::string st = rd.status(c, "refused");
        if (!st.empty()) return st;
        if (!s["file"].isBool() || !s["file"].asBool()) return "no_output";
        const Call dc = rd.call(s["dump"], unit);
        if (!dc.refused.empty()) {
            rd.exclude(unit, "recorded input " + dc.refused);
            out.technicalFailures.push(technicalFailure(dc.path, dc.refused));
            return "excluded:recorded_input";
        }
        if (dc.timeout() || dc.code() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.smf_dump", "smf dump of " + unit + " did not succeed in " + dc.path);
        dump = readDump(rd, dc);
        return "observed";
    }

    void cover(const std::string& param, const std::string& song, const Json& level, const Json& seed, const std::string& st) {
        Json row = Json::object();
        row["param"] = Json(param);
        row["song"] = Json(song);
        row["level"] = level;
        row["seed"] = seed;
        row["status"] = Json(st);
        coverage.push(row);
    }

    Json unitRow(const std::string& param, const std::string& song, const Json& levels, const Json& seeds,
                 std::vector<Point>& pts, const std::map<std::pair<std::size_t, std::size_t>, std::string>& hashes, bool probe) {
        std::vector<double> x, y;
        if (param == "tension") {
            std::vector<const Comps*> cp;
            for (const auto& p : pts) cp.push_back(&p.m.comps);
            const auto idx = tensionIndex(cp);
            for (std::size_t i = 0; i < pts.size(); ++i) y.push_back(idx[i]);
        } else {
            for (const auto& p : pts) y.push_back(p.m.value);
        }
        for (const auto& p : pts) x.push_back(p.level);
        const double rho = xs::spearman(x, y);
        const bool undefined = std::isnan(rho);
        Json dead = Json::array();
        const std::size_t nl = levels.size();
        for (std::size_t si = 0; si < seeds.size(); ++si)
            for (std::size_t li = 0; li + 1 < nl; ++li)
                if (hashes.at({li, si}) == hashes.at({li + 1, si})) {
                    Json d = Json::object();
                    d["seed"] = seeds.asArray()[si];
                    Json lv = Json::array();
                    lv.push(levels.asArray()[li]);
                    lv.push(levels.asArray()[li + 1]);
                    d["levels"] = lv;
                    dead.push(d);
                }
        Json u = Json::object();
        u["param"] = Json(param);
        u["song"] = Json(song);
        u["rho"] = undefined ? Json(0.0) : Json(pyRound(rho, 9));
        u["undefined"] = Json(undefined);
        u["probe"] = Json(probe);
        u["dead_zones"] = dead;
        u["pairs"] = Json(static_cast<std::int64_t>(seeds.size() * (nl > 0 ? nl - 1 : 0)));
        return u;
    }

    EntryOutput run();
    Json decide(const std::vector<Json>& units, const std::vector<double>& cross);
};

Json medianRow(const std::vector<double>& v) {
    return xs::percentileBootstrapCi(v, [](const std::vector<double>& u) { return xs::median(u); }, xs::kBootstrapResamples,
                                     xs::kBootstrapSeed, 0.95, "median rho");
}

EntryOutput E03::run() {
    drum = in.c("DRUM_CHANNEL").asInt();
    const auto order = params();
    const Json& steps = in.steps;
    // the catalog: `export` among result.commands[].id (exit 0 needs both keys; a failed call has no export)
    bool found = false;
    {
        const Call c = rd.call(need(steps, "catalog_call", "steps", "steps.json"), "catalog");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "studio --help: " + c.refused + " " + c.path);
        if (!c.timeout() && c.code() == 0 && c.env) {
            for (const auto& cmd : needArray(rd.result(c, "--help"), "commands", "result", c.path).asArray())
                found = found || need(cmd, "id", "result.commands[]", c.path) == Json("export");
        }
    }
    const Json& songsSteps = stepArr(steps, "songs", "steps");
    if (!found) {
        if (songsSteps.size() != 0)
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has cells but the catalog has no export");
        Json cov = Json::array();
        std::vector<std::string> arms = order;
        arms.push_back("cross");
        for (const auto& p : arms) {
            Json row = Json::object();
            row["param"] = Json(p);
            row["cells"] = Json("all");
            row["status"] = Json("no_export_command");
            cov.push(row);
        }
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no `studio export` command in this build: nothing realised");
        out.result["coverage"] = cov;
        return out;
    }
    const Json& seeds = in.c("SEEDS");
    const Json& cross = in.c("CROSS");
    const auto songs = m3::strList(in.c("SONGS"));
    if (songsSteps.size() != songs.size()) expectSame(Json(static_cast<std::int64_t>(songsSteps.size())), Json(static_cast<std::int64_t>(songs.size())), "songs");
    std::vector<Json> units;
    std::vector<double> crossCoef;
    for (std::size_t k = 0; k < songs.size(); ++k) {
        const std::string& song = songs[k];
        const Json& ss = songsSteps.asArray()[k];
        expectSame(ss["song"], Json(song), "songs[].song");
        const Json& grid = stepArr(ss, "grid", "songs[]");
        std::size_t g = 0;
        for (const auto& param : order) {
            const Json& levels = in.c("PARAMS")[param];
            std::vector<Point> pts;
            std::map<std::pair<std::size_t, std::size_t>, std::string> hashes;
            bool ok = true, prb = false;
            for (std::size_t li = 0; li < levels.size(); ++li, ++g) {
                if (g >= grid.size()) expectSame(Json(), Json(param), "songs[].grid");
                const Json& gs = grid.asArray()[g];
                const Json& level = levels.asArray()[li];
                expectSame(gs["param"], Json(param), "grid[].param");
                expectSame(gs["level"], level, "grid[].level");
                const std::string unit = song + "-" + m3::gfmt(level);
                prb = probe(gs["plan_call"], param + "|" + unit);
                const Json& cells = stepArr(gs, "cells", "grid[]");
                if (cells.size() != seeds.size()) expectSame(Json(), seeds, "grid[].cells");
                for (std::size_t si = 0; si < seeds.size(); ++si) {
                    const Json& seed = seeds.asArray()[si];
                    const Json& cs = cells.asArray()[si];
                    expectSame(cs["seed"], seed, "cells[].seed");
                    std::optional<Dump> dump;
                    std::string st = cell(cs, param + "|" + unit + "|" + std::to_string(seed.asInt()), dump);
                    Measure m;
                    if (dump) m = measure(param, *dump, drum);
                    if (st == "observed" && !m.known) st = "no_measure";
                    if (st != "observed") {
                        ok = false;
                        cover(param, song, level, seed, st);
                        continue;
                    }
                    hashes[{li, si}] = dump->sha256;
                    pts.push_back({level.asDouble(), seed.asInt(), m});
                }
            }
            if (ok) units.push_back(unitRow(param, song, levels, seeds, pts, hashes, prb));
        }
        if (g != grid.size()) expectSame(Json(), Json(), "songs[].grid (extra cells)");
        const Json& crossSteps = stepArr(ss, "cross", "songs[]");
        if (crossSteps.size() != cross.size() * cross.size()) expectSame(Json(), cross, "songs[].cross");
        std::map<std::pair<double, double>, double> cells;
        std::size_t x = 0;
        for (const auto& t : cross.asArray())
            for (const auto& e : cross.asArray()) {
                const Json& cs = crossSteps.asArray()[x++];
                expectSame(cs["t"], t, "cross[].t");
                expectSame(cs["e"], e, "cross[].e");
                const std::string unit = song + "-t" + m3::gfmt(t) + "-e" + m3::gfmt(e);
                probe(cs["plan_call"], "cross|" + unit);
                std::vector<Measure> vals;
                const Json& cc = stepArr(cs, "cells", "cross[]");
                if (cc.size() != seeds.size()) expectSame(Json(), seeds, "cross[].cells");
                for (std::size_t si = 0; si < seeds.size(); ++si) {
                    const Json& seed = seeds.asArray()[si];
                    std::optional<Dump> dump;
                    const std::string st = cell(cc.asArray()[si], "cross|" + unit + "|" + std::to_string(seed.asInt()), dump);
                    if (st != "observed") {
                        cover("cross", song, Json("T" + m3::gfmt(t) + " E" + m3::gfmt(e)), seed, st);
                        continue;
                    }
                    vals.push_back(measure("energy", *dump, drum));
                }
                bool all = vals.size() == seeds.size();
                std::vector<double> v;
                for (const auto& m : vals) {
                    all = all && m.known;
                    v.push_back(m.value);
                }
                if (all) cells[{t.asDouble(), e.asDouble()}] = xs::mean(v);
            }
        if (cells.size() == cross.size() * cross.size()) {
            auto at = [&](double t, double e) {
                const auto it = cells.find({t, e});
                if (it == cells.end())
                    throw EvidenceError(kExitValidation, "entry.validation.cross", "CROSS needs the levels 0.0 and 1.0");
                return it->second;
            };
            crossCoef.push_back((at(1.0, 1.0) - at(1.0, 0.0) - at(0.0, 1.0) + at(0.0, 0.0)) / 4);
        }
    }
    Json perSong = Json::object();
    perSong["seeds"] = seeds;
    Json ua = Json::array();
    for (const auto& u : units) ua.push(u);
    perSong["units"] = ua;
    writeRunJson(in, out, "per-song.json", perSong);
    if (coverage.size()) {
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json(std::to_string(coverage.size()) +
                                    " cells not observed (crash, timeout, refused edit, missing output or measure)");
        out.result["coverage"] = coverage;
        return out;
    }
    out.result = decide(units, crossCoef);
    return out;
}

Json E03::decide(const std::vector<Json>& units, const std::vector<double>& cross) {
    const double threshold = in.c("THRESHOLD").asDouble(), alpha = in.c("ALPHA").asDouble();
    const bool useSign = in.steps["context"]["fallback_active"].isBool() && in.steps["context"]["fallback_active"].asBool();
    const auto order = params();
    Json by = Json::object(), secondaries = Json::array();
    std::map<std::string, double> oneSided;
    for (const auto& param : order) {
        std::vector<double> rhos, diffs;
        std::int64_t dead = 0, pairs = 0, probes = 0;
        Json undefinedSongs = Json::array();
        for (const auto& u : units) {
            if (u["param"].asString() != param) continue;
            rhos.push_back(u["rho"].asDouble());
            dead += static_cast<std::int64_t>(u["dead_zones"].size());
            pairs += u["pairs"].asInt();
            probes += u["probe"].asBool() ? 1 : 0;
            if (u["undefined"].asBool()) undefinedSongs.push(u["song"]);
        }
        for (double r : rhos) diffs.push_back(r - threshold);
        const Json test = useSign ? xs::signTest(diffs) : xs::wilcoxonSignedRank(diffs);
        const Json ci = medianRow(rhos);
        Json b = Json::object();
        b["median_rho"] = Json(xs::median(rhos));
        b["interval"] = ci["interval"];
        b["n"] = Json(static_cast<std::int64_t>(rhos.size()));
        b["dead_zones"] = Json(dead);
        b["dead_zone_share"] = pairs ? Json(pyRound(static_cast<double>(dead) / static_cast<double>(pairs), 6)) : Json();
        b["undefined_rho"] = undefinedSongs;
        b["probe_songs"] = Json(probes);
        by[param] = b;
        oneSided[param] = test["p_greater"].asDouble();
        Json s1 = Json::object();
        s1["id"] = Json(std::string("E03.") + (useSign ? "sign" : "wilcoxon") + "." + param);
        s1["p_raw"] = test["p_greater"];
        s1["role"] = Json("intersection-union component of the primary (one-sided, H1 rho above 0.9)");
        secondaries.push(s1);
        Json s2 = Json::object();
        s2["id"] = Json("E03.permutation." + param);
        s2["p_raw"] = xs::permutationTest(rhos)["p_two_sided"];
        s2["role"] = Json("secondary: sign-flip permutation test of rho = 0 over songs");
        secondaries.push(s2);
    }
    double pEntry = oneSided[order.front()];
    for (const auto& param : order) pEntry = std::max(pEntry, oneSided[param]);
    std::string worst = order.front();
    for (const auto& p : order)
        if (by[p]["median_rho"].asDouble() < by[worst]["median_rho"].asDouble()) worst = p;
    std::int64_t n = by[order.front()]["n"].asInt();
    for (const auto& p : order) n = std::min(n, by[p]["n"].asInt());
    const auto k = static_cast<double>(in.c("PARAMS").size());
    const double mde = xs::mde([&](double d) { return std::pow(xs::powerWilcoxon(n, d, alpha)["power"].asDouble(), k); });
    std::vector<std::string> weak, against, deadList;
    for (const auto& p : order) {
        const double med = by[p]["median_rho"].asDouble();
        if (!(med > threshold && oneSided[p] < alpha)) weak.push_back(p);
        if (med < 0) against.push_back(p);
        if (by[p]["dead_zones"].asInt()) deadList.push_back(p + " " + std::to_string(by[p]["dead_zones"].asInt()));
    }
    Json crossRow;
    if (!cross.empty()) crossRow = medianRow(cross);
    Json primary = Json::object();
    primary["metric"] = Json("per-song Spearman rho between set and measured parameter value; smallest per-parameter median");
    primary["estimate"] = by[worst]["median_rho"];
    primary["estimate_param"] = Json(worst);
    primary["interval"] = by[worst]["interval"];
    primary["interval_method"] = Json("percentile bootstrap of the median over songs");
    primary["p_raw"] = Json(pEntry);
    primary["test"] = Json(std::string(useSign ? "sign test" : "exact Wilcoxon signed-rank") +
                           " of rho - 0.9, largest of 5 (intersection-union)");
    primary["sided"] = Json("one-sided (greater)");
    primary["n"] = Json(n);
    primary["mde"] = Json(std::isnan(mde) ? 5.0 : mde);
    primary["mde_unit"] = Json(std::string("d (standardised shift of rho - 0.9 per parameter, power 0.8 jointly)") +
                               (std::isnan(mde) ? "; a lower bound: no shift up to 5 reaches power 0.8 at this n" : ""));
    primary["by_param"] = by;
    Json rt = Json::object(), share = Json::object();
    const double upheld = in.c("DEAD_ZONE_UPHELD").asDouble();
    for (const auto& p : order) {
        const Json& s = by[p]["dead_zone_share"];
        rt[p] = Json((s.isNull() ? 0.0 : s.asDouble()) > upheld ? "upheld" : "not upheld");
        share[p] = s;
    }
    Json inter = Json::object();
    inter["metric"] = Json("TENSION x ENERGY product coefficient on mean note velocity (coded units, median over songs)");
    inter["estimate"] = crossRow.isNull() ? Json() : crossRow["estimate"];
    inter["interval"] = crossRow.isNull() ? Json() : crossRow["interval"];
    inter["songs"] = Json(static_cast<std::int64_t>(cross.size()));
    Json secondary = Json::object();
    secondary["rt_c16_2"] = rt;
    secondary["no_effect_share"] = share;
    secondary["interaction"] = inter;
    Json res = Json::object();
    res["primary"] = primary;
    res["secondaries"] = secondaries;
    res["secondary"] = secondary;
    auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
        return s;
    };
    if (!against.empty()) {
        res["outcome"] = Json("contrary");
        res["reason"] = Json("acting against its name (median rho below 0): " + join(against));
    } else if (pEntry < alpha && weak.empty() && deadList.empty()) {
        res["outcome"] = Json("support");
    } else {
        std::vector<std::string> why;
        if (!weak.empty()) why.push_back("weakly controlled (rho not distinguished above 0.9): " + join(weak));
        if (!deadList.empty()) why.push_back("dead zones remain: " + join(deadList));
        std::string r;
        for (const auto& w : why) r += (r.empty() ? "" : "; ") + w;
        res["outcome"] = Json("null");
        res["reason"] = Json(r);
    }
    return res;
}

std::vector<std::string> deviations() { return {}; }

}  // namespace

EntryDef e03Entry() {
    EntryDef e;
    e.id = "E03";
    e.summary = "X3b compiled-song parameter adherence (MG-784, R6-054; migrated by MG-938)";
    e.constants = constants();
    e.methods = {"spearman", "wilcoxon_signed_rank_exact", "sign_test (fallback)", "percentile_bootstrap_ci",
                 "permutation_test", "power_wilcoxon (MDE, sizing)"};
    e.deviations = deviations();
    e.analyze = [](const EntryInput& in) {
        EntryOutput out;
        E03 x{in, out};
        return x.run();
    };
    return e;
}

}  // namespace mgevidence::entries
