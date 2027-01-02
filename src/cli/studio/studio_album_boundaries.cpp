// MG-1422 (part 2): `studio album boundaries --track ID [--select N] [--around BARS] [--out DIR] [--overwrite]
// [--album TOKEN] --json` - the boundary report of one album track's song (declared section boundaries with their
// transition measures and novelty, proposed boundaries at novelty peaks where none is declared), and with --select the
// bars played around that boundary; with --out also that excerpt as one MIDI file. Advisory and read-only: the song and
// the album are never changed. Offline: no provider, no network, no process launch. Contract:
// specs/1422-mg-1422-album-musician-present-part-2-of-2/contracts/studio-album-boundaries.md. Qt-free.
#include <filesystem>
#include <string>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/boundary_report.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace fs = std::filesystem;

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// A whole number option: absent -> fallback; otherwise digits only.
Result<int> intParam(const Invocation& inv, const char* key, int fallback, const char* code) {
    const std::string text = albumcmd::strParam(inv.params, key);
    if (text.empty()) return fallback;
    if (text.size() > 4 || text.find_first_not_of("0123456789") != std::string::npos)
        return Result<int>::fail(code, std::string("--") + key + " is a whole number");
    return std::stoi(text);
}

Result<Json> cmdAlbumBoundaries(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    const std::string trackId = albumcmd::strParam(inv.params, "track");
    if (trackId.empty()) return Result<Json>::fail("studio.usage.track", "give the album track: --track ID");
    std::size_t pos = al.tracks.size();
    for (std::size_t i = 0; i < al.tracks.size(); ++i)
        if (al.tracks[i].id == trackId) pos = i;
    if (pos == al.tracks.size()) return Result<Json>::fail("studio.usage.track", "the album has no track '" + trackId + "'");
    auto select = intParam(inv, "select", 0, "analysis.boundary.select");
    if (!select.ok()) return Result<Json>(select.error());
    auto around = intParam(inv, "around", analysis::kBoundaryAroundDefault, "analysis.boundary.around");
    if (!around.ok()) return Result<Json>(around.error());
    const std::string out = albumcmd::strParam(inv.params, "out");
    if (!out.empty() && select.value() == 0) return Result<Json>::fail("studio.usage.select", "--out writes the excerpt of a selection: add --select N");

    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    if (pos >= inputs->size() || !inputs.value()[pos].score)
        return Result<Json>::fail("ws.album.export_track", "track '" + trackId + "' has no music yet; add a song with `studio album add-track`");
    const Composition& song = *inputs.value()[pos].score;

    const analysis::BoundaryReport report = analysis::boundaryReport(song);
    Json j = Json::object();
    j["album"] = albumcmd::revisionJson(rev.value());
    j["track"] = trackId;
    j["report"] = analysis::boundaryReportJson(report);
    j["outcome"] = "reported";
    if (select.value() != 0 || !albumcmd::strParam(inv.params, "select").empty()) {
        auto range = analysis::boundaryPlayRange(song, report, select.value(), around.value());
        if (!range.ok()) return Result<Json>(range.error());
        j["selection"] = analysis::boundaryPlayRangeJson(range.value());
        j["outcome"] = "selected";
        if (!out.empty()) {
            const fs::path dir = pathFromUtf8(out);
            std::error_code ec;
            if (!fs::is_directory(dir, ec)) return Result<Json>::fail("studio.io.output", "the output folder does not exist; create it first");
            if (!inv.projectDir.empty())
                if (const auto place = mg::compareInside(dir, pathFromUtf8(inv.projectDir), mg::CaseRule::Exact); place != mg::SameFile::No)
                    return Result<Json>::fail("studio.output.inside_project",
                                              mg::placeText(place, dir, "outputs are copies and are never written inside the project directory; choose a folder outside it"));
            const std::string name = "boundary-" + std::to_string(range->index) + "-bar-" + std::to_string(range->bar) + ".mid";
            const fs::path file = dir / pathFromUtf8(name);
            const bool overwrite = inv.params["overwrite"].isBool() && inv.params["overwrite"].asBool();
            if (!overwrite && fs::exists(file, ec))
                return Result<Json>::fail("studio.output.exists", "the output '" + name + "' already exists and was not changed; pass --overwrite to replace it");
            const auto smf = midi::writeSmf(midi::compositionToSmf(analysis::boundaryExcerpt(song, range.value()), midi::SmfExportVersion::V3));
            const std::string bytes(smf.begin(), smf.end());
            auto w = inv.writeOutput(pathToUtf8(file), bytes, "album");
            if (!w.ok()) return Result<Json>(w.error());
            Json ex = Json::object();
            ex["file"] = name;
            ex["sha256"] = sha256Hex(bytes);
            j["excerpt"] = ex;
        }
    }
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo boundariesCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["track"], "properties": {
        "track": {"type": "string", "minLength": 1, "maxLength": 32, "description": "album track id whose song is read"},
        "select": {"type": "string", "minLength": 1, "maxLength": 4, "pattern": "^[0-9]+$", "description": "boundary number in the report's list (declared and proposed, bar order, from 1)"},
        "around": {"type": "string", "minLength": 1, "maxLength": 1, "pattern": "^[1-8]$", "description": "bars played before the boundary (and one fewer after), 1 to 8, default 2"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "existing folder outside the project for the selection's excerpt (boundary-<k>-bar-<b>.mid); needs select"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "track", "report", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["reported", "selected"]},
        "album": {"type": "object"}, "track": {"type": "string"},
        "report": {"type": "object", "description": "mg.boundary_report/1: boundaries (index, kind declared|proposed, bar, novelty or null; declared: section_before, section_after, measures, unknown, cadence; proposed: nearest_declared), curve, threshold, min_distance, bars, analysed_bars, statement"},
        "selection": {"type": "object", "description": "only with select: index, bar, around, first_bar, last_bar, start_tick, end_tick, start_seconds, end_seconds, clamped"},
        "excerpt": {"type": "object", "description": "only with select and out: file and sha256 of the written MIDI file"},
        "note": {"type": "string"}}})js");
    c.outcomes = {"reported", "selected"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "boundaries", "--project", "{project}", "--track", "one", "--json"}, 7,
                   "without an album there is no track to read"}};
    return c;
}

}  // namespace

void addAlbumBoundariesCommand(Registry& r) {
    CommandRow row{"album boundaries",
                   "section boundaries of one album track with their transition measures and novelty, proposed boundaries at novelty peaks, and the bars played around a selected one (advisory, read-only)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumBoundaries};
    row.catalog = boundariesCatalog();
    row.flags = {"overwrite"};
    r.add(std::move(row));
}

}  // namespace mg::studio
