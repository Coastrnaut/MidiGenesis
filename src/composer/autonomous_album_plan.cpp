// MG-759 (R6-100): album relation plan. See include/midigenesis/composer/autonomous_album_plan.h.
#include "midigenesis/composer/autonomous_album_plan.h"

#include <algorithm>
#include <cmath>

namespace mg::album {

namespace {

Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool among(const std::vector<std::string>& names, const std::string& v) {
    return std::find(names.begin(), names.end(), v) != names.end();
}

std::string pairName(std::size_t k) { return "pair " + std::to_string(k + 1) + "-" + std::to_string(k + 2); }

Status onlyKeys(const Json& j, const std::string& where, std::initializer_list<std::string_view> allowed) {
    if (!j.isObject()) return err("ws.album.relations.schema", where + " must be an object");
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (std::find(allowed.begin(), allowed.end(), k) == allowed.end())
            return err("ws.album.relations.schema", where + ": unknown field '" + k + "'");
    }
    return okStatus();
}

Result<double> numberAt(const Json& j, const char* key, const std::string& where) {
    if (!j.contains(key) || !j[key].isNumber())
        return err("ws.album.relations.band", where + ": '" + key + "' must be a number");
    return j[key].asDouble();
}

}  // namespace

const std::vector<std::string>& keyRelationNames() {
    static const std::vector<std::string> v = {"same", "relative", "dominant", "subdominant", "step", "free"};
    return v;
}

const std::vector<std::string>& tempoRelationNames() {
    static const std::vector<std::string> v = {"band", "half_double", "free"};
    return v;
}

const std::vector<std::string>& albumSeamFieldIds() {
    static const std::vector<std::string> v = {"pitch_jump",        "density_step",        "harmonic_continuity",
                                               "cadence_at_boundary", "closing_long_note", "closing_tonic",
                                               "key_distance_fifths", "key_profile_distance", "tempo_ratio"};
    return v;
}

Status validateRelationPlan(const RelationPlan& p, std::optional<std::size_t> trackCount) {
    for (std::size_t k = 0; k < p.pairs.size(); ++k) {
        const PairRelation& r = p.pairs[k];
        if (!among(keyRelationNames(), r.key))
            return err("ws.album.relations.relation", pairName(k) + ": unknown key relation '" + r.key +
                                                          "' (same, relative, dominant, subdominant, step, free)");
        if (!among(tempoRelationNames(), r.tempo.relation))
            return err("ws.album.relations.relation", pairName(k) + ": unknown tempo relation '" + r.tempo.relation +
                                                          "' (band, half_double, free)");
        if (r.tempo.relation == "band") {
            if (!std::isfinite(r.tempo.min) || !std::isfinite(r.tempo.max))
                return err("ws.album.relations.band", pairName(k) + ": the tempo band must be finite");
            if (r.tempo.min <= 0.0 || r.tempo.max <= 0.0)
                return err("ws.album.relations.band", pairName(k) + ": a tempo ratio must be > 0");
            if (r.tempo.min > r.tempo.max) return err("ws.album.relations.band", pairName(k) + ": the tempo band has min > max");
        }
        for (const auto& [id, band] : r.seams) {
            if (!among(albumSeamFieldIds(), id))
                return err("ws.album.relations.band", pairName(k) + ": unknown seam metric id '" + id + "'");
            if (!std::isfinite(band.first) || !std::isfinite(band.second))
                return err("ws.album.relations.band", pairName(k) + ": the band of " + id + " must be finite");
            if (band.first > band.second) return err("ws.album.relations.band", pairName(k) + ": the band of " + id + " has min > max");
        }
    }
    if (trackCount) {
        const std::size_t want = *trackCount > 0 ? *trackCount - 1 : 0;
        if (p.pairs.size() != want)
            return err("ws.album.relations.pairs", "the relation plan has " + std::to_string(p.pairs.size()) +
                                                       " pairs; the album has " + std::to_string(*trackCount) + " tracks, so it needs " +
                                                       std::to_string(want));
    }
    return okStatus();
}

