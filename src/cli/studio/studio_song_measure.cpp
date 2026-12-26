// Read-only song measures of the studio song command line (wave-1 group G023):
//  - MG-1647 `studio melody expectancy [--track N]`: the MG-225 expectancy of every melody note, naming exactly the
//    model's inputs (contract specs/1647-mg-1647-studio-song-cli-musician-guard/contracts/melody-expectancy.md).
//  - MG-1648 `studio melody motifs [--track N]`: literal repeats found on the notes alone, ostinatos listed apart
//    (contract specs/1648-mg-1648-studio-song-cli-musician-measure/contracts/melody-motifs.md).
//  - MG-1649 `studio song dead-sections`: whole bars where no part sounds, as advisory located findings; a lead rest
//    over a playing band is not dead (contract specs/1649-mg-1649-studio-song-cli-musician-measure-part-2/contracts/).
//  - MG-3831 `studio melody recurrence`: how often the themes and the hook come back, read from the notes; whether an
//    untagged song repeats a figure (contract specs/3831-mg-3831-theme-recurrence-from-notes/contracts/hook-recurrence.md).
// Nothing is written to the workspace. Qt-free, offline: no provider, no network, no process launches.
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/dead_sections.h"
#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/analysis/motif_details.h"
#include "midigenesis/analysis/motif_discovery.h"
#include "midigenesis/analysis/shared_motifs.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Composition> songOf(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Composition>(snap.error());
    return snap->envelope.score;
}

// --track N: a whole number from 0; absent: the command picks the track.
Result<std::optional<int>> trackParam(const Json& p) {
    if (!p["track"].isString()) return std::optional<int>();
    const std::string s = p["track"].asString();
    if (s.empty() || s.size() > 4 || !std::all_of(s.begin(), s.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; }))
        return Result<std::optional<int>>::fail("studio.usage.track", "--track must be a track index, a whole number from 0 (got '" + s + "')");
    return std::optional<int>(std::stoi(s));
}

Result<Json> cmdMelodyExpectancy(Invocation& inv) {
    auto track = trackParam(inv.params);
    if (!track.ok()) return Result<Json>(track.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    auto e = analysis::explainExpectancy(song.value(), track.value());
    if (!e.ok()) return Result<Json>::fail("studio.usage.track", e.error().message);
    return analysis::expectancyExplanationJson(song.value(), e.value());
}

CatalogInfo expectancyCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "track": {"type": "string", "minLength": 1, "maxLength": 4, "description": "index of the melody track (default: the first lead track, else the first pitched track)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "track", "model_inputs", "melody_notes", "scored", "notes", "outcome", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.melody_expectancy/1"]},
        "track": {"type": "integer", "minimum": 0}, "track_name": {"type": "string"},
        "model_inputs": {"type": "array", "items": {"type": "string"}, "description": "everything the MG-225 model reads: pitch_before_previous, previous_pitch, pitch"},
        "melody_notes": {"type": "integer", "minimum": 0}, "scored": {"type": "integer", "minimum": 0},
        "notes": {"type": "array", "items": {"type": "object", "description": "index, tick, position, id, pitch, inputs (exactly model_inputs; absent = null), parts {proximity, registral_direction, intervallic_difference, registral_return}, total"}},
        "outcome": {"type": "string", "enum": ["explained", "too_short"]},
        "note": {"type": "string"}}})json");
    c.outcomes = {"explained", "too_short"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "melody", "expectancy", "--input", "{song}", "--json"}, 0,
                   "the expectancy of every melody note with the inputs the model reads"},
                  {{"studio", "melody", "expectancy", "--input", "{song}", "--params", "{\"velocity_weight\":1}", "--json"}, 2,
                   "an input the model does not read is refused (studio.usage.params) before the song is read"}};
    return c;
}

