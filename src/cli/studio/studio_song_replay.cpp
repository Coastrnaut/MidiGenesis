// MG-2609 `studio song replay`: replays every kept plan of a song's history and names the first version, part and event that
// differ, with the author, model and build of each version. Read only, offline, Qt-free. Contract:
// specs/2609-mg-2609-extends-mg-645-build-provenance-in-manifests-and-per-revisio/contracts/build-and-replay.md.
#include <string>

#include "studio_core.h"

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/workspace/history_replay.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdSongReplay(Invocation& inv) {
    auto h = ws::replayHistory(inv.service, inv.branch());
    if (!h.ok()) return Result<Json>(h.error());
    return ws::historyReplayJson(h.value(), thisToolchain());
}

CatalogInfo replayCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose history is replayed, default main"}}})json");
    c.output = schemaOf(R"json({"type": "object", "description": "first_difference is always present besides the typed fields: null, or revision, sequence, state and for differs track, track_name, event, kept and replayed (tick and event, null where that side has ended)", "required": ["schema", "outcome", "branch", "head", "versions", "counts", "builds", "running", "not_established"], "properties": {
        "schema": {"type": "string", "enum": ["mg.studio.song_replay/1"]},
        "outcome": {"type": "string", "enum": ["reproduced", "differs", "nothing_to_replay"], "description": "differs: a kept plan gives other music, or none"},
        "branch": {"type": "string"}, "head": {"type": "string"},
        "versions": {"type": "array", "items": {"type": "object", "description": "first to last: revision, sequence, operation, author, author_type, model (null when none is recorded), build (index in builds), state (reproduced, differs, failed, not_replayable), reason (initial, edited, no_plan, or the message of a failed plan), music_sha256, replay_sha256"}},
        "counts": {"type": "object", "description": "versions per state"},
        "builds": {"type": "array", "items": {"type": "object", "description": "toolchain (compiler, fpMode, buildType, engineVersion, sourceCommit, qt, python, cmake, platformSdk), missing (names of unknown values), differs_from_running"}},
        "running": {"type": "object", "description": "the toolchain of this program, with missing"},
        "not_established": {"type": "array", "items": {"type": "string"}}}})json");
    c.outcomes = {"reproduced", "differs", "nothing_to_replay"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "song", "replay", "--input", "{song}", "--json"}, 0, "every version made again from its kept plan, and the first one that differs"}};
    return c;
}

}  // namespace

void addSongReplayCommand(Registry& r) {
    CommandRow row{"song replay", "make every version again from its kept plan and name the first version, part and event that differ", nullptr, false,
                   {0, 1, 2, 3, 4, 5, 7}, cmdSongReplay};
    row.catalog = replayCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
