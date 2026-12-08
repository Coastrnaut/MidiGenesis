// E64 X6b metric null control and graded perturbations on varied material (MG-818, R6-228; migrated by MG-938, Round 7
// M3): the analysis of scripts/experiments/e64/analysis.py up to the R7 rewrite, ported literally over recorded studio
// results.
//
// The step list keeps the old calls (catalog, `metrics card --all`, per song the analyze/export chain), asks `entry step
// --step perturbations` to write perturbations.json from the recorded cards before any arm runs, writes the writer
// identity with `studio smf dump --notes` + `studio smf write --like` (MG-917, the old smf.write(rebuild(...))), asks
// `entry step --step writer` whether the identity moved a metric, and writes the nine perturbation cells with `studio lab
// perturb` (MG-919, the old perturb() with random.Random(seed base + song number)). This file reads those recorded
// results: moved metrics per crossing, format loss, writer movers, perturbation cells, graded rows, unexpected movers,
// cells.json, the primary, coverage and the outcome. Constants: one source (B1).
#include "entry.h"
#include "m3common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <regex>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m3::Call;
using m3::Reader;

const char* const kCardInput =
    "chord[ -]map|chord span|chord event|chord sounding|chords? start|last chord|\\bsections?\\b|"
    "section ENERGY|planned energy";

Json kind(const Json& strengths, const char* what, std::initializer_list<const char*> expected) {
    Json k = Json::object();
    k["strengths"] = strengths;
    k["what"] = Json(what);
    Json e = Json::array();
    for (const char* m : expected) e.push(Json(m));
    k["expected"] = e;
    return k;
}

std::vector<Constant> constants() {
    Json songs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "main-%02d", n);
        songs.push(Json(buf));
    }
    Json kinds = Json::object();
    kinds["displace"] = kind(Json(mg::JsonArray{Json(0.05), Json(0.15), Json(0.30)}),
                             "share of pitched non-drum notes moved by -2, -1, +1 or +2 semitones",
                             {"harmony.scale_alignment", "harmony.chromaticism", "harmony.dissonance_rate",
                              "pitch.class_entropy_weighted", "melody.pitch_entropy", "interval.mean_abs",
                              "song.melody_in_scale_time"});
    kinds["transpose"] = kind(Json(mg::JsonArray{Json(std::int64_t{1}), Json(std::int64_t{3}), Json(std::int64_t{6})}),
                              "semitones up for every note of the highest pitched non-drum track",
                              {"harmony.scale_alignment", "harmony.chromaticism", "harmony.dissonance_rate",
                               "song.melody_in_scale_time", "tension.key_distance"});
    kinds["jitter"] = kind(Json(mg::JsonArray{Json(1.0 / 24), Json(1.0 / 12), Json(1.0 / 6)}),
                           "largest onset shift in quarter notes (uniform, durations kept, never before 0)",
                           {"expression.microtiming", "rhythm.meter_coherence", "rhythm.onset_entropy",
                            "rhythm.syncopation", "groove.timing_deviation"});
    Json lab = Json::object();  // old kind name -> `studio lab perturb --kind` (MG-919)
    lab["displace"] = Json("displace");
    lab["transpose"] = Json("transpose-top");
    lab["jitter"] = Json("jitter");
    return {
        {"SONGS", songs, true},
        {"SEED", Json(std::int64_t{20261203}), false},
        {"SONG_DIR", Json("tests/fixtures/r6/main/songs"), false},
        {"DRUM_CHANNEL", Json(std::int64_t{9}), false},
        {"CARD_INPUT", Json(kCardInput), false},
        {"KINDS", kinds, true},
        // the insertion order of the old KINDS dict (a JSON object is printed sorted): cells, graded rows
        {"KIND_ORDER", m3::strArray({"displace", "transpose", "jitter"}), false},
        {"PERTURB_KIND", lab, false},
    };
}

std::vector<std::string> kindOrder(const EntryInput& in) {
    std::vector<std::string> v;
    for (const auto& k : m3::strList(in.c("KIND_ORDER")))
        if (in.c("KINDS").contains(k)) v.push_back(k);
    for (const auto& [k, x] : in.c("KINDS").asObject())
        if (std::find(v.begin(), v.end(), k) == v.end())
            throw EvidenceError(kExitValidation, "entry.validation.override_name", "KINDS: unknown kind " + k);
    return v;
}

using Values = std::map<std::string, Json>;  // metric id -> value (null when unknown)

