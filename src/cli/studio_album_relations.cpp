// MG-759 (R6-100): `studio album relations [--plan FILE] [--album-revision TOKEN] --json` (studio family
// mg.studio.cli/1). Reports the song-to-song key and tempo relations and the album seams of the workspace album
// (mg.album.relations_report/1, midigenesis/analysis/album_relations.h): keys from the notes only, realised tempo,
// the frozen MG-756 seam definitions on the joined 4-bar windows. Plan source: --plan FILE, else the album's stored
// `relations`, else the default plan (all free). An invalid plan is refused with its ws.album.relations.* code
// (validation class); an unreadable plan file is studio.io.album. Read-only; offline: no provider, no network, no
// process launch. Contract: specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/contracts/album-relations.md.
// Qt-free.
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxPlanFileBytes = 64u * 1024u;

std::string str(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<ws::AlbumRevision> chosenAlbum(Invocation& inv, ws::AlbumService& albums) {
    const std::string want = str(inv.params, "album_revision");
    if (want.empty()) {
        auto h = albums.head();
        if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
        if (!h.value())
            return Result<ws::AlbumRevision>::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
        return *h.value();
    }
    if (auto t = ws::parseAlbumToken(want); !t.ok()) return Result<ws::AlbumRevision>(t.error());
    auto h = albums.history();
    if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
    for (const auto& r : h.value())
        if (r.token() == want) return r;
    return Result<ws::AlbumRevision>::fail("ws.album.token", "no album revision " + want + " in this workspace");
}

Result<Json> cmdAlbumRelations(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    album::RelationPlan plan;
    std::string source = "default";
    const std::string file = str(inv.params, "plan");
    if (!file.empty()) {
        auto text = readText(file, kMaxPlanFileBytes + 1);
        if (!text.ok()) return Result<Json>::fail("studio.io.album", "cannot read the relation plan file: " + text.error().message);
        if (text->size() > kMaxPlanFileBytes) return Result<Json>::fail("studio.io.album", "the relation plan file is larger than 64 KiB");
        auto parsed = Json::parse(text.value());
        if (!parsed.ok()) return Result<Json>::fail("ws.album.relations.schema", "the relation plan file is not valid JSON: " + parsed.error().message);
        auto p = album::parseRelationPlan(parsed.value());
        if (!p.ok()) return Result<Json>(p.error());
        plan = std::move(p).take();
        source = "file";
    } else if (al.relations) {
        plan = *al.relations;
        source = "album";
    } else {
        plan = album::defaultRelationPlan(al.tracks.size());
    }
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    std::vector<analysis::SongInput> songs;
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const Composition* score = i < inputs->size() && inputs.value()[i].score ? &*inputs.value()[i].score : nullptr;
        songs.push_back({al.tracks[i].id, score});
    }
    auto report = analysis::relationsReport(plan, source, songs);
    if (!report.ok()) return Result<Json>(report.error());
    Json j = analysis::relationsReportToJson(report.value());
    Json a = Json::object();
    a["number"] = Json(rev->number);
    a["token"] = rev->token();
    a["hash"] = rev->hash;
    a["tracks"] = Json(static_cast<std::uint64_t>(al.tracks.size()));
    j["album"] = a;
    return j;
}

}  // namespace

void addAlbumRelationsCommand(Registry& r) {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "plan": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.album.relations/1 JSON file (default: the album's stored relations, else all free)"},
        "album_revision": {"type": "string", "minLength": 1, "maxLength": 128, "description": "an earlier album revision token"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "plan_source", "outcome", "window_bars", "key_evidence", "pairs", "seams", "album", "note"],
        "properties": {
        "schema": {"type": "string", "enum": ["mg.album.relations_report/1"]},
        "plan_source": {"type": "string", "enum": ["file", "album", "default"]},
        "outcome": {"type": "string", "enum": ["pass", "fail", "measured", "not_applicable"]},
        "reason": {"type": "string"}, "window_bars": {"type": "integer"}, "key_evidence": {"type": "string"},
        "pairs": {"type": "array", "items": {"type": "object", "required": ["pair", "tracks", "key", "tempo"], "properties": {
            "pair": {"type": "array", "items": {"type": "integer", "minimum": 1}}, "tracks": {"type": "array", "items": {"type": "string"}},
            "key": {"type": "object"}, "tempo": {"type": "object"}}}},
        "seams": {"type": "array", "items": {"type": "object", "required": ["pair", "tracks", "windows", "metrics", "cadence_subtype"], "properties": {
            "pair": {"type": "array", "items": {"type": "integer", "minimum": 1}}, "tracks": {"type": "array", "items": {"type": "string"}},
            "windows": {"type": "object"}, "metrics": {"type": "object"}, "cadence_subtype": {"type": "string"}}}},
        "album": {"type": "object"}, "note": {"type": "string"}}})js");
    c.outcomes = {"pass", "fail", "measured", "not_applicable"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "relations", "--project", "{project}", "--json"}, 7,
                   "without an album there are no song-to-song relations to report"}};
    CommandRow row{"album relations",
                   "song-to-song key, tempo and seam relations of the album (keys from the notes; outcome pass|fail|measured|not_applicable; guards, not quality)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumRelations};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace mg::studio
