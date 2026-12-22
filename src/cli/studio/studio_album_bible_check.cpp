// MG-1984 (CAP-0417): `studio album bible-check [--album TOKEN]`. The album plan and its track songs checked against the
// album bible (keys, motifs, registers, names; composer/album_bible_guard.h). Read-only: it lists findings and never
// repairs (repair turns 0); the guard's one repair turn is for callers that supply a repair step.
#include <string>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album_bible_guard.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumBibleCheck(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    auto inputs = albums.exportInputs(rev->album);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    album::BibleCandidate c;
    c.album = rev->album;
    for (std::size_t i = 0; i < c.album.tracks.size(); ++i)
        c.songs.push_back(i < inputs->size() && inputs.value()[i].score ? std::optional<Composition>(*inputs.value()[i].score) : std::nullopt);
    const auto findings = album::checkBible(c);
    Json g = Json::object();
    g["schema"] = album::kBibleGuardSchema;
    g["outcome"] = findings.empty() ? "passed" : "findings";
    g["repair_turns"] = Json(0);
    g["findings"] = album::bibleFindingsJson(findings);
    g["statement"] = "Read-only check of the album plan and its songs against the album bible; nothing is repaired or changed.";
    Json j = Json::object();
    j["outcome"] = findings.empty() ? "passed" : "findings";
    j["album"] = albumcmd::revisionJson(rev.value());
    j["guard"] = g;
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo bibleCheckCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "guard", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["passed", "findings"]},
        "album": {"type": "object"},
        "guard": {"type": "object", "description": "mg.album.bible_guard/1, read-only form: outcome, repair_turns 0, findings [{check key|motif|register|name, track, item, message}], statement"},
        "note": {"type": "string"}}})js");
    c.outcomes = {"passed", "findings"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "bible-check", "--project", "{project}", "--json"}, 7,
                   "without an album there is nothing to check"}};
    return c;
}

}  // namespace

void addAlbumBibleCheckCommand(Registry& r) {
    CommandRow row{"album bible-check",
                   "the album plan and its songs checked against the album bible: keys, motifs, registers and names (read-only, nothing repaired)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumBibleCheck};
    row.catalog = bibleCheckCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
