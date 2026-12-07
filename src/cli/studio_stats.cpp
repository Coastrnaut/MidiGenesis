// MG-898..MG-902 (Round 7 G7a): the `studio stats` group, the command face of the stats.py C++ port
// (include/midigenesis/analysis/experiment_stats.h). Offline, read-only, no song needed; results in the mg.studio.cli/1
// envelope. Contracts: specs/898-*/contracts/stats-describe.md and the contracts of MG-899..MG-902. Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

// ---------------------------------------------------------------- stats describe (MG-898)
Result<Json> cmdDescribe(Invocation& inv) {
    (void)inv;
    Json r = Json::object();
    r["schema"] = "mg.stats.describe/1";
    r["source"] = "scripts/experiments/stats.py";
    r["constants"] = xstats::registeredConstants();
    Json m = Json::object();
    for (const auto& [id, fn] : xstats::validatedMethods()) m[id] = fn;
    r["validated_methods"] = m;
    Json t = Json::object();
    t["closed"] = xstats::kToleranceClosed;
    t["resampled"] = xstats::kToleranceResampled;
    r["tolerance"] = t;
    Json g = Json::object();
    g["bootstrap"] = "xoshiro256** RandomStream (splitmix64 seeding), stats.py _draw";
    g["power_permutation_multiverse"] = "MT19937 random.Random port (CPython 3.12)";
    r["generators"] = g;
    return r;
}

CatalogInfo describeCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "source", "constants", "validated_methods", "tolerance", "generators"],
        "properties": {
        "schema": {"type": "string", "enum": ["mg.stats.describe/1"]},
        "source": {"type": "string"},
        "constants": {"type": "object", "description": "every registered constant of the statistics module under its stats.py name (one source, research B1)"},
        "validated_methods": {"type": "object", "description": "validated method id -> stats.py function (VALIDATED_METHODS)"},
        "tolerance": {"type": "object", "required": ["closed", "resampled"], "properties": {"closed": {"type": "number"}, "resampled": {"type": "number"}}},
        "generators": {"type": "object", "required": ["bootstrap", "power_permutation_multiverse"], "properties": {
            "bootstrap": {"type": "string"}, "power_permutation_multiverse": {"type": "string"}}}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "stats", "describe", "--json"}, 0, "registered constants and validated method ids of the statistics module"},
                  {{"studio", "stats", "describe", "extra", "--json"}, 2, "an extra word is a usage error"}};
    return c;
}

}  // namespace

void addStatsCommands(Registry& r) {
    CommandRow d{"stats describe", "registered constants and validated method ids of the experiment statistics module (no song needed)", nullptr,
                 false, {0, 1, 2}, cmdDescribe};
    d.catalog = describeCatalog();
    d.songOptional = true;
    r.add(std::move(d));
}

}  // namespace mg::studio
