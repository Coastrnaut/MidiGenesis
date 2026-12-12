// MG-904 (Round 7 G7b): `studio stats multiverse`, the specification curve of a frozen primary from its raw table, equal
// to stats.py specification_curve and curve_svg (include/midigenesis/analysis/experiment_stats.h). Reads only; writes no
// file. Contract: specs/904-mg-904-studio-stats-multiverse/contracts/stats-multiverse.md. Qt-free.
#include <cmath>
#include <set>
#include <stdexcept>
#include <string>

#include "studio_core.h"
#include "studio_stats_shared.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {

using namespace stats_shared;

Result<Json> refuse(const std::string& why) { return Result<Json>::fail("studio.usage.data", why); }

bool numericFinite(const Json& v) { return xstats::isPyNumber(v) && std::isfinite(xstats::pyNumber(v)); }

bool pyNumEqual(const Json& a, const Json& b) {
    if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
    return xstats::pyNumber(a) == xstats::pyNumber(b);
}

Result<Json> cmdMultiverse(Invocation& inv) {
    auto merged = mergeData(inv.params);
    if (!merged.ok()) return merged;
    const Json p = merged.value();
    static const std::set<std::string> known = {"declaration", "declaration_file", "raw", "manifest", "result", "frozen_estimate"};
    for (const auto& [k, v] : p.asObject())
        if (!known.count(k)) return usage("unknown param '" + k + "'");
    if (p.contains("declaration") == p.contains("declaration_file")) return usage("give exactly one of declaration or declaration_file (--declaration)");
    if (!p["raw"].isString()) return usage("raw (--raw FILE) is required: the raw table file");
    for (const char* k : {"declaration_file", "manifest", "result"})
        if (p.contains(k) && !p[k].isString()) return usage(std::string(k) + " must be a file path");
    if (p.contains("frozen_estimate") && !(p["frozen_estimate"].isNumber() && std::isfinite(p["frozen_estimate"].asDouble())))
        return usage("frozen_estimate must be a finite number");

    // ---- checks in the stats.py multiverse_main order (research D8) ----
    Json decl;
    if (p.contains("declaration")) {
        decl = p["declaration"];
    } else {
        std::string text;
        if (!readFileBytes(p["declaration_file"].asString(), text)) return refuse("declaration unreadable: the file cannot be read");
        auto parsed = Json::parse(text);
        if (!parsed.ok()) return refuse("declaration unreadable: the file is not JSON");
        decl = parsed.value();
    }
    if (!decl.isObject() || !decl["raw"].isString()) return refuse("declaration names no raw table");
    std::string rawBytes;
    if (!readFileBytes(p["raw"].asString(), rawBytes)) return refuse("raw table " + decl["raw"].asString() + " missing (the --raw file cannot be read)");
    const std::string rawSha = sha256Hex(rawBytes);
    if (!decl["raw_sha256"].isString() || decl["raw_sha256"].asString() != rawSha)
        return refuse("raw table sha256 differs from the declaration (copied from the run's manifest)");
    if (p.contains("manifest")) {
        std::string text;
        if (!readFileBytes(p["manifest"].asString(), text)) return refuse("manifest unreadable: the file cannot be read");
        auto man = Json::parse(text);
        if (!man.ok() || !man.value().isObject()) return refuse("manifest unreadable: the file is not a JSON object");
        const Json want = man.value()["raw_tables"]["raw.json"];
        if (!want.isString() || want.asString().empty()) return refuse("raw table not listed in the source manifest (raw_tables)");
        if (want.asString() != rawSha) return refuse("raw table sha256 " + rawSha + " differs from the source manifest " + want.asString());
    }
    auto rawParsed = Json::parse(rawBytes);
    if (!rawParsed.ok()) return refuse("raw table is not JSON");
    const Json raw = rawParsed.value();
    if (!raw.isObject() || !raw["schema"].isString() || raw["schema"].asString() != "mg.multiverse.raw/1")
        return refuse("raw table schema is not mg.multiverse.raw/1");
    const Json rows = raw["rows"];
    Json frozen;
    std::string source = "declaration";
    try {
        const auto problems = xstats::validateMultiverse(decl, rows);
        if (!problems.empty()) {
            std::string why;
            for (const auto& s : problems) why += (why.empty() ? "" : "; ") + s;
            return refuse(why);
        }
        frozen = decl.contains("frozen_estimate") ? decl["frozen_estimate"] : Json();
        if (p.contains("frozen_estimate")) {
            if (!frozen.isNull() && !pyNumEqual(frozen, p["frozen_estimate"])) return refuse("frozen_estimate param differs from the declaration");
            if (frozen.isNull()) frozen = p["frozen_estimate"];
        }
        if (p.contains("result")) {
            Json stored;
            std::string text;
            if (readFileBytes(p["result"].asString(), text))
                if (auto res = Json::parse(text); res.ok() && res.value().isObject()) stored = res.value()["primary"]["estimate"];
            if (!numericFinite(stored)) return refuse("result.json holds no numeric primary.estimate");
            if (!frozen.isNull() && !pyNumEqual(frozen, stored)) return refuse("frozen_estimate in the declaration differs from result.json");
            frozen = stored;
            source = "result.json";
        }
        if (frozen.isNull()) return refuse("no frozen estimate: no result.json and no frozen_estimate in the declaration");
        Json r = Json::object();
        r["schema"] = "mg.stats.multiverse/1";
        const Json curve = xstats::specificationCurve(decl, rows, frozen, source);
        const std::string svg = xstats::curveSvg(curve);
        r["curve"] = curve;
        r["svg"] = svg;
        r["svg_sha256"] = sha256Hex(svg);
        r["raw_sha256"] = rawSha;
        Json overrides = Json::object();
        if (decl.contains("resamples") && !(decl["resamples"].isInt() && decl["resamples"].asInt() == xstats::kMultiverseResamples)) {
            Json o = Json::object();
            o["registered"] = xstats::kMultiverseResamples;
            o["given"] = decl["resamples"];
            overrides["MULTIVERSE_RESAMPLES"] = o;
        }
        r["overrides"] = overrides;
        return r;
    } catch (const std::exception& e) {
        return Result<Json>::fail("studio.stats.oracle_error", e.what());
    }
}

