#pragma once
// MG-759 (R6-100): the album relation plan, schema "mg.album.relations/1", stored beside the bible as the optional
// `relations` object of the album JSON. One entry per adjacent pair of album tracks: a key relation (same, relative,
// dominant, subdominant, step, free), a tempo relation (ratio band [min, max], half_double, free) and optional seam
// bands per album seam metric id. The default plan is all `free` (measure only). The checks that read it are in
// midigenesis/analysis/album_relations.h; they use the key estimated from the notes, never a declared key field.
// Contract: specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/contracts/album-relations.md. Part of mg_core:
// no Qt, no network, no file I/O; deterministic.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::album {

inline constexpr const char* kRelationsSchema = "mg.album.relations/1";
inline constexpr double kHalfDoubleTolerance = 0.03;  // half_double: ratio within 3% of 0.5 or 2 (reversible default)

struct TempoRelation {
    std::string relation = "free";  // band | half_double | free
    double min = 0.0;               // band only: ratio = tempo(i+1) / tempo(i)
    double max = 0.0;
    bool operator==(const TempoRelation&) const = default;
};

struct PairRelation {
    std::string key = "free";  // same | relative | dominant | subdominant | step | free
    TempoRelation tempo;
    std::map<std::string, std::pair<double, double>> seams;  // album seam metric id -> [min, max]
    // MG-1418: the plan marks this join as meant (JSON `intended`, written only when true). A statement of the plan,
    // not of the connection quality; it changes no validation.
    bool intended = false;
    bool operator==(const PairRelation&) const = default;
};

struct RelationPlan {
    std::vector<PairRelation> pairs;  // pair k = album tracks k+1 and k+2 (1-based)
    bool operator==(const RelationPlan&) const = default;
};

const std::vector<std::string>& keyRelationNames();   // same, relative, dominant, subdominant, step, free
const std::vector<std::string>& tempoRelationNames(); // band, half_double, free
// The nine album seam metric ids a band may name: the six frozen MG-756 seam ids without the `seam.` prefix, then
// key_distance_fifths, key_profile_distance, tempo_ratio.
const std::vector<std::string>& albumSeamFieldIds();

// Errors (album diagnostics): ws.album.relations.schema (not an object, wrong schema, unknown or mistyped field),
// ws.album.relations.relation (unknown key or tempo relation name), ws.album.relations.band (min > max, non-finite,
// a tempo ratio <= 0, an unknown seam metric id), ws.album.relations.pairs (with trackCount: pairs != tracks - 1).
Status validateRelationPlan(const RelationPlan& p, std::optional<std::size_t> trackCount = std::nullopt);
Result<RelationPlan> parseRelationPlan(const Json& j);  // parse + validateRelationPlan(p) (pair count not checked)
Json relationPlanToJson(const RelationPlan& p);        // canonical (sorted keys); band min/max only for `band`
RelationPlan defaultRelationPlan(std::size_t trackCount);  // max(0, n - 1) pairs, every relation free, no bands

}  // namespace mg::album
