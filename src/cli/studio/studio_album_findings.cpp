// MG-1419: `studio album findings` - the located findings of the workspace album (palette, reprise, near-duplicate),
// each naming its track and seam (album::albumFindings, which composes the MG-695 palette check, the MG-703 album motif
// map and the MG-746 near-duplicate guard). Advisory and read-only: nothing is reordered or changed; a reprise is left to
// the author. Offline, deterministic. Contract: specs/1419-mg-1419-album-musician-measure/contracts/studio-album-findings.md.
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_findings.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumFindings(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    auto sources = albums.trackSources(al);
    if (!sources.ok()) return Result<Json>(sources.error());
    std::vector<const Composition*> scores;
    int ppq = 480;
    bool ppqSet = false;
    for (const auto& src : sources.value()) {
        const Composition* c = src.snapshot ? &src.snapshot->envelope.score : nullptr;
        if (c && !ppqSet) {
            ppq = c->timeMap.ppq();
            ppqSet = true;
        }
        scores.push_back(c);
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& m : al.bible.motifs) {
        auto in = albumcmd::motifInput(m, ppq);
        if (!in.ok()) return Result<Json>(in.error());
        motifs.push_back(std::move(in).take());
    }
    auto f = album::albumFindings(al, scores, motifs);
    if (!f.ok()) return Result<Json>(f.error());
    Json j = Json::object();
    j["outcome"] = "listed";
    j["album"] = albumcmd::revisionJson(rev.value());
    j["order"] = albumcmd::orderJson(al);
    j["findings"] = album::albumFindingsJson(f.value());
    j["note"] = "advisory findings of the album checks; nothing is changed; reprises are left to the author";
    return j;
}

CatalogInfo findingsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "order", "findings", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["listed"]},
        "album": {"type": "object"}, "order": {"type": "array", "items": {"type": "string"}},
        "findings": {"type": "object", "description": "mg.album.findings/1",
            "required": ["schema", "findings", "counts", "not_measured", "motifs"], "properties": {
            "schema": {"type": "string", "enum": ["mg.album.findings/1"]},
            "findings": {"type": "array", "items": {"type": "object", "description": "each finding also carries seam: {from, to, join} or null (seam_note)", "required": ["kind", "track", "position", "statement"],
                "properties": {"kind": {"type": "string", "enum": ["palette", "reprise", "near_duplicate"]},
                "track": {"type": "string"}, "position": {"type": "integer", "minimum": 1},
                "statement": {"type": "string"}}}},
            "counts": {"type": "object"}, "not_measured": {"type": "array", "items": {"type": "string"}},
            "motifs": {"type": "array", "items": {"type": "object"}}}},
        "note": {"type": "string"}}})js");
    c.outcomes = {"listed"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "findings", "--project", "{project}", "--json"}, 7, "without an album there is nothing to list"}};
    return c;
}

}  // namespace

void addAlbumFindingsCommand(Registry& r) {
    CommandRow row{"album findings",
                   "located album findings (palette, reprise, near-duplicate), each naming its track and seam; advisory, changes nothing",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumFindings};
    row.catalog = findingsCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
