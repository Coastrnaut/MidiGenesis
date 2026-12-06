// MG-703 (R6-099): `studio album motif-map` - where each bible motif of the workspace album occurs in each song (track,
// voice, section, bar, form, type) and how each coverage figure compares with chance (mg::analysis::albumMotifMap, a
// query of the one detector library). Read-only, offline, deterministic. Contract:
// specs/703-mg-703-album-motif-map-with-chance-baseline/contracts/album-motif-map.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// A bible motif as notes at `ppq`: onsets from the resolved MGL motif (whole notes), each note lasting until the next
// pitched onset; the last note keeps the length of its own rhythm value when known, else a quarter.
Result<analysis::AlbumMotifInput> motifInput(const album::Motif& m, int ppq) {
    auto shape = album::motifShape(m);
    if (!shape.ok()) return Result<analysis::AlbumMotifInput>(shape.error());
    analysis::AlbumMotifInput in;
    in.name = m.name;
    const auto toTick = [ppq](const Rational& whole) {
        return static_cast<Tick>(whole.num * 4 * ppq / whole.den);
    };
    for (std::size_t i = 0; i < shape->pitches.size(); ++i) {
        Note n;
        n.start = toTick(shape->onsets[i]);
        n.duration = i + 1 < shape->pitches.size() ? toTick(shape->onsets[i + 1]) - n.start : static_cast<Tick>(ppq);
        if (n.duration <= 0) n.duration = 1;
        n.pitch = shape->pitches[i];
        in.notes.push_back(n);
    }
    return in;
}

Result<Json> cmdAlbumMotifMap(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto sources = albums.trackSources(al);
    if (!sources.ok()) return Result<Json>(sources.error());
    std::vector<analysis::AlbumSongInput> songs;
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
    }
    Json j = Json::object();
    j["album"] = albumcmd::revisionJson(rev.value());
    j["order"] = albumcmd::orderJson(al);
    if (al.bible.motifs.empty()) {
        j["outcome"] = "no_motifs";
        j["map"] = Json();
        j["statement"] = "the album bible declares no motif";
        j["note"] = "measurements against chance, not quality judgements";
        return j;
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& m : al.bible.motifs) {
        auto in = motifInput(m, ppq);
        if (!in.ok()) return Result<Json>(in.error());
        motifs.push_back(std::move(in).take());
    }
    auto map = analysis::albumMotifMap(songs, motifs);
    if (!map.ok()) return Result<Json>(map.error());
    j["outcome"] = "mapped";
    j["map"] = analysis::albumMotifMapJson(map.value());
    j["note"] = "measurements against chance, not quality judgements";
    return j;
}

CatalogInfo motifMapCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "order", "map", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["mapped", "no_motifs"]},
        "album": {"type": "object"}, "order": {"type": "array", "items": {"type": "string"}},
        "map": {"description": "mg.album.motif_map/1 (null when the bible declares no motif)"},
        "statement": {"type": "string"}, "note": {"type": "string"}}})js");
    c.outcomes = {"mapped", "no_motifs"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "motif-map", "--project", "{project}", "--json"}, 7, "without an album there is nothing to map"}};
    return c;
}

}  // namespace

void addAlbumMotifMapCommand(Registry& r) {
    CommandRow row{"album motif-map",
                   "where each bible motif occurs per song, voice, section and bar, with a chance baseline per coverage figure",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumMotifMap};
    row.catalog = motifMapCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
