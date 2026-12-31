// `studio metrics card <id>|--all` (MG-730, R6-199; paper reason C13-R1): the validity card of a registered metric
// (MG-646 construct, evidence status, reference, known failure modes, "diagnostic, not quality"), its one card text
// (analysis::metricCardText, the same text the MCP metrics catalog and the Compare metrics tooltip show) and its MG-712
// relation declarations. Card data is read from the registry only; nothing is copied. Needs no song. Exit codes from
// the R6-061 table: 0 ok, 2 usage (studio.usage.metric_id), 5 validation (studio.validation.unknown_metric). Qt-free,
// offline: no provider, no network.
// MG-733 (R6-147) adds to this one card surface: the definition fields and the result fields (analysis/metric_cards),
// `--results <file>[,<file>...]` (validity-results files; each non-`untested` field cites file, sha256 and entry hash)
// and `--markdown <folder>` with `--overwrite` (one page per metric and index.md, --all only). Exit codes: 2 usage
// (studio.usage.metric_id, .markdown, .results), 3 (studio.io.results, studio.io.output), 5 (studio.validation.results,
// .unknown_metric), 7 (studio.output.exists: a page exists, nothing written).
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/metric_cards.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/platform.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;

constexpr const char* kCardsSchema = "midigenesis.r6.metric_cards.v1";

// The --results files, read and validated. A path must be relative and stay inside the working folder (the citation
// is the path as given, so no personal path reaches a card).
Result<analysis::CardResults> loadResults(const Json& param) {
    std::vector<analysis::CardResultInput> inputs;
    if (param.isString()) {
        std::stringstream list(param.asString());
        std::string item;
        while (std::getline(list, item, ',')) {
            if (item.empty())
                return Result<analysis::CardResults>::fail("studio.usage.results", "--results holds an empty file name");
            const fs::path p(item);
            bool up = false;
            for (const auto& part : p.lexically_normal()) up = up || part == "..";
            if (p.is_absolute() || p.has_root_name() || p.has_root_directory() || up)
                return Result<analysis::CardResults>::fail("studio.usage.results",
                                                           "--results paths must be relative to the working folder (the repository root) and stay inside it: " + item);
            std::ifstream f(p, std::ios::binary);
            if (!f) return Result<analysis::CardResults>::fail("studio.io.results", "cannot read the result file " + p.lexically_normal().generic_string());
            std::ostringstream o;
            o << f.rdbuf();
            inputs.push_back({p.lexically_normal().generic_string(), o.str()});
        }
    }
    auto r = analysis::parseCardResults(inputs);
    if (!r.ok()) return Result<analysis::CardResults>::fail("studio.validation.results", r.error().message);
    return r;
}

// --markdown: every page is checked before any is written, so a refusal writes nothing.
Result<Json> writePages(Invocation& inv, const std::string& folder, bool overwrite, const analysis::CardResults& results) {
    std::error_code ec;
    if (!fs::is_directory(fs::path(folder), ec)) return Result<Json>::fail("studio.io.output", "the markdown folder does not exist; create it first");
    std::vector<std::pair<fs::path, std::string>> pages;
    for (const auto& m : analysis::metricRegistry())
        pages.push_back({fs::path(folder) / analysis::metricCardPageName(m.id), analysis::metricCardMarkdown(m, results)});
    pages.push_back({fs::path(folder) / "index.md", analysis::metricCardsIndexMarkdown(results)});
    if (!overwrite)
        for (const auto& [p, text] : pages)
            if (fs::exists(p, ec))
                return Result<Json>::fail("studio.output.exists", "the page " + p.filename().generic_string() + " exists; give --overwrite to replace the pages");
    for (const auto& [p, text] : pages) {
        if (inv.dryRun) break;  // MG-5008
        // MG-4760: written only when the whole page is on the disk; an older page stays when it fails
        const Status st = platform::saveAtomic(p, text);
        if (!st && st.error().code == "io.folder_flush") inv.warnFolderNotFlushed(st.error().message);
        else if (!st) return Result<Json>::fail("studio.io.output", "cannot write the page " + p.filename().generic_string());
    }
    Json j = Json::object();
    j["folder"] = folder;
    j["written"] = Json(static_cast<std::uint64_t>(inv.dryRun ? 0 : pages.size()));
    return j;
}

