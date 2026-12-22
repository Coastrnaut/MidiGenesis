// MG-702 (R6-057): `studio album arc` - the album order's score under an explicitly named order profile against every
// other order of the same tracks (exhaustive up to 8 tracks, a seeded sample of 10,000 orders above), from the MG-695
// arc baseline in mg_core. Without --order-profile nothing is scored ("no profile chosen", exit 0); the album's stored
// order_profile never substitutes for the option. The profiles are the frozen catalogue
// docs/lab/engineering/rounds/round6/contracts/order-profiles.md. Read-only, offline, deterministic; adds no scoring
// rule. Contract: specs/702-mg-702-album-arc-check-command-and-order-profile-catalo/contracts/studio-album-arc.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio {

namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Result<Json> cmdAlbumArc(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto rev = albumcmd::chosenAlbum(inv, albums);
    if (!rev.ok()) return Result<Json>(rev.error());
    album::Album al = rev->album;
    const std::optional<std::string> stored = al.orderProfile;
    al.orderProfile.reset();  // only --order-profile chooses a profile (FR-004)
    auto readings = albums.readings(al);
    if (!readings.ok()) return Result<Json>(readings.error());

    const std::string chosen = albumcmd::strParam(inv.params, "order_profile");
    Json j = Json::object();
    j["album"] = albumcmd::revisionJson(rev.value());
    j["order"] = albumcmd::orderJson(al);
    j["tracks"] = albumcmd::trackSourcesJson(readings.value());
    if (stored) j["album_order_profile"] = *stored;
    if (chosen.empty()) {
        j["outcome"] = "no_profile_chosen";
        Json arc = Json::object();
        arc["statement"] = "no profile chosen";
        j["arc"] = arc;
    } else {
        auto b = album::arcBaseline(al, readings.value(), chosen, inv.seed.value_or(album::kArcBaselineSeed));
        if (!b.ok()) return Result<Json>(b.error());
        Json arc = album::arcBaselineToJson(b.value());
        arc.mutObject().erase("outcome");  // the verdict lives in result.outcome
        if (b->orders == 0) arc["percentile"] = Json();  // nothing to rank: unknown, never 0
        // MG-1419: the album order's rank and ties among the compared orders, only with --rank (the MG-702 result is
        // unchanged without it).
        if (inv.params["rank"].isBool() && inv.params["rank"].asBool() && b->orders > 0) {
            arc["rank"] = static_cast<std::uint64_t>(b->rank);
            arc["ties"] = static_cast<std::uint64_t>(b->ties);
            if (b->ties > 0)
                arc["tie_statement"] = "tie: " + std::to_string(b->ties) + " other " + (b->ties == 1 ? "order reaches" : "orders reach") +
                                       " the album order's score " + std::to_string(b->observedScore) + " (rank " +
                                       std::to_string(b->rank) + " of " + std::to_string(b->orders) + " " + b->method + " orders)";
        }
        j["outcome"] = "scored";
        j["arc"] = arc;
        // MG-2673: an advisory order (never applied) only when asked for and at least one order was compared.
        if (inv.params["suggest_order"].isBool() && inv.params["suggest_order"].asBool() && b->orders > 0) {
            Json order = Json::array();
            std::vector<std::string> ids;
            for (std::size_t pos : b->bestOrder) ids.push_back(al.tracks[pos].id);
            for (const auto& id : ids) order.push(Json(id));
            bool same = ids.size() == al.tracks.size();
            for (std::size_t i = 0; same && i < ids.size(); ++i) same = ids[i] == al.tracks[i].id;
            const std::string of = b->method == "sampled" ? "the best of " + std::to_string(b->orders) + " sampled orders"
                                                          : "the best of " + std::to_string(b->orders) + " orders";
            Json sug = Json::object();
            sug["order"] = order;
            sug["score"] = static_cast<std::uint64_t>(b->bestScore);
            sug["applied"] = false;
            sug["same_as_album"] = same;
            sug["statement"] = same ? "advisory: the album order already reaches score " + std::to_string(b->bestScore) + ", " + of +
                                          " under " + b->profile + "; the album is not re-ordered"
                                    : "advisory: an order of the same tracks reaching score " + std::to_string(b->bestScore) + ", " + of +
                                          " under " + b->profile + "; the album is not re-ordered";
            j["suggestion"] = sug;
        }
        // MG-1421: the adjacent pair and the rule that separate the chosen order from the next best one, only with
        // --deciding-pair (advisory; the album is never re-ordered).
        if (inv.params["deciding_pair"].isBool() && inv.params["deciding_pair"].asBool() && b->orders > 0) {
            auto d = album::arcDecidingPair(al, readings.value(), chosen, inv.seed.value_or(album::kArcBaselineSeed));
            if (!d.ok()) return Result<Json>(d.error());
            j["deciding_pair"] = album::arcDecidingPairToJson(al, d.value());
        }
    }
    j["note"] = albumcmd::kAlbumNote;
    return j;
}