// `moved`: metric ids whose value, or known/unknown state, differs (a missing id counts as moved), sorted.
std::vector<std::string> moved(const Values& a, const Values& b) {
    std::set<std::string> out;
    for (const auto& [k, v] : a)
        if (!b.count(k) || !m3::pyEq(v, b.at(k))) out.insert(k);
    for (const auto& [k, v] : b)
        if (!a.count(k)) out.insert(k);
    return {out.begin(), out.end()};
}

// card_inputs: {metric: the card fields that name the chord map or section plan}, or null without cards.
Json cardInputs(const EntryInput& in, Reader& rd, const Json& number) {
    const Call c = rd.call(number, "cards");
    if (!c.refused.empty())
        throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "metrics card --all: " + c.refused + " " + c.path);
    if (c.timeout() || c.code() != 0) return Json();
    const Json& r = rd.result(c, "metrics card --all");
    const std::regex re(in.c("CARD_INPUT").asString(), std::regex::ECMAScript | std::regex::icase);
    Json named = Json::object();
    for (const auto& card : needArray(r, "cards", "result", c.path).asArray()) {
        const std::string id = needString(card, "id", "result.cards[]", c.path).asString();
        const Json& d = needObject(card, "definition", "result.cards[" + id + "]", c.path);
        Json hits = Json::array();
        for (const char* k : {"formula", "scope", "unknown_when"}) {
            const std::string text = needString(d, k, "result.cards[" + id + "].definition", c.path).asString();
            if (std::regex_search(text, re)) hits.push(Json(k));
        }
        if (hits.size() && !id.empty()) named[id] = hits;
    }
    return named;
}

Json ruleOf(const EntryInput& in, const Json& named) {
    Json rule = Json::object();
    rule["text"] = Json(
        "format loss only on the plan-text -> SMF crossing: the value becomes unknown there, or the R6-006 "
        "card names the chord map or the section plan as an input; any other move on that crossing, and "
        "any move in the SMF -> SMF or the project round trip, is a violation (research ruling 2026-12-06)");
    rule["card_input_pattern"] = in.c("CARD_INPUT");
    rule["card_fields"] = m3::strArray({"formula", "scope", "unknown_when"});
    rule["card_inputs"] = named;
    rule["card_inputs_status"] = Json(named.isNull() ? "no `studio metrics card --all`: unknown only" : "listed");
    return rule;
}

std::string perturbationsText(const EntryInput& in, const Json& named) {
    Json frozen = Json::object();
    frozen["seed_base"] = in.c("SEED");
    frozen["rng"] = Json("random.Random(seed_base + song number) per cell");
    frozen["kinds"] = in.c("KINDS");
    frozen["format_loss_rule"] = ruleOf(in, named);
    return pyDumps(frozen, 1);
}

// ------------------------------------------------------------------------------------------------------- analysis
struct Song {
    const EntryInput& in;
    Reader& rd;

    // (status, values): `studio` + `analyze_file`; values present only when observed
    std::string analyze(const Json& number, const std::string& unit, std::optional<Values>& vals) {
        vals.reset();
        const Call c = rd.call(number, unit);
        const std::string st = rd.status(c, "failed");
        if (!st.empty()) return st;
        const Json& r = rd.result(c, "analyze of " + unit);
        Values v;
        for (const auto& m : needArray(needObject(r, "report", "result", c.path), "metrics", "result.report", c.path).asArray()) {
            const std::string id = needString(m, "id", "result.report.metrics[]", c.path).asString();
            const Json& unknown = need(m, "unknown", "result.report.metrics[" + id + "]", c.path);
            const Json& value = need(m, "value", "result.report.metrics[" + id + "]", c.path);
            const bool isUnknown = unknown.isBool() ? unknown.asBool() : !(unknown.isNull() || (unknown.isNumber() && unknown.asDouble() == 0.0));
            v[id] = isUnknown ? Json() : value;
        }
        vals = std::move(v);
        return "observed";
    }

    std::string exportCall(const Json& number, const std::string& unit, bool& ok) {
        ok = false;
        const Call c = rd.call(number, unit);
        const std::string st = rd.status(c, "failed");
        if (!st.empty()) return st;
        const Json& files = needArray(rd.result(c, "export of " + unit), "files", "result", c.path);
        if (!files.size())
            throw EvidenceError(kExitValidation, "entry.validation.missing_key", "required key result.files[0] missing in " + c.path);
        needString(files.asArray()[0], "name", "result.files[0]", c.path);
        ok = true;
        return "observed";
    }

