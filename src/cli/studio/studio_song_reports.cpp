// Read-only reports on a song that check themselves before they are shown:
//  - MG-3039 `studio song completeness`: every part and section of the plan has notes in the song, or a gap with a reason
//    (contract specs/3039-mg-3039-cap-evaluation-metrics-completeness-check-eng/contracts/song-completeness.md).
//  - MG-2992 `studio song sections`: each section with its label and the bar where the notes change, or "unknown"
//    (contract specs/2992-mg-2992-cap-arrangement-structure-form-analysis-eng/contracts/song-sections.md).
//  - MG-3048 `studio song lineage --track N --bars FROM-TO`: where a phrase came from
//    (contract specs/3048-mg-3048-cap-provenance-audit-revision-provenance-record-eng/contracts/phrase-lineage.md); MG-2802 `--notes`:
//    the candidate that each accepted note came from (contract specs/2802-mg-2802-additions-mg-508-eng/contracts/note-origins.md).
// Nothing is written to the workspace. Qt-free, offline.
#include <algorithm>
#include <cctype>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/plan_completeness.h"
#include "midigenesis/analysis/section_boundaries.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/note_origin.h"
#include "midigenesis/workspace/phrase_lineage.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> falseReport(const Status& why) {
    return Result<Json>::fail("studio.report.false", "the report does not match the song and is not shown: [" + why.error().code + "] " + why.error().message);
}

Result<Json> cmdSongCompleteness(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    const auto& env = snap->envelope;
    auto report = analysis::checkCompleteness(env.plan, env.score);
    if (!report.ok()) return Result<Json>(report.error());
    if (const auto s = analysis::verifyCompleteness(report.value(), env.plan, env.score); !s.ok()) return falseReport(s);
    Json out = analysis::completenessJson(report.value());
    out["plan"] = Json(std::string(ws::planStateName(env.planState)));
    return out;
}

CatalogInfo completenessCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "plan", "sections", "places", "counts", "extra_parts", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.song_completeness/1"]},
        "outcome": {"type": "string", "enum": ["complete", "gaps", "no_plan"]},
        "plan": {"type": "string", "enum": ["attached", "detached", "none"], "description": "detached: the song was edited after its plan, which is kept for reference"},
        "sections": {"type": "array", "items": {"type": "object", "description": "name, start_bar (1-based, 0 when missing), bars, present"}},
        "places": {"type": "array", "items": {"type": "object", "description": "one per planned part and section: part, role, section, section_index, state (sounding, gap, planned_rest), reason (section_missing, part_missing, part_muted, no_notes), notes"}},
        "counts": {"type": "object"},
        "extra_parts": {"type": "array", "items": {"type": "string"}, "description": "parts of the song that the plan does not name"},
        "note": {"type": "string"}}})json");
    c.outcomes = {"complete", "gaps", "no_plan"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "song", "completeness", "--input", "{song}", "--json"}, 0, "what the plan promised and whether it is in the song"}};
    return c;
}

Result<Json> cmdSongSections(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    const auto report = analysis::sectionBoundaries(snap->envelope.score);
    if (const auto s = analysis::verifySectionBoundaries(report, snap->envelope.score); !s.ok()) return falseReport(s);
    Json out = analysis::sectionBoundariesJson(report);
    out["labels_from"] = Json(snap->envelope.plan ? "plan" : "song");
    return out;
}

CatalogInfo sectionsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "labels_from", "sections", "changes", "unnamed_changes", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.song_sections/1"]},
        "outcome": {"type": "string", "enum": ["all_found", "some_unknown", "no_sections"]},
        "labels_from": {"type": "string", "enum": ["plan", "song"]},
        "sections": {"type": "array", "items": {"type": "object", "description": "label, planned_bar, bars, boundary (a bar found in the notes, or unknown), offset_bars, reason (no_notes, no_change_near)"}},
        "changes": {"type": "array", "items": {"type": "integer"}, "description": "every bar where the notes change, the first sounding bar included"},
        "unnamed_changes": {"type": "array", "items": {"type": "integer"}, "description": "changes at which no section starts"},
        "note": {"type": "string"}}})json");
    c.outcomes = {"all_found", "some_unknown", "no_sections"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "song", "sections", "--input", "{song}", "--json"}, 0, "each section with its label and the bar where the notes change, or unknown"}};
    return c;
}