CatalogInfo arcCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "order_profile": {"type": "string", "minLength": 1, "maxLength": 64,
            "description": "order profile of the frozen catalogue: classic-v1, rise-v1 or arch-v1 (no default)"},
        "album": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album revision token, default the head"},
        "suggest_order": {"type": "boolean", "description": "MG-2673: also report an advisory order reaching the best score (never applied)"},
        "rank": {"type": "boolean", "description": "MG-1419: also report the album order's rank and ties among the compared orders"},
        "deciding_pair": {"type": "boolean", "description": "MG-1421: also report the adjacent pair and rule that separate the chosen order from the next best one"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "order", "tracks", "arc", "note"], "properties": {
        "outcome": {"type": "string", "enum": ["scored", "no_profile_chosen"]},
        "album": {"type": "object"}, "order": {"type": "array", "items": {"type": "string"}},
        "tracks": {"type": "array", "items": {"type": "object", "required": ["id", "measured"],
            "properties": {"id": {"type": "string"}, "measured": {"type": "boolean"}}}},
        "album_order_profile": {"type": "string"},
        "arc": {"type": "object", "description": "percentile (number, null when no order was compared) besides the typed fields",
            "required": ["statement"], "properties": {"statement": {"type": "string"},
            "profile": {"type": "string"}, "rule": {"type": "string"}, "observed_score": {"type": "integer", "minimum": 0},
            "orders": {"type": "integer", "minimum": 0}, "method": {"type": "string", "enum": ["exhaustive", "sampled"]},
            "seed": {"type": "integer", "minimum": 0}, "distribution": {"type": "object"},
            "best_score": {"type": "integer", "minimum": 0},
            "worst_score": {"type": "integer", "minimum": 0},
            "rank": {"type": "integer", "minimum": 1, "description": "MG-1419, --rank only: 1 + compared orders with a strictly lower score"},
            "ties": {"type": "integer", "minimum": 0, "description": "MG-1419: other compared orders with exactly the album order's score"},
            "tie_statement": {"type": "string", "description": "MG-1419: present when ties > 0"}}},
        "suggestion": {"type": "object", "description": "MG-2673, only with --suggest-order on a scored report with orders compared",
            "required": ["order", "score", "applied", "same_as_album", "statement"], "properties": {
            "order": {"type": "array", "items": {"type": "string"}}, "score": {"type": "integer", "minimum": 0},
            "applied": {"type": "boolean", "enum": [false]}, "same_as_album": {"type": "boolean"}, "statement": {"type": "string"}}},
        "deciding_pair": {"type": "object", "description": "MG-1421, only with --deciding-pair on a scored report with orders compared; next_order, next_score, rule and pair are null when no order scores above the chosen one",
            "required": ["chosen_order", "chosen_score", "chosen_is_album", "next_order", "next_score", "rule", "pair", "statement"], "properties": {
            "chosen_order": {"type": "array", "items": {"type": "string"}}, "chosen_score": {"type": "integer", "minimum": 0},
            "chosen_is_album": {"type": "boolean"}, "statement": {"type": "string"}}},
        "note": {"type": "string"}}})js");
    c.outcomes = {"scored", "no_profile_chosen"};
    c.sideEffect = "read";
    c.examples = {{{"studio", "album", "arc", "--project", "{project}", "--order-profile", "classic-v1", "--json"}, 7,
                   "without an album there is no order to score"},
                  {{"studio", "album", "arc", "--project", "{project}", "--json"}, 7,
                   "without --order-profile nothing is scored (no profile chosen); here the workspace has no album"}};
    return c;
}

}  // namespace

void addAlbumArcCommand(Registry& r) {
    CommandRow row{"album arc",
                   "album order score under a named order profile against all other orders (--order-profile NAME; none: no profile chosen)",
                   nullptr, true, {0, 1, 2, 3, 4, 5, 7}, cmdAlbumArc};
    row.catalog = arcCatalog();
    row.flags = {"suggest-order", "rank", "deciding-pair"};  // MG-2673, MG-1419, MG-1421
    r.add(std::move(row));
}

}  // namespace mg::studio
