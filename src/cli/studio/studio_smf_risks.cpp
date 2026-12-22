// MG-3334: studio smf risks, every at-risk event of the MIDI export of the branch head before it is written (overlap rewrites,
// approximated keys, tuning gaps), each by bar and beat with a diagnostic id (midi/smf_located.h; contract
// specs/3334-mg-3334-full-review-group-draft-04a/contracts/smf-located.md). Read only, offline, writes no file.
#include "studio_core.h"

#include "midigenesis/midi/smf_located.h"

namespace mg::studio {
namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

Result<Json> cmdSmfRisks(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    return midi::exportRisksJson(midi::exportRisks(snap->envelope.score));
}

}  // namespace

void addSmfRisksCommand(Registry& r) {
    CommandRow row{"smf risks",
                   "what the MIDI export of the song will change before it is written: notes the writer shortens or moves because the same key "
                   "overlaps on one track, keys the signature cannot hold and notes without a bend channel, each by bar and beat; writes nothing",
                   nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdSmfRisks};
    CatalogInfo& c = row.catalog;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "writer_version", "risks", "counts", "text"], "properties": {
        "schema": {"type": "string", "enum": ["mg.smf.risks/1"]},
        "writer_version": {"type": "integer"},
        "risks": {"type": "array", "items": {"type": "object", "description": "id (smf.overlap_shortened, smf.overlap_moved, smf.key_approximated, smf.tuning_gap), track, track_name, pitch, bar, beat, offset, tick, from, to, ticks_lost, notes, detail"}},
        "counts": {"type": "object", "description": "overlap_shortened, overlap_moved, key_approximated, tuning_gap"},
        "text": {"type": "string", "description": "one line per risk"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "smf", "risks", "--input", "{song}", "--json"}, 0, "what the MIDI export will shorten, move or approximate, by bar and beat"}};
    row.printsText = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
