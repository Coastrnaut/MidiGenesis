// E65 X2c adherence over the non-default genre presets (MG-819, R6-229; migrated by MG-949, Round 7 M8): the analysis
// of scripts/experiments/e65/analysis.py up to the R7 rewrite, ported literally over recorded studio results.
//
// The step list writes each re-targeted brief (the sidecar with `hints.genre` replaced) and makes the old calls: the
// catalog, the probe (the first brief with no genre: the build's default and preset list), then per preset and brief
// `song create --until generate` and, when that realisation gave a genre block with exit 0, `adherence`. It asks
// `entry step --step presets` for the preset list after the probe. This file turns every recorded cell into its status
// (observed, no genre block, excluded), the preset used and announced, and the adherence pass; writes per-preset.json;
// and returns the silent fallbacks (the primary) with the pass rate, announced fallbacks and presets below the default
// per preset. Counts and proportions only: no test, no interval, no p.
//
// Studio keys (condition 10): every key the old script read with `.get()` keeps its old default; `default` and
// `available` of the probe's genre block are indexed as the old script did after its checks; the catalog ids as in
// m8::catalogIds. Test mode only: BRIEFS, SEED and PRESET_LIMIT (the old bounded run's `[:1]`) are overridable.
#include "entry.h"
#include "m4common.h"
#include "m8common.h"
#include "pyjson.h"

#include <optional>

