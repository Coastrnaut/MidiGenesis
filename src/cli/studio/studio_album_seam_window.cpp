// MG-1983 (CAP-0416): `studio album seam-window --track ID [--onset-window TICKS] [--album TOKEN]`. The join measures
// at the section boundaries of one album track, read with onsets within the window of a boundary placed at it (core
// analysis/seam_onset_window.h; default window = the humaniser's maximum onset shift, 20 ticks). Read-only, advisory;
// the frozen measures and E17 are unchanged.
#include <string>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/seam_onset_window.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumSeamWindow(Invocation& inv) {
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
    int window = analysis::kOnsetWindowDefault;
    if (const std::string text = albumcmd::strParam(inv.params, "onset_window"); !text.empty()) {
        if (text.size() > 4 || text.find_first_not_of("0123456789") != std::string::npos)
            return Result<Json>::fail("studio.usage.onset_window", "--onset-window is a whole number of ticks from 0 to 480");
        window = std::stoi(text);
    }
    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    if (pos >= inputs->size() || !inputs.value()[pos].score)
        return Result<Json>::fail("ws.album.export_track", "track '" + trackId + "' has no music yet; add a song with `studio album add-track`");
    auto reading = analysis::onsetWindowReading(*inputs.value()[pos].score, window);
    if (!reading.ok()) return Result<Json>(reading.error());
    Json j = Json::object();
    j["outcome"] = "read";
    j["album"] = albumcmd::revisionJson(rev.value());
    j["track"] = trackId;
    j["reading"] = analysis::onsetWindowReadingJson(reading.value());
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo seamWindowCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["track"], "properties": {
        "track": {"type": "string", "minLength": 1, "maxLength": 32, "description": "album track id whose song is read"},
        "onset_window": {"type": "string", "minLength": 1, "maxLength": 4, "pattern": "^[0-9]+$", "description": "ticks around a section boundary within which an onset is read at the boundary, 0 to 480, default 20 (the humaniser's maximum onset shift); 0 is the plain reading"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "track", "reading", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["read"]},
        "album": {"type": "object"}, "track": {"type": "string"},
        "reading": {"type": "object", "description": "mg.seam_onset_window/1: window, moved, boundaries [{index, bar, tick, section_before, section_after, moved, values, unknown, cadence}], statement"},
        "note": {"type": "string"}}})js");
    c.outcomes = {"read"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "seam-window", "--project", "{project}", "--track", "one", "--json"}, 7,
                   "without an album there is no track to read"}};
    return c;
}

}  // namespace

void addAlbumSeamWindowCommand(Registry& r) {
    CommandRow row{"album seam-window",
                   "join measures at the section boundaries of one album track with onsets near a boundary read at it (onset window in ticks, default the humaniser's maximum shift; advisory, read-only)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumSeamWindow};
    row.catalog = seamWindowCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
