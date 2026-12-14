// MG-1234: `studio album links` - how much melodic material the songs of the workspace album share beyond the motifs of
// the album bible, compared with chance (mg::analysis::albumLinks). Works with and without a bible. Read-only, offline,
// deterministic. Contract:
// specs/1234-mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline/contracts/album-links.md.
#include <string>
#include <utility>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/album_links.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumLinks(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto sources = albums.trackSources(al);
    if (!sources.ok()) return Result<Json>(sources.error());
    std::vector<analysis::AlbumSongInput> songs;
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const auto& src = sources.value()[i];
        songs.push_back({al.tracks[i].id, src.snapshot ? &src.snapshot->envelope.score : nullptr});
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& m : al.bible.motifs) {
        auto in = albumcmd::motifInput(m, 480);  // steps do not depend on the resolution
        if (!in.ok()) return Result<Json>(in.error());
        motifs.push_back(std::move(in).take());
    }
    const auto report = analysis::albumLinks(songs, motifs);
    Json j = Json::object();
    j["outcome"] = report.measured ? "measured" : "not_measured";
    j["album"] = albumcmd::revisionJson(rev.value());
    j["order"] = albumcmd::orderJson(al);
    if (!report.measured) j["reason"] = report.reason;
    j["rate"] = report.measured ? Json(report.rate) : Json();
    j["chance"] = report.measured ? Json(report.chanceMean) : Json();
    j["rate_over_chance"] = report.measured ? Json(report.rate - report.chanceMean) : Json();
    j["verdict"] = report.measured ? Json(report.verdict) : Json();
    j["links"] = analysis::albumLinksJson(report);
    j["note"] =
        "similarity against chance, not a quality judgement and not a legal finding of copying; only exact statements of bible motifs are held out, "
        "not their developed forms";
    return j;
}

CatalogInfo linksCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "order", "links", "note"],
        "description": "also rate, chance, rate_over_chance and verdict, always present: numbers and the verdict string when measured, null when the outcome is not_measured", "properties": {
        "outcome": {"type": "string", "enum": ["measured", "not_measured"]},
        "album": {"type": "object"}, "order": {"type": "array", "items": {"type": "string"}},
        "reason": {"type": "string"},
        "links": {"type": "object", "description": "mg.album.links/1: figures, chance interval, songs, motifs and the located links"},
        "note": {"type": "string"}}})js");
    c.outcomes = {"measured", "not_measured"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "links", "--project", "{project}", "--json"}, 7, "without an album there is nothing to measure"}};
    return c;
}

}  // namespace

void addAlbumLinksCommand(Registry& r) {
    CommandRow row{"album links",
                   "share of each song's undeclared melodic figures found in another song of the album, with a chance baseline",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumLinks};
    row.catalog = linksCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
