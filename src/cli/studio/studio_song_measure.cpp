// Read-only song measures of the studio song command line (wave-1 group G023):
//  - MG-1647 `studio melody expectancy [--track N]`: the MG-225 expectancy of every melody note, naming exactly the
//    model's inputs (contract specs/1647-mg-1647-studio-song-cli-musician-guard/contracts/melody-expectancy.md).
//  - MG-1648 `studio melody motifs [--track N]`: literal repeats found on the notes alone, ostinatos listed apart
//    (contract specs/1648-mg-1648-studio-song-cli-musician-measure/contracts/melody-motifs.md).
// Nothing is written to the workspace. Qt-free, offline: no provider, no network, no process launches.
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/analysis/motif_discovery.h"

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
    auto d = analysis::discoverMotifs(song.value(), track.value());
    if (!d.ok()) return Result<Json>::fail("studio.usage.track", d.error().message);
    return analysis::motifDiscoveryJson(song.value(), d.value());
}

CatalogInfo motifsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"},
        "track": {"type": "string", "minLength": 1, "maxLength": 4, "description": "index of the one part to search (default: every pitched part that is not drums)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "figure_notes", "ostinato_min_run", "tracks", "motifs", "ostinatos", "outcome", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.melody_motifs/1"]},
        "figure_notes": {"type": "object"}, "ostinato_min_run": {"type": "integer"},
        "tracks": {"type": "array", "items": {"type": "integer"}},
        "motifs": {"type": "array", "items": {"type": "object", "description": "track, notes, pitches, tagged, places [{start, position, end, note_ids, tagged}] (two or more)"}},
        "ostinatos": {"type": "array", "items": {"type": "object", "description": "track, notes, pitches, run (3 or more back to back), start, position, end, tagged"}},
        "outcome": {"type": "string", "enum": ["found", "none"]},
        "note": {"type": "string"}}})json");
    c.outcomes = {"found", "none"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "melody", "motifs", "--input", "{song}", "--json"}, 0,
                   "the literal repeats of every pitched part, ostinatos listed apart"},
                  {{"studio", "melody", "motifs", "--input", "{song}", "--params", "{\"min_notes\":2}", "--json"}, 2,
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
}

}  // namespace mg::studio