Result<Json> cmdMelodyMotifs(Invocation& inv) {
    auto track = trackParam(inv.params);
    if (!track.ok()) return Result<Json>(track.error());
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    // MG-3004: a chosen start (`start` "BAR:BEAT", needs `track`; `start_notes` 4..8, default 4).
    const bool hasStart = inv.params["start"].isString(), hasNotes = inv.params["start_notes"].isString();
    if ((hasStart || hasNotes) && !track.value())
        return Result<Json>::fail("studio.usage.params", "start and start_notes need track (the part the motif is read from)");
    if (hasNotes && !hasStart) return Result<Json>::fail("studio.usage.params", "start_notes needs start");
    int startNotes = analysis::kMotifMinNotes;
    if (hasNotes) {
        const std::string s = inv.params["start_notes"].asString();
        if (s.size() != 1 || s[0] < '0' + analysis::kMotifMinNotes || s[0] > '0' + analysis::kMotifMaxNotes)
            return Result<Json>::fail("studio.usage.params", "start_notes must be a whole number from 4 to 8 (got '" + s + "')");
        startNotes = s[0] - '0';
    }
    auto d = analysis::discoverMotifs(song.value(), track.value());
    if (!d.ok()) return Result<Json>::fail("studio.usage.track", d.error().message);
    std::optional<analysis::ChosenStart> chosen;
    if (hasStart) {
        auto at = analysis::parseMotifStart(song.value(), inv.params["start"].asString());
        if (!at.ok()) return Result<Json>(at.error());
        chosen = analysis::ChosenStart{*track.value(), at.value(), startNotes, inv.params["start"].asString()};
    }
    auto details = analysis::motifDetails(song.value(), d.value(), chosen);
    if (!details.ok()) return Result<Json>(details.error());
    Json out = analysis::motifDiscoveryJson(song.value(), d.value());
    analysis::addMotifDetailsJson(song.value(), details.value(), out);
    // MG-2045: the figures two or more parts share (same rhythm, same intervals), from the builder MCP score.motifs uses;
    // empty when one part is searched (--track).
    const auto shared = track.value() ? analysis::SharedMotifs{} : analysis::findSharedMotifs(song.value());
    out["shared"] = analysis::sharedMotifsJson(shared);
    out["shared_truncated"] = Json(shared.truncated);
    return out;
}

CatalogInfo motifsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "track": {"type": "string", "minLength": 1, "maxLength": 4, "description": "index of the one part to search (default: every pitched part that is not drums)"},
        "start": {"type": "string", "minLength": 3, "maxLength": 16, "description": "MG-3004: BAR:BEAT (from 1, the beat in halves, e.g. 1:4.5) where the person says the motif starts; needs track"},
        "start_notes": {"type": "string", "minLength": 1, "maxLength": 1, "description": "MG-3004: notes of the chosen motif, 4 to 8 (default 4); needs start"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "figure_notes", "ostinato_min_run", "tracks", "motifs", "ostinatos", "outcome", "note", "shared", "shared_truncated"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.melody_motifs/1"]},
        "figure_notes": {"type": "object"}, "ostinato_min_run": {"type": "integer"},
        "tracks": {"type": "array", "items": {"type": "integer"}},
        "motifs": {"type": "array", "items": {"type": "object", "description": "track, notes, pitches, tagged, static, places [{start, position, end, note_ids, tagged, first_bar, last_bar, loop_bars, section, pickup, downbeat_bar}] (two or more), relatives [{kind transposed (semitones) or rhythm_changed (changed_onsets, changed_lengths), start, position, end, note_ids, first_bar, last_bar, loop_bars, section, pickup, downbeat_bar}] (at most 64, never counted as places), relatives_truncated"}},
        "ostinatos": {"type": "array", "items": {"type": "object", "description": "track, notes, pitches, run (3 or more back to back), start, position, end, tagged, static, first_bar, last_bar, loop_bars"}},
        "chosen": {"type": "object", "description": "MG-3004, only with start: track, start, position, notes, pitches, static, places, relatives, relatives_truncated"},
        "shared": {"type": "array", "items": {"type": "object", "description": "MG-2045: offsets, durations, intervals, parts [{track, start, first_pitch, transposition}] (two or more parts, same rhythm and same intervals; empty with --track)"}},
        "shared_truncated": {"type": "boolean"},
        "outcome": {"type": "string", "enum": ["found", "none"]},
        "note": {"type": "string"}}})json");
    c.outcomes = {"found", "none"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "melody", "motifs", "--input", "{song}", "--json"}, 0,
                   "the literal repeats of every pitched part, ostinatos listed apart"},
                  {{"studio", "melody", "motifs", "--input", "{song}", "--params", "{\"min_notes\":2}", "--json"}, 2,
                   "an unknown parameter is refused (studio.usage.params)"},
                  {{"studio", "melody", "motifs", "--input", "{song}", "--params", "{\"start\":\"1:1\"}", "--json"}, 2,
                   "a chosen start without track is refused (studio.usage.params)"}};
    return c;
}