    void tool(const Json& number, const std::string& what) {
        const Call c = rd.call(number, what);
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, what + ": " + c.refused + " " + c.path);
        if (c.timeout() || c.code() != 0 || !c.env)
            throw EvidenceError(kExitValidation, "entry.validation.tool_failed", what + " did not succeed in " + c.path);
    }
};

const Json& needCall(const Json& calls, const char* key, const std::string& song) {
    const Json& v = calls[key];
    if (!v.isInt())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json songs[" + song + "].calls." + key + " missing");
    return v;
}

Json strs(const std::vector<std::string>& v) { return m3::strArray(v); }

struct Cell {
    Json row = Json::object();  // the old cell dict (change kept apart)
    std::map<std::string, std::optional<double>> change;
};

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    const Json& steps = in.steps;
    const auto kinds = kindOrder(in);
    const auto songs = m3::strList(in.c("SONGS"));
    // catalog: analyze and export among result.commands[].id
    bool found = false;
    {
        const Call c = rd.call(need(steps, "catalog_call", "steps", "steps.json"), "catalog");
        if (!c.refused.empty())
            throw EvidenceError(kExitRefused, "entry.refused." + c.refused, "studio --help: " + c.refused + " " + c.path);
        if (!c.timeout() && c.code() == 0 && c.env) {
            bool a = false, e = false;
            for (const auto& cmd : needArray(rd.result(c, "--help"), "commands", "result", c.path).asArray()) {
                const Json& id = need(cmd, "id", "result.commands[]", c.path);
                a = a || id == Json("analyze");
                e = e || id == Json("export");
            }
            found = a && e;
        }
    }
    auto covRow = [](const std::string& song, const std::string& arm, const std::string& st) {
        Json r = Json::object();
        r["song"] = Json(song);
        r["arm"] = Json(arm);
        r["status"] = Json(st);
        return r;
    };
    if (!found) {
        Json cov = Json::array();
        for (const auto& s : songs) cov.push(covRow(s, "null", "no_command"));
        for (const auto& s : songs)
            for (const auto& k : kinds)
                for (int lv = 1; lv <= 3; ++lv) cov.push(covRow(s, k + "-" + std::to_string(lv), "no_command"));
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no `studio analyze` or `studio export` (R6-069) in this build");
        out.result["coverage"] = cov;
        return out;
    }
    const Json named = cardInputs(in, rd, need(steps, "cards_call", "steps", "steps.json"));
    const std::string text = perturbationsText(in, named);
    {
        const auto disk = readBytes(in.runDir / "perturbations.json");
        if (!disk || (*disk != text && *disk != [&] {
                std::string crlf;
                for (char ch : text) crlf += ch == '\n' ? std::string("\r\n") : std::string(1, ch);
                return crlf;
            }()))
            throw EvidenceError(kExitValidation, "entry.validation.perturbations",
                                "perturbations.json is missing or differs from the recorded cards (written before any arm)");
    }
    Json rule = ruleOf(in, named);
    rule["perturbations_sha256"] = Json(sha256(text));
    const Json namedObj = named.isNull() ? Json::object() : named;
    const Json& songSteps = need(steps, "songs", "steps", "steps.json");
    if (!songSteps.isArray() || songSteps.size() != songs.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json songs do not follow SONGS");
    std::vector<Cell> cells;
    Song sg{in, rd};
    for (std::size_t n = 0; n < songs.size(); ++n) {
        const std::string& id = songs[n];
        const Json& ss = songSteps.asArray()[n];
        if (!(ss["song"] == Json(id)))
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json songs[].song does not follow SONGS");
        const Json& calls = ss["calls"];
        Cell null;
        null.row["song"] = Json(id);
        null.row["arm"] = Json("null");
        null.row["status"] = Json("observed");
        const std::size_t nullAt = cells.size();
        cells.push_back(null);
        std::optional<Values> base, vp, v1, v2, w0;
        bool proj = false, m1 = false, m2 = false;
        auto truthy = [](const std::optional<Values>& v) { return v && !v->empty(); };
        std::string st = sg.analyze(needCall(calls, "analyze_plan", id), id, base);
        if (truthy(base)) st = sg.exportCall(needCall(calls, "export_project", id), id + "-project", proj);
        if (proj) st = sg.exportCall(needCall(calls, "export_smf1", id), id + "-smf1", m1);
        if (m1) st = sg.exportCall(needCall(calls, "export_smf2", id), id + "-smf2", m2);
        if (m2) st = sg.analyze(needCall(calls, "analyze_project", id), id + "-project", vp);
        if (truthy(vp)) st = sg.analyze(needCall(calls, "analyze_smf1", id), id + "-smf1", v1);
        if (truthy(v1)) st = sg.analyze(needCall(calls, "analyze_smf2", id), id + "-smf2", v2);
        if (!v2 && st == "observed")  // an analysis with no metric stopped the chain; the old aggregation raised
            throw EvidenceError(kExitValidation, "entry.validation.empty_metrics",
                                "an analysis of " + id + " reports no metric (result.report.metrics is empty)");
        if (!v2) {
            cells[nullAt].row["status"] = Json(st);
            for (const auto& k : kinds)
                for (int lv = 1; lv <= 3; ++lv) {
                    Cell c;
                    c.row["song"] = Json(id);
                    c.row["arm"] = Json(k + "-" + std::to_string(lv));
                    c.row["status"] = Json("not_reached");
                    cells.push_back(c);
                }
            continue;
        }
        if (!truthy(base) || !truthy(vp) || !truthy(v1))
            throw EvidenceError(kExitInternal, "entry.internal.chain", "E64 chain without a base");
        const auto crossing = moved(*base, *v1);
        std::vector<std::string> loss, rest;
        for (const auto& k : crossing) {
            const bool unknown = !v1->count(k) || v1->at(k).isNull();
            (unknown || namedObj.contains(k) ? loss : rest).push_back(k);
        }
        Json& nr = cells[nullAt].row;
        nr["moved_project"] = strs(moved(*base, *vp));
        nr["moved_smf"] = strs(moved(*v1, *v2));
        nr["format_loss"] = strs(loss);
        nr["moved_crossing"] = strs(rest);
        sg.tool(needCall(calls, "dump", id), "smf dump of " + id + " smf1");
        sg.tool(needCall(calls, "write_identity", id), "smf write of " + id + " writer identity");
        const std::string stW = sg.analyze(needCall(calls, "analyze_identity", id), id + "-identity", w0);
        const std::string writer = w0 ? (moved(*v1, *w0).empty() ? "observed" : "writer_moved") : stW;
        nr["writer_moved"] = w0 ? strs(moved(*v1, *w0)) : Json();
        const Json& cellSteps = ss["cells"];
        std::size_t ci = 0;
        for (const auto& k : kinds) {
            const Json& spec = in.c("KINDS")[k];
            const auto expected = m3::strList(spec["expected"]);
            for (std::size_t lv = 1; lv <= 3; ++lv) {
                Cell c;
                c.row["song"] = Json(id);
                c.row["arm"] = Json(k + "-" + std::to_string(lv));
                c.row["kind"] = Json(k);
                c.row["level"] = Json(static_cast<std::int64_t>(lv));
                c.row["strength"] = spec["strengths"].asArray().at(lv - 1);
                c.row["status"] = Json(writer);
                if (writer != "observed") {
                    cells.push_back(c);
                    continue;
                }
                if (!cellSteps.isArray() || ci >= cellSteps.size())
                    throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json songs[" + id + "].cells missing");
                const Json& cs = cellSteps.asArray()[ci++];
                if (!(cs["kind"] == Json(k)) || !(cs["level"] == Json(static_cast<std::int64_t>(lv))))
                    throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json cells do not follow KINDS");
                const std::string what = "lab perturb " + id + " " + k + "-" + std::to_string(lv);
                const Call pc = rd.call(cs["perturb"], what);
                sg.tool(cs["perturb"], what);
                const Json& pr = rd.result(pc, what);
                const Json& pst = needString(pr, "status", "result", pc.path);
                if (pst.asString() == "not_applicable") {
                    c.row["status"] = Json("not_applicable");
                    cells.push_back(c);
                    continue;
                }
                const Json& nChanged = need(pr, "moved", "result", pc.path);
                if (!nChanged.isInt())
                    throw EvidenceError(kExitValidation, "entry.validation.key_type", "key result.moved in " + pc.path + " is not an int");
                std::optional<Values> vals;
                c.row["status"] = Json(sg.analyze(cs["analyze"], id + "-" + k + "-" + std::to_string(lv), vals));
                if (vals) {
                    c.row["notes_changed"] = nChanged;
                    c.row["moved"] = strs(moved(*w0, *vals));
                    for (const auto& m : expected) {
                        const auto xi = w0->find(m);
                        const auto yi = vals->find(m);
                        const bool num = xi != w0->end() && yi != vals->end() && xs::isPyNumber(xi->second) &&
                                         xs::isPyNumber(yi->second);
                        c.change[m] = num ? std::optional<double>(std::fabs(xs::pyNumber(yi->second) - xs::pyNumber(xi->second)))
                                          : std::nullopt;
                    }
                }
                cells.push_back(c);
            }
        }
    }
    // aggregation
    std::vector<const Cell*> nulls;
    for (const auto& c : cells)
        if (c.row["arm"].asString() == "null" && c.row["status"].asString() == "observed") nulls.push_back(&c);
    std::map<std::string, std::vector<std::string>> movers;
    std::map<std::string, std::set<std::string>> where;
    std::map<std::string, std::int64_t> loss;
    for (const Cell* c : nulls) {
        for (const auto& [crossing, key] : std::vector<std::pair<const char*, const char*>>{
                 {"project", "moved_project"}, {"smf_to_smf", "moved_smf"}, {"plan_to_smf", "moved_crossing"}})
            for (const auto& m : m3::strList(c->row[key])) {
                auto& v = movers[m];
                const std::string song = c->row["song"].asString();
                if (std::find(v.begin(), v.end(), song) == v.end()) v.push_back(song);
                where[m].insert(crossing);
            }
    }
    for (const Cell* c : nulls)
        for (const auto& m : m3::strList(c->row["format_loss"])) ++loss[m];
    // graded
    Json rows = Json::array(), unexpected = Json::object();
    for (const auto& k : kinds) {
        const auto expected = m3::strList(in.c("KINDS")[k]["expected"]);
        std::vector<const Cell*> mine;
        for (const auto& c : cells)
            if (c.row["kind"].isString() && c.row["kind"].asString() == k && c.row["status"].asString() == "observed")
                mine.push_back(&c);
        for (const auto& metric : expected) {
            std::vector<std::pair<std::string, std::map<std::int64_t, std::optional<double>>>> perSong;
            for (const Cell* c : mine) {
                const std::string song = c->row["song"].asString();
                auto it = std::find_if(perSong.begin(), perSong.end(), [&](const auto& p) { return p.first == song; });
                if (it == perSong.end()) {
                    perSong.push_back({song, {}});
                    it = perSong.end() - 1;
                }
                it->second[c->row["level"].asInt()] = c->change.at(metric);
            }
            std::int64_t full = 0, mono = 0;
            std::vector<double> x, y;
            for (const auto& [song, v] : perSong) {
                if (v.size() != 3) continue;
                bool known = true;
                for (const auto& [l, val] : v) known = known && val.has_value();
                if (!known) continue;
                ++full;
                const double a = *v.at(1), b = *v.at(2), cc = *v.at(3);
                mono += a <= b && b <= cc && cc > 0;
                for (std::int64_t l = 1; l <= 3; ++l) {
                    x.push_back(static_cast<double>(l));
                    y.push_back(*v.at(l));
                }
            }
            const double rho = xs::spearman(x, y);
            Json r = Json::object();
            r["kind"] = Json(k);
            r["metric"] = Json(metric);
            r["n_songs"] = Json(full);
            r["monotone"] = Json(mono);
            r["monotone_share"] = full ? Json(pyRound(static_cast<double>(mono) / static_cast<double>(full), 6)) : Json();
            r["spearman"] = std::isnan(rho) ? Json() : Json(pyRound(rho, 6));
            rows.push(r);
        }
        std::map<std::string, std::set<std::string>> extra;
        for (const Cell* c : mine)
            for (const auto& m : m3::strList(c->row["moved"]))
                if (std::find(expected.begin(), expected.end(), m) == expected.end()) extra[m].insert(c->row["song"].asString());
        Json u = Json::array();
        for (const auto& [m, s] : extra) {
            Json e = Json::object();
            e["metric"] = Json(m);
            e["songs"] = Json(static_cast<std::int64_t>(s.size()));
            u.push(e);
        }
        unexpected[k] = u;
    }
    Json recCells = Json::array(), coverage = Json::array();
    for (const auto& c : cells) {
        recCells.push(c.row);
        coverage.push(covRow(c.row["song"].asString(), c.row["arm"].asString(), c.row["status"].asString()));
    }
    Json record = Json::object();
    record["perturbations_sha256"] = rule["perturbations_sha256"];
    record["cells"] = recCells;
    writeRunJson(in, out, "cells.json", record);
    Json lossJ = Json::object();
    for (const auto& [m, n] : loss) lossJ[m] = Json(n);
    std::set<std::string> writerMoved;
    for (const Cell* c : nulls)
        if (c->row["writer_moved"].isArray() && c->row["writer_moved"].size()) writerMoved.insert(c->row["song"].asString());
    Json secondary = Json::object();
    secondary["graded"] = rows;
    secondary["unexpected"] = unexpected;
    secondary["format_loss"] = lossJ;
    secondary["format_loss_rule"] = rule;
    secondary["writer_moved"] = strs({writerMoved.begin(), writerMoved.end()});
    secondary["notes"] = Json(
        "Spearman between strength level (1, 2, 3) and |change| over songs x levels; monotone = "
        "|change| non-decreasing over the levels and above 0 at level 3 (descriptions, no test)");
    Json movedMetrics = Json::array(), invalid = Json::array();
    for (const auto& [m, s] : movers) {
        Json e = Json::object();
        e["metric"] = Json(m);
        e["songs"] = strs(s);
        e["crossings"] = strs({where[m].begin(), where[m].end()});
        movedMetrics.push(e);
        invalid.push(Json(m));
    }
    Json primary = Json::object();
    primary["metric"] = Json(
        "registry metrics with a null-control violation on any song (a move in the project or SMF -> "
        "SMF round trip, or a move on the plan -> SMF crossing that is not format loss)");
    primary["estimate"] = Json(static_cast<std::int64_t>(movers.size()));
    primary["moved_metrics"] = movedMetrics;
    primary["invalid_until_fixed"] = invalid;
    primary["n_songs"] = Json(static_cast<std::int64_t>(nulls.size()));
    primary["mde"] = Json("not_applicable: check on a frozen set (no interval, no p)");
    Json& res = out.result;
    res["primary"] = primary;
    res["secondary"] = secondary;
    res["coverage"] = coverage;
    if (!movers.empty()) {
        std::string list;
        for (const auto& [m, s] : movers) list += (list.empty() ? "" : ", ") + m;
        res["outcome"] = Json("contrary");
        res["reason"] = Json(std::to_string(movers.size()) + " metric(s) violate the null control: " + list);
        return out;
    }
    std::int64_t unobserved = 0;
    for (const auto& c : coverage.asArray()) unobserved += c["status"].asString() != "observed";
    if (unobserved) {
        res["outcome"] = Json("not_estimable");
        res["reason"] = Json(std::to_string(unobserved) + " of " + std::to_string(coverage.size()) + " cells not observed");
        return out;
    }
    res["outcome"] = Json("support");
    return out;
}

}  // namespace

