// MG-2630 (extends MG-667): `studio analyze leaps [--input FILE | --project DIR [--branch B]]` (studio family
// mg.studio.cli/1). The per-leap response report of the song's melody line (midigenesis/analysis/leap_response.h): every
// leap with its position, size and direction and how the two leap rules judged it, and per rule the coverage, the
// answered share and the at-once and late counts. Offline, read-only, writes nothing; no path in the result. Contract:
// specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/contracts/seed-compare-and-leaps.md.
// Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/leap_response.h"

namespace mg::studio {

namespace {

Result<Json> cmdAnalyzeLeaps(Invocation& inv) {
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    return analysis::leapReportToJson(analysis::leapResponses(head->envelope.score));
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo analyzeLeapsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": [], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "leaps_total", "leaps_listed", "leaps", "rules"],
        "description": "reason (text) is present when the song has no melody line; step, coverage and share are null when absent (never 0)",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.leap_report.v1"]},
        "interpretation": {"type": "string"},
        "leaps_total": {"type": "integer", "minimum": 0},
        "leaps_listed": {"type": "integer", "minimum": 0, "maximum": 4096},
        "leaps": {"type": "array", "items": {"type": "object", "required": ["index", "position", "interval", "direction", "recovery", "gap_fill"], "properties": {
            "index": {"type": "integer", "minimum": 0}, "position": {"type": "string"}, "interval": {"type": "integer"},
            "direction": {"type": "string", "enum": ["up", "down"]},
            "recovery": {"type": "object", "required": ["qualified", "answered"], "description": "also step: a whole number, or null when absent", "properties": {
                "qualified": {"type": "boolean"}, "answered": {"type": "boolean"}}},
            "gap_fill": {"type": "object", "required": ["qualified", "answered"], "description": "also step: a whole number, or null when absent", "properties": {
                "qualified": {"type": "boolean"}, "answered": {"type": "boolean"}}}}}},
        "rules": {"type": "array", "items": {"type": "object", "required": ["metric", "leaps", "qualified", "answered", "answered_at_once",
            "answered_late", "unknown"], "description": "also coverage and share: a number, or null (not 0) when absent", "properties": {
            "metric": {"type": "string", "enum": ["melody.leap_recovery", "interval.gap_fill"]},
            "leaps": {"type": "integer", "minimum": 0}, "qualified": {"type": "integer", "minimum": 0},
            "answered": {"type": "integer", "minimum": 0}, "answered_at_once": {"type": "integer", "minimum": 0},
            "answered_late": {"type": "integer", "minimum": 0}, "unknown": {"type": "boolean"}, "reason": {"type": "string"}}}}}})js");
    c.sideEffect = "read";
    c.examples = {{{"studio", "analyze", "leaps", "--input", "{song}", "--json"}, 0,
                   "every leap of the melody line and how the two leap rules judged it"}};
    return c;
}

}  // namespace

void addAnalyzeLeapsCommand(Registry& r) {
    CommandRow row{"analyze leaps", "per-leap response report of the melody line: both leap rules per leap, coverage and shares (--input SONG)",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdAnalyzeLeaps};
    row.catalog = analyzeLeapsCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
