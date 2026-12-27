// MG-3823 `studio album stage`: writes the album-stage record of one album revision (mg.album.stage/2), what the album declares beside
// what its songs hold. Read-only, offline, no quality claim. Contract: specs/3823-mg-3823-album-stage-command/contracts/album-stage-command.md.
// MG-4117: the record is version 3 (each song's measured version and its bible) and --check FILE reads a written record
// without opening a project. Contract: specs/4117-mg-4117-album-stage-names-versions/contracts/stage-record-v3.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/composer/album_stage.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

constexpr std::size_t kMaxRecordBytes = 16u * 1024u * 1024u;

// MG-4117: --check FILE: is the written record readable by this build? No project is opened.
Result<Json> checkRecord(Invocation& inv, const std::string& file) {
    if (!inv.projectDir.empty() || !albumcmd::strParam(inv.params, "album").empty() || !albumcmd::strParam(inv.params, "out").empty())
        return Result<Json>::fail("studio.usage.album_stage_check", "--check FILE reads a written record; give it without --project, --album and --out");
    if (!analysis::corpus::holdoutGuard(file).ok())
        return Result<Json>::fail("studio.refused.holdout_path", "--check names the sealed holdout or its backup, which is never read");
    auto text = readText(file, kMaxRecordBytes + 1);
    if (!text.ok()) return Result<Json>::fail("studio.io.read", "cannot read the record file: " + text.error().message);
    if (text->size() > kMaxRecordBytes) return Result<Json>::fail("studio.io.read", "the record file is larger than 16 MiB");
    auto record = album::readStageRecord(text.value());
    if (!record.ok()) return Result<Json>(record.error());
    Json j = Json::object();
    j["outcome"] = "readable";
    j["schema"] = Json::parse(text.value()).value()["schema"];
    j["songs"] = Json(static_cast<std::uint64_t>(record->songs.size()));
    j["album_revision"] = record->albumRevision;
    return j;
}

Result<Json> cmdAlbumStage(Invocation& inv) {
    if (const std::string file = albumcmd::strParam(inv.params, "check"); !file.empty()) return checkRecord(inv, file);
    if (inv.projectDir.empty())
        return Result<Json>::fail("studio.host.no_persistent_store", "'album stage' needs a persistent project (--project DIR), or --check FILE");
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
    // MG-4117: the measured song versions (always each branch's newest) and the album revision that stored each one.
    auto history = albums.history();
    if (!history.ok()) return Result<Json>(history.error());
    std::vector<const album::Album*> past;
    for (const auto& h : history.value()) past.push_back(&h.album);
    std::vector<std::string> versions;
    for (const auto& in : inputs.value()) versions.push_back(in.score ? in.revision : std::string());
    const std::string head = history.value().empty() ? rev->token() : history.value().back().token();
    if (auto s = album::addStageVersions(record.value(), album::songSources(past, al, versions), head); !s.ok()) return Result<Json>(s.error());
    const std::string text = album::stageRecordText(record.value());
    Json j = Json::object();
    j["album"] = albumcmd::revisionJson(rev.value());
    j["record"] = Json::parse(text).value();
    // MG-4154: per track the planned values, the song version and the song's values together (the record is unchanged).
    {
        Json plan = Json::array();
        const auto read = albums.planEntries(al);
        for (std::size_t i = 0; i < al.tracks.size(); ++i) {
            album::PlanEntry e = album::planEntry(al.tracks[i]);
            // Research readings 2 and 3: a track stored without song values (values the album cannot hold, or a song that
            // declares no key) has its plan stored; its song values come from the song, or the entry says why there are
            // none (never the plan shown as the song's). Older albums with readable songs keep their rule.
            if (i < read.size() && !al.tracks[i].song && al.tracks[i].branch && read[i].planned) e = read[i];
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
    if (rev->token() != head) j["songs_note"] = "the songs are today's newest versions, not those of album revision " + rev->token();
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
        "check": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "read this written record and say whether this build can read it; opens no project"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the record to this file (outside the project)"},
        "overwrite": {"type": "boolean", "description": "replace an existing file"}}})js");
    c.output = schemaOf(R"js({"type": "object", "properties": {
        "album": {"type": "object"}, "record": {"type": "object"},
        "songs_note": {"type": "string", "description": "with --album OLDER: the songs are today's newest versions, not those of that revision"},
        "outcome": {"type": "string", "description": "with --check: readable (a refused record is an error album_stage.<reason>, exit 5)"},
        "schema": {"type": "string", "description": "with --check: the record's version"},
        "songs": {"type": "integer", "description": "with --check: the number of songs in the record"},
        "album_revision": {"type": "string", "description": "with --check: the album revision the record describes"},
        "plan": {"type": "array", "items": {"type": "object"}, "description": "per track: planned key, tempo and energy (or unknown), the song version and the song's own values, and which of key and tempo differ"},
        "output": {"type": "object", "description": "the written file: format, bytes, sha256, written (only with --out)"},
        "note": {"type": "string"}}})js");
    c.output["properties"]["record"]["description"] = std::string(album::kAlbumStageSchema3) + "; every field, one per line\n" + fieldLines();
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "stage", "--project", "{project}", "--json"}, 7, "without an album there is no record to write"}};
    return c;
}

}  // namespace

void addAlbumStageCommand(Registry& r) {
    CommandRow row{"album stage",
                   "the album-stage record: what the album declares beside what each song holds, per song and per join (--out FILE writes it)",
                   nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumStage};
    row.catalog = stageCatalog();
    row.songOptional = true;  // MG-4117: --check FILE opens no project; a record still needs --project (refused in the command)
    row.refusesHoldout = true;
    row.details = "Options: --project DIR [--album TOKEN] [--out FILE [--overwrite]] [--json]\n"
                  "         --check FILE [--json]   reads a written record (versions 1, 2 and 3) and opens no project;\n"
                  "                                 a refused record exits 5 with album_stage.<reason>, an unreadable file exits 3\n"
                  "The songs are always each song's newest version, also with --album TOKEN of an older revision (songs_note says so).\n"
                  "song_version is the song version that was measured; bible_sha256 is the bible of the album revision that stored that\n"
                  "version, or unknown.\n"
                  "Paths inside the sealed holdout are refused. The command changes nothing in the project.\n"
                  "A song's real key is the KEY line of the song (its declared key), not a key read from its notes.\n"
                  "Beside the record, plan lists per track the planned key, tempo and energy, the song version and the song's own\n"
                  "values; planned is unknown for a song added before MG-4154, when add-track wrote the song's values over the plan.\n\n"
                  "Fields of the record (" + std::string(album::kAlbumStageSchema3) + "); a name with [] is a list\n" + fieldLines();
    r.add(std::move(row));
}

}  // namespace mg::studio
