// MG-2667: `studio album timbre` - the graded timbre reading of the album's song versions against the declared palette
// (mg::album::timbreConsistency in mg_core): per track the exact and family shares of its pitched parts and the distance,
// with the album summary. A descriptor, never a quality judgement; it changes no album check. Read-only, offline,
// deterministic. Contract: specs/2667-mg-2667-extends-mg-695-album-checks-palette-signature-arc-baseline-a/contracts/
// studio-album-timbre.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumTimbre(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto inputs = albums.exportInputs(al);  // the album revision's song versions, as `album check`
    if (!inputs.ok()) return Result<Json>(inputs.error());
    std::vector<const Composition*> scores;
    for (const auto& in : inputs.value()) scores.push_back(in.score ? &*in.score : nullptr);
    auto t = album::timbreConsistency(al, scores);
    if (!t.ok()) return Result<Json>(t.error());
    Json j = Json::object();
    j["outcome"] = t->status;
    j["album"] = albumcmd::revisionJson(rev.value());
    j["timbre"] = album::timbreToJson(t.value());
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo timbreCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "timbre", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["measured", "not_measured", "not_applicable"]},
        "album": {"type": "object"},
        "timbre": {"type": "object", "required": ["status", "reason", "palette_programs", "palette_families", "tracks", "measured",
                "not_measured", "statement"],
            "description": "mean_exact, mean_family, min_exact, max_exact and each track's exact, family and distance are always present: numbers 0..1, or null when there is no pitched part or nothing was measured (not listed as required because the schema subset has no nullable type)",
            "properties": {
            "status": {"type": "string", "enum": ["measured", "not_measured", "not_applicable"]}, "reason": {"type": "string"},
            "palette_programs": {"type": "array", "items": {"type": "integer"}},
            "palette_families": {"type": "array", "items": {"type": "integer"}},
            "tracks": {"type": "array", "items": {"type": "object", "required": ["track", "measured", "parts", "programs"],
                "properties": {"track": {"type": "string"}, "measured": {"type": "boolean"}, "parts": {"type": "integer", "minimum": 0},
                    "programs": {"type": "array", "items": {"type": "integer"}}}}},
            "measured": {"type": "integer", "minimum": 0},
            "not_measured": {"type": "array", "items": {"type": "string"}}, "statement": {"type": "string"}}},
        "note": {"type": "string"}}})js");
    c.outcomes = {"measured", "not_measured", "not_applicable"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "timbre", "--project", "{project}", "--json"}, 7, "without an album there is no palette to read"}};
    return c;
}

}  // namespace

void addAlbumTimbreCommand(Registry& r) {
    CommandRow row{"album timbre",
                   "graded timbre consistency of the album's songs against the declared palette (exact, family, distance; a descriptor)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumTimbre};
    row.catalog = timbreCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
