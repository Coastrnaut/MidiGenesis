// MG-2396: register blend diagnosis. See register_blend.h.
#include "midigenesis/orchestration/register_blend.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace mg::orch {

namespace {

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

Status checkBars(const std::optional<int>& first, const std::optional<int>& last) {
    if (first.has_value() != last.has_value()) return Status::fail("orch.blend.bars", "a bar range needs a first and a last bar");
    if (first && (*first < 1 || *last < *first))
        return Status::fail("orch.blend.bars", "a bar range must start at bar 1 or later and end at or after its start");
    return okStatus();
}

}  // namespace

Result<std::vector<BlendDeclaration>> blendDeclarationsFromJson(const Json& list) {
    using R = Result<std::vector<BlendDeclaration>>;
    if (!list.isArray()) return R::fail("orch.blend.malformed", "the blend declarations are not a list");
    std::vector<BlendDeclaration> out;
    for (const Json& d : list.asArray()) {
        if (!d.isObject() || !d["tracks"].isArray() || d["tracks"].asArray().size() != 2 || !d["tracks"].asArray()[0].isString() ||
            !d["tracks"].asArray()[1].isString())
            return R::fail("orch.blend.malformed", "a blend declaration needs \"tracks\": two track names");
        BlendDeclaration b;
        b.trackA = d["tracks"].asArray()[0].asString();
        b.trackB = d["tracks"].asArray()[1].asString();
        if (d.contains("bars")) {
            const Json& bars = d["bars"];
            if (!bars.isArray() || bars.asArray().size() != 2 || !bars.asArray()[0].isInt() || !bars.asArray()[1].isInt())
                return R::fail("orch.blend.malformed", "\"bars\" must be [first, last]");
            b.firstBar = static_cast<int>(std::clamp<std::int64_t>(bars.asArray()[0].asInt(), -1, 1000000));
            b.lastBar = static_cast<int>(std::clamp<std::int64_t>(bars.asArray()[1].asInt(), -1, 1000000));
        }
        if (auto s = checkBars(b.firstBar, b.lastBar); !s) return R::fail(s.error().code, s.error().message);
        out.push_back(std::move(b));
    }
    return out;
}

Result<Json> registerBlendDiagnosis(const Composition& song, const std::vector<BlendDeclaration>& blends) {
    // Resolve declarations to track indexes.
    auto indexOf = [&](const std::string& name) -> Result<std::size_t> {
        std::optional<std::size_t> found;
        for (std::size_t i = 0; i < song.tracks.size(); ++i) {
            if (song.tracks[i].name != name) continue;
            if (found) return Result<std::size_t>::fail("orch.blend.track", "track name '" + name + "' is shared by two tracks");
            found = i;
        }
        if (!found) return Result<std::size_t>::fail("orch.blend.track", "no track named '" + name + "'");
        if (!pitchedTrack(song.tracks[*found])) return Result<std::size_t>::fail("orch.blend.track", "track '" + name + "' is not pitched");
        return *found;
    };
    struct Resolved {
        std::size_t a, b;
        std::optional<int> first, last;
    };
    std::vector<Resolved> resolved;
    for (const auto& d : blends) {
        if (auto s = checkBars(d.firstBar, d.lastBar); !s) return Result<Json>::fail(s.error().code, s.error().message);
        auto a = indexOf(d.trackA);
        if (!a) return Result<Json>::fail(a.error().code, a.error().message);
        auto b = indexOf(d.trackB);
        if (!b) return Result<Json>::fail(b.error().code, b.error().message);
        if (a.value() == b.value()) return Result<Json>::fail("orch.blend.pair", "a blend names track '" + d.trackA + "' twice");
        resolved.push_back(Resolved{std::min(a.value(), b.value()), std::max(a.value(), b.value()), d.firstBar, d.lastBar});
    }

    // (bar, a, b) -> note ids, with the metric's collision rule.
    std::map<std::tuple<int, std::size_t, std::size_t>, std::set<StableId>> groups;
    for (std::size_t a = 0; a < song.tracks.size(); ++a) {
        if (!pitchedTrack(song.tracks[a])) continue;
        for (std::size_t b = a + 1; b < song.tracks.size(); ++b) {
            if (!pitchedTrack(song.tracks[b])) continue;
            for (const auto& x : song.tracks[a].notes)
                for (const auto& y : song.tracks[b].notes)
                    if (std::abs(x.pitch - y.pitch) <= 2 && x.start < y.end() && y.start < x.end()) {
                        const int bar = song.timeMap.tickToBar(std::max<Tick>(0, std::max(x.start, y.start))).bar + 1;
                        auto& ids = groups[{bar, a, b}];
                        ids.insert(x.id);
                        ids.insert(y.id);
                    }
        }
    }

    Json findings = Json::array();
    Json lines = Json::array();
    int collisions = 0, blendCount = 0;
    std::set<std::pair<std::size_t, StableId>> involved;  // (track, id) of notes in collision findings
    for (const auto& [key, ids] : groups) {
        const auto& [bar, a, b] = key;
        std::optional<std::size_t> decl;
        for (std::size_t i = 0; i < resolved.size() && !decl; ++i) {
            const auto& r = resolved[i];
            if (r.a == a && r.b == b && (!r.first || (bar >= *r.first && bar <= *r.last))) decl = i;
        }
        const std::string& na = song.tracks[a].name;
        const std::string& nb = song.tracks[b].name;
        Json f = Json::object();
        f["bar"] = Json(bar);
        Json tr = Json::array();
        tr.push(Json(na));
        tr.push(Json(nb));
        f["tracks"] = std::move(tr);
        Json idj = Json::array();
        for (StableId id : ids) idj.push(Json(static_cast<std::int64_t>(id)));
        f["note_ids"] = std::move(idj);
        const std::string k = std::to_string(ids.size());
        if (decl) {
            ++blendCount;
            f["status"] = Json("blend");
            f["declaration"] = Json(static_cast<std::int64_t>(*decl));
            lines.push(Json("bar " + std::to_string(bar) + ": " + na + " and " + nb + " blend in register on purpose (" + k +
                            " notes, declaration " + std::to_string(*decl) + ")"));
        } else {
            ++collisions;
            f["status"] = Json("collision");
            lines.push(Json("bar " + std::to_string(bar) + ": " + na + " and " + nb + " collide in register (" + k + " notes)"));
            for (const auto& t : {a, b})
                for (const auto& n : song.tracks[t].notes)
                    if (ids.count(n.id)) involved.insert({t, n.id});
        }
        findings.push(std::move(f));
    }
    Json out = Json::object();
    out["schema"] = Json(kRegisterBlendSchema);
    out["collisions"] = Json(collisions);
    out["blends"] = Json(blendCount);
    out["involved_notes"] = Json(static_cast<std::int64_t>(involved.size()));
    out["findings"] = std::move(findings);
    out["lines"] = std::move(lines);
    return out;
}

}  // namespace mg::orch