Result<RelationPlan> parseRelationPlan(const Json& j) {
    if (!j.isObject()) return err("ws.album.relations.schema", "a relation plan is a JSON object");
    if (!j.contains("schema") || !j["schema"].isString() || j["schema"].asString() != kRelationsSchema)
        return err("ws.album.relations.schema", "schema must be \"mg.album.relations/1\"");
    if (auto s = onlyKeys(j, "relations", {"schema", "pairs"}); !s.ok()) return s.error();
    if (!j["pairs"].isArray()) return err("ws.album.relations.schema", "relations: 'pairs' must be an array");
    RelationPlan p;
    std::size_t k = 0;
    for (const auto& e : j["pairs"].asArray()) {
        const std::string where = pairName(k++);
        if (auto s = onlyKeys(e, where, {"key", "tempo", "seams", "intended"}); !s.ok()) return s.error();
        PairRelation r;
        if (e.contains("intended")) {  // MG-1418
            if (!e["intended"].isBool()) return err("ws.album.relations.schema", where + ": 'intended' must be true or false");
            r.intended = e["intended"].asBool();
        }
        if (e.contains("key")) {
            if (!e["key"].isString()) return err("ws.album.relations.schema", where + ": 'key' must be a string");
            r.key = e["key"].asString();
        }
        if (e.contains("tempo")) {
            const Json& t = e["tempo"];
            if (auto s = onlyKeys(t, where + " tempo", {"relation", "min", "max"}); !s.ok()) return s.error();
            if (!t["relation"].isString()) return err("ws.album.relations.schema", where + ": tempo 'relation' must be a string");
            r.tempo.relation = t["relation"].asString();
            if (r.tempo.relation == "band") {
                auto lo = numberAt(t, "min", where + " tempo");
                if (!lo.ok()) return lo.error();
                auto hi = numberAt(t, "max", where + " tempo");
                if (!hi.ok()) return hi.error();
                r.tempo.min = lo.value();
                r.tempo.max = hi.value();
            } else if (t.contains("min") || t.contains("max")) {
                return err("ws.album.relations.schema", where + ": tempo min and max belong to relation 'band' only");
            }
        }
        if (e.contains("seams")) {
            const Json& s = e["seams"];
            if (!s.isObject()) return err("ws.album.relations.schema", where + ": 'seams' must be an object");
            for (const auto& [id, band] : s.asObject()) {
                if (!band.isArray() || band.size() != 2 || !band.asArray()[0].isNumber() || !band.asArray()[1].isNumber())
                    return err("ws.album.relations.band", where + ": the band of " + id + " must be [min, max]");
                r.seams[id] = {band.asArray()[0].asDouble(), band.asArray()[1].asDouble()};
            }
        }
        p.pairs.push_back(std::move(r));
    }
    if (auto s = validateRelationPlan(p); !s.ok()) return s.error();
    return p;
}

Json relationPlanToJson(const RelationPlan& p) {
    Json j = Json::object();
    j["schema"] = kRelationsSchema;
    Json pairs = Json::array();
    for (const auto& r : p.pairs) {
        Json e = Json::object();
        e["key"] = r.key;
        Json t = Json::object();
        t["relation"] = r.tempo.relation;
        if (r.tempo.relation == "band") {
            t["min"] = r.tempo.min;
            t["max"] = r.tempo.max;
        }
        e["tempo"] = t;
        Json s = Json::object();
        for (const auto& [id, band] : r.seams) {
            Json b = Json::array();
            b.push(Json(band.first));
            b.push(Json(band.second));
            s[id] = b;
        }
        e["seams"] = s;
        if (r.intended) e["intended"] = true;  // MG-1418: absent when false, so unmarked plans keep their bytes
        pairs.push(e);
    }
    j["pairs"] = pairs;
    return j;
}

RelationPlan defaultRelationPlan(std::size_t trackCount) {
    RelationPlan p;
    p.pairs.resize(trackCount > 0 ? trackCount - 1 : 0);
    return p;
}

}  // namespace mg::album