Result<Json> cmdMetricCard(Invocation& inv) {
    const Json& args = inv.params["args"];
    const bool all = inv.params["all"].asBool();
    std::string id;
    if (inv.params["id"].isString()) id = inv.params["id"].asString();
    const std::size_t words = args.isArray() ? args.size() : 0;
    if (words > 1 || (words == 1 && !id.empty()))
        return Result<Json>::fail("studio.usage.metric_id", "give exactly one metric id: studio metrics card <id> or --all");
    if (words == 1 && args.asArray()[0].isString()) id = args.asArray()[0].asString();
    if (all == !id.empty())
        return Result<Json>::fail("studio.usage.metric_id", "give one metric id or --all: studio metrics card <id>|--all");
    const bool markdown = inv.params["markdown"].isString();
    if (markdown && !all) return Result<Json>::fail("studio.usage.markdown", "--markdown writes every card: give --all");
    auto results = loadResults(inv.params["results"]);
    if (!results.ok()) return Result<Json>::fail(results.error().code, results.error().message);
    if (all) {
        Json cards = Json::array();
        for (const auto& m : analysis::metricRegistry()) cards.push(analysis::metricCardFullJson(m, results.value()));
        Json j = Json::object();
        j["schema"] = kCardsSchema;
        j["count"] = Json(static_cast<std::uint64_t>(cards.size()));
        j["cards"] = cards;
        if (markdown) {
            auto pages = writePages(inv, inv.params["markdown"].asString(), inv.params["overwrite"].asBool(), results.value());
            if (!pages.ok()) return pages;
            j["pages"] = pages.value();
        }
        return j;
    }
    const analysis::MetricSpec* m = analysis::findMetricSpec(id);
    if (!m) return Result<Json>::fail("studio.validation.unknown_metric", "no registered metric has the id '" + id + "'");
    return analysis::metricCardFullJson(*m, results.value());
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo metricCardCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 256},
                 "description": "the metric id (positional word), e.g. harmony.scale_alignment"},
        "id": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the metric id, request form"},
        "all": {"type": "boolean", "description": "every registered metric's card in registry order (--all)"},
        "results": {"type": "string", "minLength": 1, "maxLength": 4096,
                    "description": "validity-results files (midigenesis.r6.metric_card_results.v1), comma-separated, relative to the working folder"},
        "markdown": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing folder for one page per metric and index.md (--all only)"},
        "overwrite": {"type": "boolean", "description": "replace existing pages"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema"], "description":
        "one card document (midigenesis.r6.metric_card.v1: id, family, kind, card, relations, definition, results) or, with --all, midigenesis.r6.metric_cards.v1 {count, cards, pages}",
        "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.r6.metric_card.v1", "midigenesis.r6.metric_cards.v1"]},
        "id": {"type": "string"}, "family": {"type": "string"}, "kind": {"type": "string"},
        "card": {"type": "object", "required": ["construct", "evidence_status", "reference", "known_failure_modes", "interpretation", "text"],
            "properties": {"construct": {"type": "string"},
            "evidence_status": {"type": "string", "enum": ["checked", "literature-only", "unchecked"]},
            "reference": {"type": "string"}, "known_failure_modes": {"type": "string"},
            "interpretation": {"type": "string", "enum": ["diagnostic, not quality"]}, "text": {"type": "string"}}},
        "relations": {"type": "array", "items": {"type": "object", "required": ["relation", "kind", "map", "tolerance", "reason"], "properties": {
            "relation": {"type": "string"}, "kind": {"type": "string"}, "map": {"type": "string"}, "tolerance": {"type": "number"},
            "reason": {"type": "string"}}}},
        "definition": {"type": "object", "required": ["formula", "units", "scope", "direction", "unknown_when", "source"], "properties": {
            "formula": {"type": "string"}, "units": {"type": "string"}, "scope": {"type": "string"}, "direction": {"type": "string"},
            "unknown_when": {"type": "string"}, "source": {"type": "string"}}},
        "results": {"type": "object", "required": ["relations", "known_groups", "monotonicity", "redundancy"], "properties": {
            "relations": {"type": "object"}, "known_groups": {"type": "object"}, "monotonicity": {"type": "object"},
            "redundancy": {"type": "object"}}},
        "pages": {"type": "object", "required": ["folder", "written"], "properties": {"folder": {"type": "string"}, "written": {"type": "integer"}}},
        "count": {"type": "integer", "minimum": 0},
        "cards": {"type": "array", "items": {"type": "object", "required": ["schema", "id", "family", "kind", "card", "relations"], "properties": {
            "schema": {"type": "string"}, "id": {"type": "string"}, "family": {"type": "string"}, "kind": {"type": "string"},
            "card": {"type": "object"}, "relations": {"type": "array", "items": {"type": "object"}},
            "definition": {"type": "object"}, "results": {"type": "object"}}}}}})json");
    c.sideEffect = "read";  // registry data and the given result files; --markdown writes pages to an existing folder
    c.baseRevision = "none";
    c.examples = {{{"studio", "metrics", "card", "harmony.scale_alignment", "--json"}, 0,
                   "the validity card of harmony.scale_alignment: status, construct, evidence, failure modes and relation declarations"},
                  {{"studio", "metrics", "card", "--all", "--json"}, 0, "every registered metric's card in registry order"},
                  {{"studio", "metrics", "card", "--all", "--markdown", "{outdir}", "--json"}, 0,
                   "every card as a Markdown page plus index.md in an existing folder (results untested without --results)"},
                  {{"studio", "metrics", "card", "harmony.scale_alignment", "--markdown", "{outdir}", "--json"}, 2,
                   "--markdown without --all is refused with studio.usage.markdown"},
                  {{"studio", "metrics", "card", "--json"}, 2, "without a metric id or --all the command is refused with studio.usage.metric_id"},
                  {{"studio", "metrics", "card", "no.such_metric", "--json"}, 5,
                   "an id that is not registered is refused with studio.validation.unknown_metric"}};
    return c;
}

}  // namespace

void addMetricCardCommand(Registry& r) {
    CommandRow row{"metrics card", "the validity card of a registered metric (<id> or --all; no song needed)", nullptr, false, {0, 1, 2, 3, 5, 7},
                   cmdMetricCard};
    row.catalog = metricCardCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
