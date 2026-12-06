// `studio metrics card <id>|--all` (MG-730, R6-199; paper reason C13-R1): the validity card of a registered metric
// (MG-646 construct, evidence status, reference, known failure modes, "diagnostic, not quality"), its one card text
// (analysis::metricCardText, the same text the MCP metrics catalog and the Compare metrics tooltip show) and its MG-712
// relation declarations. Card data is read from the registry only; nothing is copied. Needs no song. Exit codes from
// the R6-061 table: 0 ok, 2 usage (studio.usage.metric_id), 5 validation (studio.validation.unknown_metric). Qt-free,
// offline: no provider, no network. The successor R6-147 adds its result fields to this one card surface.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/metric_registry.h"

namespace mg::studio {

namespace {

constexpr const char* kCardSchema = "midigenesis.r6.metric_card.v1";
constexpr const char* kCardsSchema = "midigenesis.r6.metric_cards.v1";

Json cardDocument(const analysis::MetricSpec& m) {
    Json j = Json::object();
    j["schema"] = kCardSchema;
    j["id"] = m.id;
    j["family"] = m.family;
    j["kind"] = analysis::kindName(m.kind);
    j["card"] = analysis::metricCardJson(m.card);
    j["relations"] = analysis::metricRelationsJson(m.card);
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
    if (all) {
        Json cards = Json::array();
        for (const auto& m : analysis::metricRegistry()) cards.push(cardDocument(m));
        Json j = Json::object();
        j["schema"] = kCardsSchema;
        j["count"] = Json(static_cast<std::uint64_t>(cards.size()));
        j["cards"] = cards;
        return j;
    }
    const analysis::MetricSpec* m = analysis::findMetricSpec(id);
    if (!m) return Result<Json>::fail("studio.validation.unknown_metric", "no registered metric has the id '" + id + "'");
    return cardDocument(*m);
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
        "all": {"type": "boolean", "description": "every registered metric's card in registry order (--all)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema"], "description":
        "one card document (midigenesis.r6.metric_card.v1: id, family, kind, card, relations) or, with --all, midigenesis.r6.metric_cards.v1 {count, cards}",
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
        "count": {"type": "integer", "minimum": 0},
        "cards": {"type": "array", "items": {"type": "object", "required": ["schema", "id", "family", "kind", "card", "relations"], "properties": {
            "schema": {"type": "string"}, "id": {"type": "string"}, "family": {"type": "string"}, "kind": {"type": "string"},
            "card": {"type": "object"}, "relations": {"type": "array", "items": {"type": "object"}}}}}}})json");
    c.sideEffect = "read";  // registry data only; writes nothing
    c.baseRevision = "none";
    c.examples = {{{"studio", "metrics", "card", "harmony.scale_alignment", "--json"}, 0,
                   "the validity card of harmony.scale_alignment: status, construct, evidence, failure modes and relation declarations"},
                  {{"studio", "metrics", "card", "--all", "--json"}, 0, "every registered metric's card in registry order"},
                  {{"studio", "metrics", "card", "--json"}, 2, "without a metric id or --all the command is refused with studio.usage.metric_id"},
                  {{"studio", "metrics", "card", "no.such_metric", "--json"}, 5,
                   "an id that is not registered is refused with studio.validation.unknown_metric"}};
    return c;
}

}  // namespace

void addMetricCardCommand(Registry& r) {
    CommandRow row{"metrics card", "the validity card of a registered metric (<id> or --all; no song needed)", nullptr, false, {0, 1, 2, 5},
                   cmdMetricCard};
    row.catalog = metricCardCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
