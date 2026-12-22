// MG-765 (R6-101): `studio album sequence [--order-profile ID|none] [--album TOKEN] [--seed N] --json` - the order of
// the album's measured tracks (tracks with a song version) that best meets the album's relation plan (MG-759: key and
// tempo relations on the notes, seam bands), plus the chosen order profile's score (MG-695 catalogue frozen by MG-702;
// none by default), with the permutation baseline: every order up to 8 tracks, 100,000 seeded orders above
// (seed 20261203 unless --seed). Proposes an order and never changes the album (side effect read). Offline: no
// provider, no network, no process launch. Contract:
// specs/765-mg-765-album-sequencing-with-relation-objectives-and-ex/contracts/album-sequence.md. Qt-free.
// MG-1418 AC-3: --profile-file FILE (mg.album.order_profile/1, album::parseUserOrderProfile) ranks the orders under a
// musician's own seam bands instead of a catalogue profile: an order that breaks a band on k adjacent pairs scores
// k x kUserProfileWeight, so whenever some order meets every band the chosen one does; the result names the profile
// and the chosen order's breaks (`user_profile`). Not combined with --order-profile.
// MG-1423 AC-3: --order-profile low-energy-v1, an advisory sequence profile outside the frozen catalogue
// (album_low_energy.h): an order scores k x kUserProfileWeight for k lowest-energy songs (by measured energy) in the
// opener zone, and the result adds `low_energy` (low set, energies, zone, proposed positions, keeps_away).
#include <optional>
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_low_energy.h"
#include "midigenesis/analysis/album_continuity.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

inline constexpr std::size_t kUserProfileWeight = 1000000;  // above any relation + seam total of an album order
inline constexpr std::size_t kMaxProfileFileBytes = 64 * 1024;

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
    const bool lowEnergy = profileName == album::kLowEnergyProfileName;  // MG-1423
    if (profileName != "none" && !lowEnergy && !album::isOrderProfile(profileName))
        return Result<Json>::fail("ws.album.order_profile",
                                  "unknown order profile '" + profileName + "' (classic-v1, rise-v1, arch-v1, low-energy-v1 or none)");

    // MG-1418 AC-3: a user order profile file.
    std::optional<album::UserOrderProfile> user;
    if (const std::string file = albumcmd::strParam(inv.params, "profile_file"); !file.empty()) {
        if (profileName != "none")
            return Result<Json>::fail("ws.album.order_profile", "give either --order-profile or --profile-file, not both");
        auto text = readText(file, kMaxProfileFileBytes + 1);
        if (!text.ok()) return Result<Json>::fail("studio.io.album", "cannot read the order profile file: " + text.error().message);
        if (text->size() > kMaxProfileFileBytes) return Result<Json>::fail("studio.io.album", "the order profile file is larger than 64 KiB");
        auto parsed = Json::parse(text.value());
        if (!parsed.ok()) return Result<Json>::fail("ws.album.order_profile_file", "the order profile file is not valid JSON: " + parsed.error().message);
        auto up = album::parseUserOrderProfile(parsed.value());
        if (!up.ok()) return Result<Json>(up.error());
        user = std::move(up).take();
    }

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
    std::vector<album::TrackReadings> measuredReadings;  // MG-1423: readings of the measured tracks, album order
    album::LowEnergyPlan lowPlan;
    if (profileName != "none" || user) {
        auto rd = albums.readings(al);
        if (!rd.ok()) return Result<Json>(rd.error());
        readings = std::move(rd).take();
        const double margin = al.margin;
        if (lowEnergy) {
            for (auto k : measured) measuredReadings.push_back(readings[k]);
            lowPlan = album::lowEnergyPlan(measuredReadings);
            scorer = [&lowPlan](const std::vector<std::size_t>& order) -> std::optional<std::size_t> {
                return album::lowEnergyBreaks(lowPlan, order) * kUserProfileWeight;
            };
        } else if (user) {
            const album::UserOrderProfile prof = *user;
            scorer = [&readings, &measured, prof](const std::vector<std::size_t>& order) -> std::optional<std::size_t> {
                std::vector<album::TrackReadings> ordered;
                for (auto k : order) ordered.push_back(readings[measured[k]]);
                return album::userOrderProfileBreaks(prof, ordered).size() * kUserProfileWeight;
            };
        } else {
            scorer = [&readings, &measured, profileName, margin](const std::vector<std::size_t>& order) {
                std::vector<album::TrackReadings> ordered;
                for (auto k : order) ordered.push_back(readings[measured[k]]);
                return album::orderProfileScore(profileName, ordered, margin);
            };
        }
    }

    analysis::SeqOptions o;
    o.seed = inv.seed.value_or(analysis::kAlbumSequenceSeed);
    o.profile = user ? "user:" + user->name : profileName;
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
    if (user) {  // MG-1418 AC-3
        Json u = album::userOrderProfileJson(*user);
        std::vector<album::TrackReadings> ordered;
        for (auto k : report->chosen.indices) ordered.push_back(readings[measured[k]]);
        const auto breaks = album::userOrderProfileBreaks(*user, ordered);
        Json b = Json::array();
        for (auto p : breaks) {
            Json pair = Json::array();
            pair.push(Json(static_cast<std::int64_t>(p + 1)));
            pair.push(Json(static_cast<std::int64_t>(p + 2)));
            b.push(pair);
        }
        u["chosen_breaks"] = b;
        u["chosen_meets_bands"] = breaks.empty();
        j["user_profile"] = u;
    }
    if (inv.params["continuity"].isBool() && inv.params["continuity"].asBool())  // MG-1880: album order among the controls
        j["continuity"] = analysis::albumContinuityJson(analysis::albumContinuity(tracks, o));
    if (lowEnergy && !report->nothingToOrder)  // MG-1423
        j["low_energy"] = album::lowEnergyJson(lowPlan, measuredReadings, report->chosen.indices);
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo sequenceCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "order_profile": {"type": "string", "minLength": 1, "maxLength": 64,
            "description": "order profile of the frozen catalogue (classic-v1, rise-v1, arch-v1), the advisory low-energy-v1 (MG-1423: keeps the lowest-energy songs out of the opening positions) or none (default: none)"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "profile_file": {"type": "string", "minLength": 1, "maxLength": 4096,
            "description": "user order profile file, mg.album.order_profile/1 (seam bands per adjacent pair; not with order_profile)"},
        "continuity": {"type": "boolean", "description": "MG-1880: also report each join measure of the album order and its percentile among the same control orders (descriptive, not quality)"}}})js");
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
        "low_energy": {"type": "object", "description": "MG-1423, only with --order-profile low-energy-v1 and two or more measured tracks: profile, low_set [{id, energy}], opener_zone, positions [{id, position}], breaks, keeps_away, statement"},
        "continuity": {"type": "object", "description": "MG-1880, only with --continuity: mg.album.continuity/1 (method, orders, seed, order, metrics [{metric, value, joins, percentile, controls}], not_measured, statement)"},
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
    row.flags = {"continuity"};  // MG-1880
    r.add(std::move(row));
}

}  // namespace mg::studio
