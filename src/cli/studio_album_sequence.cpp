// MG-765 (R6-101): `studio album sequence [--order-profile ID|none] [--album TOKEN] [--seed N] --json` - the order of
// the album's measured tracks (tracks with a song version) that best meets the album's relation plan (MG-759: key and
// tempo relations on the notes, seam bands), plus the chosen order profile's score (MG-695 catalogue frozen by MG-702;
// none by default), with the permutation baseline: every order up to 8 tracks, 100,000 seeded orders above
// (seed 20261203 unless --seed). Proposes an order and never changes the album (side effect read). Offline: no
// provider, no network, no process launch. Contract:
// specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/contracts/album-sequence.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumSequence(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    const album::Album& al = rev->album;
    std::string profileName = albumcmd::strParam(inv.params, "order_profile");
    if (profileName.empty()) profileName = "none";
    if (profileName != "none" && !album::isOrderProfile(profileName))
        return Result<Json>::fail("ws.album.order_profile",
                                  "unknown order profile '" + profileName + "' (classic-v1, rise-v1, arch-v1 or none)");

    auto inputs = albums.exportInputs(al);
    if (!inputs.ok()) return Result<Json>(inputs.error());
    std::vector<analysis::SeqTrack> tracks;
    std::vector<std::size_t> measured;  // album positions of the measured tracks
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const Composition* score = i < inputs->size() && inputs.value()[i].score ? &*inputs.value()[i].score : nullptr;
        tracks.push_back({al.tracks[i].id, score, al.tracks[i].energy});
        if (score) measured.push_back(i);
    }

    std::vector<album::TrackReadings> readings;
    std::optional<analysis::ProfileScorer> scorer;
    if (profileName != "none") {
        auto rd = albums.readings(al);
        if (!rd.ok()) return Result<Json>(rd.error());
        readings = std::move(rd).take();
        const double margin = al.margin;
        scorer = [&readings, &measured, profileName, margin](const std::vector<std::size_t>& order) {
            std::vector<album::TrackReadings> ordered;
            for (auto k : order) ordered.push_back(readings[measured[k]]);
            return album::orderProfileScore(profileName, ordered, margin);
        };
    }

    analysis::SeqOptions o;
    o.seed = inv.seed.value_or(analysis::kAlbumSequenceSeed);
    o.profile = profileName;
    album::RelationPlan plan;
    if (al.relations) {
        plan = *al.relations;
        o.planSource = "album";
    } else {
        plan = album::defaultRelationPlan(al.tracks.size());
        o.planSource = "default";
    }
    auto report = analysis::albumSequence(tracks, plan, scorer ? &*scorer : nullptr, o);
    if (!report.ok()) return Result<Json>(report.error());
    Json j = Json::object();
    j["outcome"] = report->nothingToOrder ? "nothing_to_order" : "sequenced";
    j["album"] = albumcmd::revisionJson(rev.value());
    j["sequence"] = analysis::albumSequenceJson(report.value());
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo sequenceCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "order_profile": {"type": "string", "minLength": 1, "maxLength": 64,
            "description": "order profile of the frozen catalogue (classic-v1, rise-v1, arch-v1) or none (default: none)"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "sequence", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["sequenced", "nothing_to_order"]},
        "album": {"type": "object"},
        "sequence": {"type": "object", "description": "mg.album.sequence/1; percentiles are numbers or null (fewer than two orders)",
            "required": ["schema", "method", "orders", "profile", "plan_source", "chosen", "current", "distribution", "curves", "not_measured", "statement"],
            "properties": {
            "schema": {"type": "string", "enum": ["mg.album.sequence/1"]},
            "method": {"type": "string", "enum": ["exhaustive", "sampled", "none"]},
            "orders": {"type": "integer", "minimum": 0}, "seed": {"type": "integer", "minimum": 0},
            "profile": {"type": "string"}, "plan_source": {"type": "string", "enum": ["album", "default", "file"]},
            "plan_reason": {"type": "string"},
            "chosen": {"type": "object"}, "current": {"type": "object"}, "distribution": {"type": "object"},
            "curves": {"type": "array", "items": {"type": "object"}},
            "not_measured": {"type": "array", "items": {"type": "string"}},
            "statement": {"type": "string"}}},
        "note": {"type": "string"}}})js");
    c.outcomes = {"sequenced", "nothing_to_order"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "sequence", "--project", "{project}", "--json"}, 7,
                   "without an album there is nothing to sequence"}};
    return c;
}

}  // namespace

void addAlbumSequenceCommand(Registry& r) {
    CommandRow row{"album sequence",
                   "best order of the album's measured tracks under its relation plan and an optional order profile, with the permutation baseline (positions among the album's orders, not quality)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumSequence};
    row.catalog = sequenceCatalog();
    r.add(std::move(row));
}

}  // namespace mg::studio
