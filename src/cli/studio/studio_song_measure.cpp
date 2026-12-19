// Read-only song measures of the studio song command line (wave-1 group G023):
//  - MG-1647 `studio melody expectancy [--track N]`: the MG-225 expectancy of every melody note, naming exactly the
//    model's inputs (contract specs/1647-mg-1647-studio-song-cli-musician-guard/contracts/melody-expectancy.md).
// Nothing is written to the workspace. Qt-free, offline: no provider, no network, no process launches.
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/expectancy_explain.h"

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

}  // namespace

void addSongMeasureCommands(Registry& r) {
    CommandRow ex{"melody expectancy", "the expectancy of every melody note and the inputs the model reads (MG-1647)", nullptr, false,
                  {0, 1, 2, 3, 4, 5, 7}, cmdMelodyExpectancy};
    ex.catalog = expectancyCatalog();
    r.add(std::move(ex));
}

}  // namespace mg::studio
