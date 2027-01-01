// MG-746 (R6-102): `studio album duplicates` - the album near-duplicate guard over the workspace album's measured songs
// (mg::analysis::albumDuplicates): every pair compared whole and per track span in the three MG-743 representations,
// declared bible-motif uses masked first, the MG-669 top-line screen shown as a reference. Read-only, offline,
// deterministic. `tracks` names the branch and the song version whose notes were compared (MG-3008).
// Contract: specs/746-mg-746-album-near-duplicate-guard-with-intended-reuse-e/contracts/album-duplicates.md.
// MG-2704: `--controls` adds the guard controls (palette, baseline, planted-copy probes, mask specificity) as
// `controls`; without it the output is the MG-746 output unchanged. Contract:
// specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/contracts/album-duplicate-controls.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/album_duplicate_controls.h"
#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumDuplicates(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto sources = albums.trackSources(al);
    if (!sources.ok()) return Result<Json>(sources.error());
    std::vector<analysis::AlbumSongInput> songs;
    Json tracks = Json::array();  // MG-3008: from the snapshots that supply the notes, never from a second read
    int ppq = 480;
    bool ppqSet = false;
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const auto& src = sources.value()[i];
        const Composition* c = src.snapshot ? &src.snapshot->envelope.score : nullptr;
        if (c && !ppqSet) {
            ppq = c->timeMap.ppq();
            ppqSet = true;
        }
        songs.push_back({al.tracks[i].id, c});
        Json t = Json::object();
        t["id"] = al.tracks[i].id;
        t["branch"] = src.snapshot ? Json(src.snapshot->branch.id.str()) : Json();
        t["song_revision"] = src.snapshot ? Json(src.snapshot->revision.id.str()) : Json();
        tracks.push(std::move(t));
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& m : al.bible.motifs) {
        auto in = albumcmd::motifInput(m, ppq);
        if (!in.ok()) return Result<Json>(in.error());
        motifs.push_back(std::move(in).take());
    }
    auto report = analysis::albumDuplicates(songs, motifs, al.repriseMarks);
    if (!report.ok()) return Result<Json>(report.error());
    Json j = Json::object();
    j["outcome"] = report->verdict;
    j["album"] = albumcmd::revisionJson(rev.value());
    j["order"] = albumcmd::orderJson(al);
    j["tracks"] = std::move(tracks);
    j["report"] = analysis::albumDuplicatesJson(report.value());
    j["note"] = "a similarity measurement with declared motif uses masked, not a judgement of originality or merit";
    if (inv.params["controls"].asBool()) {
        auto controls = analysis::albumDuplicateControls(songs, motifs, report.value());
        if (!controls.ok()) return Result<Json>(controls.error());
        j["controls"] = analysis::albumDuplicateControlsJson(controls.value());
    }
    return j;
}

CatalogInfo duplicatesCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "controls": {"type": "boolean", "description": "add the guard controls: palettes, baseline, planted-copy probes, mask specificity (MG-2704)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "order", "tracks", "report", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["flagged", "clear", "too_few_songs"]},
        "album": {"type": "object"}, "order": {"type": "array", "items": {"type": "string"}},
        "report": {"type": "object", "description": "mg.album.duplicates/1; a pair whose flags are all contour flags also has level worth_a_look (its verdict stays flagged), bent motif reprises are masked with kind bent, and detector.hints_version names mg-4196/1 then (MG-4196); reprise_marks is there only when the album has reprise marks: each with its status honoured, not_in_notes, too_short, not_covering, unused or stale, and the flags of an honoured mark are listed there instead of under the pair (MG-3338)"}, "note": {"type": "string"},
        "controls": {"type": "object", "description": "mg.album.duplicates.controls/1, only with --controls"},
        "tracks": {"type": "array", "description": "one row per album track: its branch and the song version compared (both null without a song)",
            "items": {"type": "object", "required": ["id"], "description": "also branch and song_revision, always present: strings, or null without a song",
                "properties": {"id": {"type": "string"}}}}}})js");
    c.outcomes = {"flagged", "clear", "too_few_songs"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "duplicates", "--project", "{project}", "--json"}, 7, "without an album there is nothing to compare"}};
    return c;
}

}  // namespace

void addAlbumDuplicatesCommand(Registry& r) {
    CommandRow row{"album duplicates",
                   "near-duplicate passages between the album's songs in three representations, declared motif uses masked (a bent reprise "
                   "too); a pair alike only in its contour has the level `worth_a_look` beside its verdict (MG-4196)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumDuplicates};
    row.flags = {"controls"};  // MG-2704
    row.catalog = duplicatesCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