namespace m3 {

// `entry step --entry E64`: perturbations (--call <metrics card>) and writer (--call <smf1 analyze> --call <identity
// analyze>).
Json e64Step(const std::string& step, const EntryInput& in, const std::vector<std::int64_t>& calls) {
    EntryOutput scratch;
    Reader rd{in, scratch};
    Json r = Json::object();
    if (step == "perturbations" && calls.size() == 1) {
        const Json named = cardInputs(in, rd, Json(calls[0]));
        const std::string text = perturbationsText(in, named);
        if (!writeText(in.runDir / "perturbations.json", text))
            throw EvidenceError(kExitIo, "entry.io.write", "cannot write perturbations.json");
        r["sha256"] = Json(sha256(text));
        return r;
    }
    if (step == "writer" && calls.size() == 2) {
        Song sg{in, rd};
        std::optional<Values> v1, w0;
        const std::string s1 = sg.analyze(Json(calls[0]), "smf1", v1);
        if (!v1) throw EvidenceError(kExitValidation, "entry.validation.steps", "writer step: the smf1 analysis is not observed");
        const std::string sw = sg.analyze(Json(calls[1]), "identity", w0);
        r["writer"] = Json(w0 ? (moved(*v1, *w0).empty() ? "observed" : "writer_moved") : sw);
        return r;
    }
    throw EvidenceError(kExitUsage, "entry.usage.step", "E64 steps: perturbations --call N, writer --call N --call M");
}

}  // namespace m3

EntryDef e64Entry() {
    EntryDef e;
    e.id = "E64";
    e.summary = "X6b metric null control and graded perturbations on varied material (MG-818, R6-228; migrated by MG-938)";
    e.constants = constants();
    e.methods = {"spearman (descriptive)"};
    e.deviations = {};
    e.analyze = analyze;
    return e;
}

}  // namespace mgevidence::entries
