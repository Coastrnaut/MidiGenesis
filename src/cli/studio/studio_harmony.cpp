// MG-2303 (extends MG-078): `studio harmony (--score FILE | --input FILE.mid | --project DIR) [--json]` (studio family
// mg.studio.cli/1). The played-harmony report (midigenesis.harmony_report/1): per bar the declared and the played chord,
// the bars where each changes, the played transitions and the declared-against-played agreement. Descriptive, not a
// quality judgement; no metric value changes. Offline, read-only, writes nothing. Contract:
// specs/2303-mg-2303-extends-mg-078-harmony-metrics/contracts/harmony-report.md. Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/harmony_report.h"

namespace mg::studio {

namespace {

Result<Json> cmdHarmony(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    return analysis::harmonyReportJson(analysis::harmonyReport(snap->envelope.score));
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo harmonyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "bars", "declared_changes", "played_changes", "transitions",
        "agreement", "note"], "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.harmony_report/1"]},
        "bars": {"type": "array", "description": "per bar {bar (1-based), declared, played (root + triad quality or null), state (analysed | no_chord_data | unanalysed), declared_change, played_change}"},
        "declared_changes": {"type": "array", "items": {"type": "integer"}},
        "played_changes": {"type": "array", "items": {"type": "integer"}},
        "transitions": {"type": "array", "description": "played transitions in first-appearance order {from, to, count, first_bar}; no self-transitions"},
        "agreement": {"type": ["object", "null"], "description": "{comparable, agreeing, share (4 decimals or null), disagreements [{bar, declared, played}]}; null without a chord track"},
        "agreement_reason": {"type": ["string", "null"]},
        "note": {"type": "string"}}})js");
    c.sideEffect = "read";  // reads the song; writes nothing
    c.examples = {{{"studio", "harmony", "--score", "{song}", "--json"}, 0,
                   "the declared and played chord of every bar, played changes, transitions and agreement"}};
    return c;
}

}  // namespace

void addHarmonyCommand(Registry& r) {
    CommandRow row{"harmony", "played-harmony report: declared and played chord per bar, changes, transitions, agreement (--score FILE)",
                   nullptr, false, {0, 1, 2, 3, 4}, cmdHarmony};
    row.catalog = harmonyCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