namespace mgevidence::entries {

namespace {

using mg::Json;
using m4::Call;
using m4::Reader;
using m8::object;
using m8::truthy;

std::vector<std::string> briefs24() {
    std::vector<std::string> b;
    for (int n = 1; n <= 24; ++n) b.push_back(std::string("main-") + (n < 10 ? "0" : "") + std::to_string(n));
    return b;
}

std::vector<Constant> constants() {
    return {
        {"BRIEFS", m4::strArray(briefs24()), true},
        {"SEED", Json(std::int64_t{20261203}), true},
        {"PRESETS_EXPECTED", Json(std::int64_t{23}), false},
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SIDECARS", Json("tests/fixtures/r6/main/sidecars"), false},
        {"PRESET_LIMIT", Json(), true},  // test mode only: keep the first N non-default presets (null = all)
    };
}

// One realised cell as realise() returned it: (status, genre block or None, pass or None).
struct Cell {
    std::string status;
    Json genre;   // null = None
    Json passed;  // null = None
};

Cell realise(Reader& rd, const Json& row) {
    const std::string unit = m4::pyStr(need(row, "preset", "steps", "steps.json")) + "|" +
                             m4::pyStr(need(row, "brief", "steps", "steps.json"));
    const Call c = rd.call(row["create_call"]);
    if (!c.ok()) {
        rd.exclude(unit, "recorded input " + c.refused);
        return {"excluded:recorded input " + c.refused, Json(), Json()};
    }
    if (c.timeout || !c.env) {
        rd.exclude(unit, c.timeout ? "timeout" : "crash exit " + c.codeText());
        return {c.timeout ? "excluded:timeout" : "excluded:exit " + c.codeText(), Json(), Json()};
    }
    const Json genre = m8::orObject((*c.env)["result"])["genre"];
    if (!genre.isObject() || !genre.asObject().count("used")) return {"no_genre_block", Json(), Json()};
    if (c.code != 0) return {"observed", genre, Json(false)};  // a refused realisation counts against the preset
    const Call a = rd.call(row["adherence_call"]);
    if (!a.ok()) {
        rd.exclude(unit + "|adherence", "recorded input " + a.refused);
        return {"excluded:recorded input " + a.refused, genre, Json()};
    }
    if (a.timeout || !a.env) {
        rd.exclude(unit + "|adherence", a.timeout ? "timeout" : "crash exit " + a.codeText());
        return {a.timeout ? "excluded:timeout" : "excluded:exit " + a.codeText(), genre, Json()};
    }
    return {"observed", genre, Json(m8::orObject((*a.env)["result"])["outcome"] == Json("pass"))};
}

// The probe's answer: the default and the non-default presets (after PRESET_LIMIT), or the coverage status.
struct Presets {
    bool ok = false;
    std::string status;  // when not ok
    Json def;
    std::vector<Json> presets;
};

Presets presetsOf(const EntryInput& in, Reader& rd) {
    Presets p;
    const Json& probeRow = needObject(in.steps, "probe", "steps", "steps.json");
    const Cell probe = realise(rd, probeRow);
    if (probe.status != "observed" || !truthy(probe.genre["default"]) || !probe.genre["available"].isArray()) {
        p.status = probe.status != "observed" ? probe.status : "no_preset_list";
        return p;
    }
    p.ok = true;
    p.def = probe.genre["default"];
    for (const auto& x : probe.genre["available"].asArray())
        if (!m8::pyEq(x, p.def)) p.presets.push_back(x);
    const Json& limit = in.c("PRESET_LIMIT");
    if (limit.isInt() && limit.asInt() >= 0 && static_cast<std::size_t>(limit.asInt()) < p.presets.size())
        p.presets.resize(static_cast<std::size_t>(limit.asInt()));
    return p;
}

Json stepPresets(const EntryInput& in) {
    EntryOutput scratch;
    Reader rd{in, scratch};
    const Presets p = presetsOf(in, rd);
    return object({{"ok", Json(p.ok)}, {"default", p.def}, {"presets", Json(mg::JsonArray(p.presets.begin(), p.presets.end()))}});
}

Json rate(std::int64_t n, std::int64_t d) {
    return d ? Json(pyRound(static_cast<double>(n) / static_cast<double>(d), 6)) : Json();
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    Reader rd{in, out};
    if (!m8::catalogIds(rd, in.steps["help_call"]).count("song create")) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("no offline realisation command (`studio song create`, MG-696) in this build")},
                             {"coverage", Json(mg::JsonArray{object({{"unit", Json("all presets x 24 briefs")},
                                                                     {"status", Json("no_realisation_command")}})})}});
        return out;
    }
    const auto& briefs = in.c("BRIEFS").asArray();
    const Presets p = presetsOf(in, rd);
    if (!p.ok) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json("the realisation result names no default or available presets")},
                             {"coverage", Json(mg::JsonArray{object({{"unit", Json("probe " + m4::pyStr(briefs.at(0)))},
                                                                     {"status", Json(p.status)}})})}});
        return out;
    }
    std::vector<Json> all = {p.def};
    all.insert(all.end(), p.presets.begin(), p.presets.end());
    const auto& listed = needArray(in.steps, "cells", "steps", "steps.json").asArray();
    if (listed.size() != all.size() * briefs.size())
        throw EvidenceError(kExitValidation, "entry.validation.input", "steps.json lists another number of cells");
    Json coverage = Json::array();
    std::vector<Json> cells;
    std::size_t i = 0;
    for (const auto& preset : all)
        for (const auto& brief : briefs) {
            const Json& row = listed[i++];
            if (!(row["preset"] == preset) || !(row["brief"] == brief))
                throw EvidenceError(kExitValidation, "entry.validation.input", "steps.json cells are not in the plan order");
            const Cell c = realise(rd, row);
            Json r = object({{"preset", preset}, {"brief", brief}, {"seed", in.c("SEED")}, {"status", Json(c.status)}});
            if (!c.genre.isNull()) {
                const Json used = c.genre["used"];
                const bool announced = truthy(c.genre["fallback_announced"]);
                const bool other = !m8::pyEq(used, preset);
                r["used"] = used;
                r["announced"] = Json(announced && other);
                r["silent"] = Json(other && !announced);
                r["passed"] = c.passed;
            }
            coverage.push(object({{"preset", preset}, {"brief", brief}, {"status", Json(c.status)}}));
            cells.push_back(r);
        }
    std::vector<Json> table;
    for (const auto& preset : all) {
        std::int64_t observed = 0, npass = 0, announced = 0, silent = 0;
        for (const auto& c : cells)
            if (m8::pyEq(c["preset"], preset) && c["status"] == Json("observed")) {
                ++observed;
                npass += truthy(c["passed"]) ? 1 : 0;
                announced += truthy(c["announced"]) ? 1 : 0;
                silent += truthy(c["silent"]) ? 1 : 0;
            }
        table.push_back(object({{"preset", preset}, {"default", Json(m8::pyEq(preset, p.def))},
                                {"cells", Json(static_cast<std::int64_t>(briefs.size()))}, {"observed", Json(observed)},
                                {"pass", Json(npass)}, {"pass_rate", rate(npass, observed)}, {"announced", Json(announced)},
                                {"silent", Json(silent)}}));
    }
    const Json base = table[0]["pass_rate"];
    for (std::size_t t = 1; t < table.size(); ++t) {
        const Json& pr = table[t]["pass_rate"];
        table[t]["below_default"] = Json(!base.isNull() && !pr.isNull() && pr.asDouble() < base.asDouble());
    }
    const std::int64_t expected = in.c("PRESETS_EXPECTED").asInt();
    const std::int64_t found = static_cast<std::int64_t>(p.presets.size());
    writeRunJson(in, out, "per-preset.json",
                 object({{"default", p.def}, {"default_pass_rate", base}, {"presets_expected", Json(expected)},
                         {"presets_found", Json(found)}, {"presets", Json(mg::JsonArray(table.begin(), table.end()))}}));
    Json silentCells = Json::array();
    std::vector<std::string> named;
    for (const auto& c : cells)
        if (truthy(c["silent"])) {
            silentCells.push(object({{"preset", c["preset"]}, {"brief", c["brief"]}, {"used", c["used"]}}));
            named.push_back(m4::pyStr(c["preset"]) + "/" + m4::pyStr(c["brief"]));
        }
    Json perPreset = Json::array(), below = Json::array();
    std::int64_t announcedTotal = 0, nCells = 0;
    for (std::size_t t = 1; t < table.size(); ++t) {
        perPreset.push(table[t]);
        if (truthy(table[t]["below_default"])) below.push(table[t]["preset"]);
        announcedTotal += table[t]["announced"].asInt();
        nCells += table[t]["cells"].asInt();
    }
    Json secondary = object({{"per_preset", perPreset}, {"default_preset", table[0]}, {"below_default", below},
                             {"announced_total", Json(announcedTotal)}});
    if (found != expected)
        secondary["deviation"] = Json(std::to_string(found) + " non-default presets in this build (E65 states " +
                                      std::to_string(expected) + ")");
    std::int64_t unobserved = 0;
    for (const auto& c : coverage.asArray()) unobserved += c["status"] == Json("observed") ? 0 : 1;
    if (unobserved) {
        out.result = object({{"outcome", Json("not_estimable")},
                             {"reason", Json(std::to_string(unobserved) + " of " + std::to_string(coverage.size()) +
                                             " cells not observed")},
                             {"coverage", coverage}, {"secondary", secondary}});
        return out;
    }
    const std::int64_t nSilent = static_cast<std::int64_t>(silentCells.size());
    out.result = object({
        {"outcome", Json(nSilent ? "contrary" : "support")},
        {"primary", object({{"metric", Json("silent fallbacks (realisations that used another preset without announcing it)")},
                            {"estimate", Json(nSilent)}, {"silent_cells", silentCells}, {"n_cells", Json(nCells)},
                            {"mde", Json("not_applicable: check on a frozen set (no interval, no p)")}})},
        {"secondary", secondary},
        {"coverage", coverage},
    });
    if (nSilent) out.result["reason"] = Json(std::to_string(nSilent) + " silent fallback(s): " + m8::join(named, ", "));
    return out;
}

}  // namespace

EntryDef e65Entry() {
    EntryDef e;
    e.id = "E65";
    e.summary = "X2c adherence over the non-default genre presets (MG-819, R6-229; migrated by MG-949)";
    e.constants = constants();
    e.methods = {};
    e.deviations = {};
    e.analyze = analyze;
    e.steps = {{"presets", stepPresets}};
    return e;
}

}  // namespace mgevidence::entries