Result<Json> cmdMelodyRecurrence(Invocation& inv) {
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    const bool recall = inv.params["recall"].isBool() && inv.params["recall"].asBool();  // MG-3047
    return analysis::hookRecurrenceJson(song.value(), analysis::hookRecurrence(song.value()), recall);
}

CatalogInfo recurrenceCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "recall": {"type": "boolean", "description": "MG-3047: label every place exact or transformed (with its changes) against the reference place, and count both per theme, hook and figure"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "sections", "themes", "declared_hook", "outcome", "figures", "figures_total", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.hook_recurrence/1"]},
        "sections": {"type": "integer", "minimum": 0},
        "themes": {"type": "array", "items": {"type": "object", "description": "every recorded theme: theme, theme_notes, checkable, reason, places [{track, track_name, bar, position, start, end, section, semitones or moved_in_scale, tagged, note_ids; with recall: recall (exact, transformed), changes, reference}], recall_counts {exact, transformed} with recall, sections_with_theme, realised_interval_recurrence (share of sections that play it, tagged or not)"}},
        "declared_hook": {"type": "object", "description": "source (marked, theme_named_hook, first_theme, none), state (measured, not_declared, mark_empty, not_played), theme or mark, places, sections_with_hook, recurrence, return_match, distinctiveness (null when it cannot be measured)"},
        "returns": {"type": "array", "items": {"type": "object", "description": "MG-3323: per recorded theme, then the measured hook: name, kind (theme, hook), found (a later place in the notes), bars (1-based, of the later places), searched (section types), summary"}},
        "outcome": {"type": "string", "enum": ["repeated", "not_repeated", "unknown"]},
        "reason": {"type": "string"},
        "figures": {"type": "array", "items": {"type": "object", "description": "track, track_name, notes (5 to 16), places (two or more); at most 32"}},
        "figures_total": {"type": "integer", "minimum": 0},
        "note": {"type": "string"}}})json");
    c.outcomes = {"repeated", "not_repeated", "unknown"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "melody", "recurrence", "--input", "{song}", "--json"}, 0,
                   "where the themes and the hook come back, read from the notes, and whether any figure repeats"},
                  {{"studio", "melody", "recurrence", "--input", "{song}", "--params", "{\"min_notes\":2}", "--json"}, 2,
                   "an unknown parameter is refused (studio.usage.params)"}};
    return c;
}

Result<Json> cmdSongDeadSections(Invocation& inv) {
    auto song = songOf(inv);
    if (!song.ok()) return Result<Json>(song.error());
    return analysis::deadSectionsJson(analysis::deadSections(song.value()));
}

CatalogInfo deadSectionsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "counts", "findings", "bars_examined", "outcome", "note"], "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.findings/1"]},
        "counts": {"type": "object"},
        "findings": {"type": "array", "items": {"type": "object", "description": "code song.dead_section, advisory, violated, location {position, start_tick, end_tick, section}, first_bar, bars"}},
        "bars_examined": {"type": "integer", "minimum": 0},
        "outcome": {"type": "string", "enum": ["dead_sections", "none"]},
        "note": {"type": "string"}}})json");
    c.outcomes = {"dead_sections", "none"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "song", "dead-sections", "--input", "{song}", "--json"}, 0,
                   "the whole bars where no part sounds (a lead rest over a playing band is not listed)"},
                  {{"studio", "song", "dead-sections", "--input", "{song}", "--params", "{\"min_bars\":2}", "--json"}, 2,
                   "an unknown parameter is refused (studio.usage.params)"}};
    return c;
}

}  // namespace

void addSongMeasureCommands(Registry& r) {
    CommandRow ex{"melody expectancy", "the expectancy of every melody note and the inputs the model reads (MG-1647)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdMelodyExpectancy};
    ex.catalog = expectancyCatalog();
    r.add(std::move(ex));
    CommandRow mo{"melody motifs", "literal repeats found on the notes alone, ostinatos listed apart (MG-1648)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdMelodyMotifs};
    mo.catalog = motifsCatalog();
    r.add(std::move(mo));
    CommandRow re{"melody recurrence", "how often the themes and the hook come back, read from the notes and not from tags (MG-3831)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdMelodyRecurrence};
    re.catalog = recurrenceCatalog();
    r.add(std::move(re));
    CommandRow dead{"song dead-sections", "whole bars where no part sounds, as located findings (MG-1649)", nullptr, false,
                    {0, 1, 2, 3, 4, 5, 7}, cmdSongDeadSections};
    dead.catalog = deadSectionsCatalog();
    r.add(std::move(dead));
}

}  // namespace mg::studio
