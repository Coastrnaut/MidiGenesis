// MG-3320: studio theory harmony-notes, the chord map judged from the rendered notes only, with the declared chord beside each
// bar and every non-chord tone located (analysis/harmony_notes.h; contract
// specs/3320-mg-3320-full-review-group-draft-03a/contracts/harmony-notes.md). Read only, offline.
#include "studio_core.h"

#include "midigenesis/analysis/harmony_notes.h"

namespace mg::studio {
namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

Result<Json> cmdHarmonyNotes(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    auto map = analysis::harmonyFromNotes(snap->envelope.score);
    if (!map.ok()) return Result<Json>::fail("studio.refused.harmony_notes_too_long", map.error().message + "; nothing was judged");
    Json j = analysis::harmonyMapJson(map.value());
    j["text"] = analysis::harmonyMapText(map.value());
    return j;
}

}  // namespace

void addHarmonyNotesCommand(Registry& r) {
    CommandRow row{"theory harmony-notes",
                   "the chord of every bar judged from the sounding notes only (never the declared chords or the plan), the declared chord "
                   "beside it, whether they agree, and every pitched note outside the heard chord by track, bar and beat",
                   nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdHarmonyNotes};
    CatalogInfo& c = row.catalog;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "bars", "non_chord_tones", "counts", "text"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.harmony_notes/1"]},
        "bars": {"type": "array", "items": {"type": "object", "description": "bar (from 1), start, heard and declared ({symbol, root, pitch_classes} or null), sounding, agreement (agree, differ, unknown)"}},
        "non_chord_tones": {"type": "array", "items": {"type": "object", "description": "track, track_index, bar, beat (from 1), offset, pitch, start"}},
        "counts": {"type": "object", "description": "bars, heard, agree, differ, unknown, non_chord_tones"},
        "text": {"type": "string", "description": "the same map, one line per bar and per non-chord tone"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "theory", "harmony-notes", "--input", "{song}", "--json"}, 0,
                   "the heard chord of every bar beside the declared one, and the notes outside it"}};
    row.printsText = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