CatalogInfo multiverseCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "data": {"type": "string", "description": "JSON object file with the same params; its keys fill the ones not given inline"},
        "declaration": {"type": "object", "description": "inline mg.multiverse.declaration/1 (or --declaration FILE)"},
        "declaration_file": {"type": "string", "description": "--declaration FILE: the declaration as JSON (read only)"},
        "raw": {"type": "string", "description": "--raw FILE (required): the mg.multiverse.raw/1 raw table; its bytes must hash to the declaration's raw_sha256 (read only)"},
        "manifest": {"type": "string", "description": "--manifest FILE: the source run's manifest.json; raw_tables['raw.json'] must list the raw table's sha256 (read only)"},
        "result": {"type": "string", "description": "--result FILE: the source run's result.json; its numeric primary.estimate is the frozen estimate (read only)"},
        "frozen_estimate": {"type": "number", "description": "frozen estimate when the declaration has none (equal to the declared one when both are given)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "curve", "svg", "svg_sha256", "raw_sha256", "overrides"], "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.multiverse/1"]},
        "curve": {"type": "object", "description": "stats.py specification_curve: mg.multiverse.curve/1 (estimates, intervals and p values are numbers or null; NaN and infinities as null)"},
        "svg": {"type": "string", "description": "stats.py curve_svg(curve), byte for byte"},
        "svg_sha256": {"type": "string"},
        "raw_sha256": {"type": "string", "description": "sha256 of the raw table bytes (checked against the declaration and the manifest)"},
        "overrides": {"type": "object", "description": "registered constants given another value: {NAME: {registered, given}}"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "multiverse", "--json"}, 2, "the raw table and a declaration are required"},
                  {{"studio", "stats", "multiverse", "--params", R"({"declaration": {}})", "--json"}, 2, "--raw FILE is required"}};
    return c;
}

}  // namespace

void addStatsMultiverseCommand(Registry& r) {
    CommandRow mv{"stats multiverse", "specification curve and SVG of a frozen primary from its raw table, equal to stats.py (no song needed; writes no file)",
                  nullptr, false, {0, 1, 2}, cmdMultiverse};
    mv.catalog = multiverseCatalog();
    mv.songOptional = true;
    r.add(std::move(mv));
}

}  // namespace mg::studio