Result<Json> cmdSongLineage(Invocation& inv) {
    const std::string track = inv.params["track"].asString();
    if (track.empty() || track.size() > 9 || !std::all_of(track.begin(), track.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; }))
        return Result<Json>::fail("studio.usage.track", "give --track N, the number of the track in the song (see: studio snapshot)");
    const auto bars = ws::parseMergeBars(inv.params["bars"].asString());
    if (!bars.ok()) return Result<Json>::fail("studio.usage.bars", "give --bars FROM-TO with whole bar numbers from 1, such as 5-8");
    if (inv.params["revision"].isString() && inv.params["branch"].isString())
        return Result<Json>::fail("studio.usage.snapshot", "give either --branch or --revision, not both");
    auto snap = inv.params["revision"].isString() ? inv.service.snapshotAt(inv.params["revision"].asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0) return Result<Json>::fail("ws.service.revision", "malformed version id: " + snap.error().message);
    if (!snap.ok()) return Result<Json>(snap.error());
    const auto id = static_cast<StableId>(std::stoull(track));
    auto record = phraseRecord(inv, snap.value(), id, bars->first, bars->second);
    if (!record.ok() || !inv.params["notes"].asBool()) return record;
    const auto origins = ws::noteOrigins(inv.service, snap.value(), id, bars->first, bars->second);
    if (!origins.ok()) return Result<Json>(origins.error());
    Json out = std::move(record).take();
    out["note_origins"] = ws::noteOriginsJson(origins.value());
    return out;
}

CatalogInfo lineageCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["track", "bars"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "version id (default: the head of --branch)"},
        "track": {"type": "string", "minLength": 1, "maxLength": 9, "description": "number of the track in the song"},
        "bars": {"type": "string", "minLength": 3, "maxLength": 32, "description": "the phrase: bars FROM-TO, from 1, both included"},
        "notes": {"type": "boolean", "description": "also say for every note which version wrote it and which candidate it was accepted from"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "revision", "token", "phrase", "steps", "references", "history"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.phrase_lineage/1"]},
        "revision": {"type": "string"}, "token": {"type": "string"},
        "phrase": {"type": "object", "description": "track, track_name, first_bar, last_bar, notes"},
        "steps": {"type": "array", "items": {"type": "object", "description": "every version that changed the phrase, oldest first: revision, sequence, author, author_type, role, model, operation, reason, created_at, parents, notes_added, notes_removed"}},
        "authors": {"type": "object", "description": "MG-1628: who produced the phrase, from the listed steps only: roles (every assistant role once, in first-touch order), person, import, system"},
        "references": {"type": "object", "description": "declared (reference, licence, declared_by, url, date), status (declared, none_declared), note"},
        "history": {"type": "object", "description": "walked (versions read), status (closed: every one could be read; open), open_at, problem"},
        "note_origins": {"type": "array", "items": {"type": "object", "description": "--notes only, one per note: note, start, bar, pitch, version and author that last wrote it, candidate, candidate_hash and accepted_in (empty: not accepted from a candidate), changed_since, unknown"}}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "song", "lineage", "--track", "1", "--bars", "none", "--input", "{song}", "--json"}, 2, "bars that are not FROM-TO are refused (studio.usage.bars)"}};
    return c;
}

CommandRow row(const char* name, const char* summary, Handler h, CatalogInfo catalog) {
    CommandRow r{name, summary, nullptr, false, {0, 1, 2, 3, 4, 5, 7}, std::move(h)};
    r.catalog = std::move(catalog);
    return r;
}

}  // namespace

Result<Json> phraseRecord(Invocation& inv, const ws::Snapshot& shown, StableId track, int firstBar, int lastBar) {
    const auto record = ws::phraseLineage(inv.service, shown, track, firstBar, lastBar);
    if (!record.ok() && record.error().code == "ws.lineage.track") return Result<Json>::fail("studio.usage.track", record.error().message);
    if (!record.ok() && record.error().code == "ws.lineage.bars") return Result<Json>::fail("studio.usage.bars", record.error().message);
    if (!record.ok()) return Result<Json>(record.error());
    if (const auto s = ws::verifyPhraseLineage(inv.service, record.value()); !s.ok()) return falseReport(s);
    return ws::phraseLineageJson(record.value());
}

void addSongReportCommands(Registry& r) {
    r.add(row("song completeness", "what the plan promised: every planned part and section has notes, a planned rest, or a gap with the reason", cmdSongCompleteness, completenessCatalog()));
    r.add(row("song sections", "each section with its label and the bar where the notes really change, or unknown", cmdSongSections, sectionsCatalog()));
    r.add(row("song lineage", "where a phrase came from (--track N --bars FROM-TO): every version that changed it, who made it, and the declared references", cmdSongLineage, lineageCatalog()));
}

}  // namespace mg::studio
