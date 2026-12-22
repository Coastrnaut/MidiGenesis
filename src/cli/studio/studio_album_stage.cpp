// MG-3823 `studio album stage`: writes the album-stage record of one album revision (mg.album.stage/2), what the album declares beside
// what its songs hold. Read-only, offline, no quality claim. Contract: specs/3823-mg-3823-album-stage-command/contracts/album-stage-command.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/composer/album_stage.h"

namespace mg::studio {

namespace {

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumStage(Invocation& inv) {
    const std::string out = albumcmd::strParam(inv.params, "out");
    if (!out.empty() && !analysis::corpus::holdoutGuard(out).ok())
        return Result<Json>::fail("studio.refused.holdout_path", "--out names the sealed holdout or its backup, which is never written; nothing was written");
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    std::vector<const Composition*> scores;
    for (const auto& in : inputs.value()) scores.push_back(in.score ? &*in.score : nullptr);
    auto record = album::buildStageRecord(al, rev->token(), executableSha256(), scores);
    if (!record.ok()) return Result<Json>(record.error());
    if (auto s = album::addStageFacts(record.value(), al, scores); !s.ok()) return Result<Json>(s.error());
    const std::string text = album::stageRecordText(record.value());
    Json j = Json::object();
    j["album"] = albumcmd::revisionJson(rev.value());
    j["record"] = Json::parse(text).value();
    // MG-4154: per track the planned values, the song version and the song's values together (the record is unchanged).
    {
        Json plan = Json::array();
        for (std::size_t i = 0; i < al.tracks.size(); ++i) {
            const album::PlanEntry e = album::planEntry(al.tracks[i]);
            Json x = album::planEntryToJson(e);
            if (e.song && i < inputs.value().size() && !inputs.value()[i].revision.empty())
                x["current_version"] = inputs.value()[i].revision;
            x["line"] = album::planEntryLine(e);
            plan.push(x);
        }
        j["plan"] = plan;
    }
    if (!out.empty()) {
        auto written = inv.writeOutput(out, text, "album-stage");
        if (!written.ok()) return written;
        j["output"] = written.value();
    }
    j["note"] = "declared and realised facts, not quality judgements";
    return j;
}

std::string fieldLines() {
    std::string s;
    for (const auto& f : album::stageRecordFields()) s += "  " + f.path + "\n      " + f.meaning + "\n";
    return s;
}

CatalogInfo stageCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the record to this file (outside the project)"},
        "overwrite": {"type": "boolean", "description": "replace an existing file"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["album", "record", "plan", "note"], "properties": {
        "album": {"type": "object"}, "record": {"type": "object"},
        "plan": {"type": "array", "description": "per track: planned key, tempo and energy (or unknown), the song version and the song's own values, and which of key and tempo differ"},
        "output": {"type": "object", "description": "the written file: format, bytes, sha256, written (only with --out)"},
        "note": {"type": "string"}}})js");
    c.output["properties"]["record"]["description"] = "mg.album.stage/2; every field, one per line\n" + fieldLines();
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "stage", "--project", "{project}", "--json"}, 7, "without an album there is no record to write"}};
    return c;
}

}  // namespace

void addAlbumStageCommand(Registry& r) {
    CommandRow row{"album stage",
                   "the album-stage record: what the album declares beside what each song holds, per song and per join (--out FILE writes it)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumStage};
    row.catalog = stageCatalog();
    row.refusesHoldout = true;
    row.details = "Options: --project DIR [--album TOKEN] [--out FILE [--overwrite]] [--json]\n"
                  "Paths inside the sealed holdout are refused. The command changes nothing in the project.\n"
                  "A song's real key is the KEY line of the song (its declared key), not a key read from its notes.\n"
                  "Beside the record, plan lists per track the planned key, tempo and energy, the song version and the song's own\n"
                  "values; planned is unknown for a song added before MG-4154, when add-track wrote the song's values over the plan.\n\n"
                  "Fields of the record (" + std::string(album::kAlbumStageSchema2) + "); a name with [] is a list\n" + fieldLines();
    r.add(std::move(row));
}

}  // namespace mg::studio
