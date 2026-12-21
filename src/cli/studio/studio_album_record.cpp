// MG-3038 `studio album record`: the album's one id, and whether the branches, the version view and the history of the album runs all show
// it. The places are read by running the commands themselves, so a place that stops showing the id is noticed. Read-only, Qt-free, offline.
// Contract: specs/3038-mg-3038-cap-arrangement-structure-album-record-eng/contracts/album-record.md.
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/workspace/album_record.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// The answer of another read-only studio command on the same song.
Result<Json> answerOf(Invocation& inv, const char* command, const Json& params) {
    const CommandRow* row = builtinRegistry().find(command);
    if (!row) return Result<Json>::fail("studio.registry.name", std::string("no command '") + command + "'");
    Invocation other(inv.service, params);
    other.projectDir = inv.projectDir;
    other.ids = inv.ids;
    other.now = inv.now;
    other.registry = inv.registry;
    other.clock = inv.clock;
    other.store = inv.store;
    other.host = inv.host;
    return row->handler(other);
}

Result<Json> cmdAlbumRecord(Invocation& inv) {
    const auto album = ws::albumRecord(inv.service);
    if (!album.ok()) return Result<Json>(album.error());
    Json out = Json::object();
    out["schema"] = Json("mg.studio.album_record/1");
    if (!album.value()) {
        out["outcome"] = Json("no_album");
        out["places"] = Json::array();
        out["problems"] = Json::array();
        out["note"] = Json("This song workspace has no album.");
        return out;
    }
    const ws::AlbumRecord& a = *album.value();
    auto branches = answerOf(inv, "branch list", Json::object());
    if (!branches.ok()) return branches;
    std::vector<ws::AlbumPlace> places;
    for (const Json& b : branches.value()["branches"].asArray()) {
        const std::string name = b["name"].asString(), id = b["id"].asString();
        const std::string run = "auto-album/run-";
        if (name.rfind(run, 0) == 0) {
            Json q = Json::object();
            q["album_run"] = Json(name.substr(run.size()));
            const auto status = answerOf(inv, "auto album-status", q);
            if (status.ok()) places.push_back({"run", name, "", status.value()["album_id"].asString()});
        }
        if (!a.trackOf(id)) continue;
        places.push_back({"branch", name, id, b["album"]["id"].asString()});
        Json q = Json::object();
        q["branch"] = Json(name);
        const auto version = answerOf(inv, "revision show", q);
        if (!version.ok()) return version;
        places.push_back({"version", version.value()["revision"].asString(), id, version.value()["album"]["id"].asString()});
    }
    const auto check = ws::checkAlbumPlaces(a, places);
    Json shown = Json::array(), problems = Json::array();
    for (const auto& p : places) {
        Json j = Json::object();
        j["kind"] = Json(p.kind);
        j["name"] = Json(p.name);
        j["album_id"] = Json(p.albumId);
        shown.push(j);
    }
    for (const auto& p : check.problems) problems.push(Json(p));
    out["outcome"] = Json(check.outcome);
    out["album_id"] = Json(a.albumId);
    out["title"] = Json(a.title);
    out["revision"] = Json(a.revision);
    out["places"] = shown;
    out["problems"] = problems;
    out["note"] = Json(places.empty() ? "No branch and no album run shows this album yet." : "The album id stays the same when the album changes; titles are not the id.");
    return out;
}

}  // namespace

void addAlbumRecordCommand(Registry& r) {
    CommandRow row{"album record", "the album's one id, and whether every branch, version view and album run shows it", nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumRecord};
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "places", "problems", "note"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.album_record/1"]},
        "outcome": {"type": "string", "enum": ["consistent", "different", "no_album"]},
        "album_id": {"type": "string"}, "title": {"type": "string"}, "revision": {"type": "integer", "minimum": 1},
        "places": {"type": "array", "items": {"type": "object", "description": "kind (branch, version, run), name, album_id as shown there"}},
        "problems": {"type": "array", "items": {"type": "string"}, "description": "each names the place that shows another id or none"},
        "note": {"type": "string"}}})json");
    c.outcomes = {"consistent", "different", "no_album"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "album", "record", "--input", "{song}", "--json"}, 0, "the album id and the places that show it (no_album for a single song)"}};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace mg::studio
