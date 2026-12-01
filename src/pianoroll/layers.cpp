// Layered piano roll track layer model (MG-409). Qt-free. Never reads or writes the song beyond track IDs.
#include "midigenesis/pianoroll/layers.h"

#include <algorithm>
#include <set>
#include <string>

namespace mg::roll {

namespace {
Status unknown(StableId id) { return Status::fail("pianoroll.unknown_track", "no layer for track " + std::to_string(id)); }
Status malformed(const std::string& why) { return Status::fail("pianoroll.layers_malformed", why); }

Result<std::vector<StableId>> songTrackIds(const Composition& song) {
    std::vector<StableId> ids;
    std::set<StableId> seen;
    for (const auto& t : song.tracks) {
        if (!seen.insert(t.id).second)
            return Result<std::vector<StableId>>::fail("pianoroll.duplicate_track_id", "track id " + std::to_string(t.id) + " appears twice");
        ids.push_back(t.id);
    }
    return ids;
}
}  // namespace

bool isHexColor(std::string_view s) {
    if (s.size() != 7 || s[0] != '#') return false;
    return std::all_of(s.begin() + 1, s.end(), [](char ch) {
        return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
    });
}

Result<TrackLayerModel> TrackLayerModel::fromSong(const Composition& song) {
    TrackLayerModel m;
    if (auto st = m.reconcile(song); !st.ok()) return st.error();
    return m;
}

Status TrackLayerModel::reconcile(const Composition& song) {
    auto ids = songTrackIds(song);
    if (!ids.ok()) return ids.error();
    const std::set<StableId> present(ids.value().begin(), ids.value().end());
    std::vector<TrackLayer> next;
    std::set<StableId> kept;
    for (const auto& l : layers_)
        if (present.count(l.trackId)) {
            next.push_back(l);
            kept.insert(l.trackId);
        }
    for (StableId id : ids.value())
        if (!kept.count(id)) next.push_back({id, true, true, std::nullopt});
    if (next.size() > kMaxLayers) return Status::fail("pianoroll.layers_malformed", "more than 4096 tracks");
    const bool fresh = layers_.empty();
    layers_ = std::move(next);
    // Keep the active layer if it still exists and is visible; otherwise (or for a fresh model) take the first visible
    // editable layer. A deliberately cleared active layer (0) stays cleared.
    const TrackLayer* a = active_ ? find(active_) : nullptr;
    if ((active_ != 0 && (!a || !a->visible)) || (fresh && active_ == 0))
        active_ = layers_.empty() ? 0 : nextActiveAfter(layers_.size() - 1);
    return okStatus();
}

const TrackLayer* TrackLayerModel::find(StableId trackId) const {
    for (const auto& l : layers_)
        if (l.trackId == trackId) return &l;
    return nullptr;
}

TrackLayer* TrackLayerModel::findMut(StableId trackId) {
    for (auto& l : layers_)
        if (l.trackId == trackId) return &l;
    return nullptr;
}

// First visible and editable layer after `index` in display order, wrapping around (index itself last); 0 if none.
StableId TrackLayerModel::nextActiveAfter(std::size_t index) const {
    const std::size_t n = layers_.size();
    for (std::size_t k = 1; k <= n; ++k) {
        const TrackLayer& l = layers_[(index + k) % n];
        if (l.visible && l.editable) return l.trackId;
    }
    return 0;
}

Status TrackLayerModel::setVisible(StableId trackId, bool visible) {
    TrackLayer* l = findMut(trackId);
    if (!l) return unknown(trackId);
    l->visible = visible;
    if (!visible && active_ == trackId) {
        const std::size_t idx = std::size_t(l - layers_.data());
        active_ = nextActiveAfter(idx);
    }
    return okStatus();
}

Status TrackLayerModel::setEditable(StableId trackId, bool editable) {
    TrackLayer* l = findMut(trackId);
    if (!l) return unknown(trackId);
    l->editable = editable;
    return okStatus();
}

Status TrackLayerModel::setActive(StableId trackId) {
    if (trackId == 0) {
        active_ = 0;
        return okStatus();
    }
    const TrackLayer* l = find(trackId);
    if (!l) return unknown(trackId);
    if (!l->visible) return Status::fail("pianoroll.layer_hidden", "a hidden track cannot be the active layer; show it first");
    active_ = trackId;
    return okStatus();
}

Status TrackLayerModel::move(StableId trackId, std::size_t index) {
    auto it = std::find_if(layers_.begin(), layers_.end(), [&](const TrackLayer& l) { return l.trackId == trackId; });
    if (it == layers_.end()) return unknown(trackId);
    const TrackLayer moved = *it;
    layers_.erase(it);
    layers_.insert(layers_.begin() + std::ptrdiff_t(std::min(index, layers_.size())), moved);
    return okStatus();
}

Status TrackLayerModel::setColor(StableId trackId, std::optional<std::string> color) {
    TrackLayer* l = findMut(trackId);
    if (!l) return unknown(trackId);
    if (color && !isHexColor(*color))
        return Status::fail("pianoroll.color_malformed", "track colour must be #RRGGBB");
    l->color = std::move(color);
    return okStatus();
}

LayerOrder TrackLayerModel::renderOrder() const {
    LayerOrder o;
    o.layers.reserve(layers_.size());
    for (const auto& l : layers_) o.layers.push_back({l.trackId, l.visible, l.editable});
    o.active = active_;
    return o;
}

Json TrackLayerModel::toJson() const {
    Json doc = Json::object();
    doc["kind"] = Json(kKind);
    doc["version"] = Json(kVersion);
    doc["active"] = Json(std::uint64_t(active_));
    JsonArray arr;
    for (const auto& l : layers_) {
        Json j = Json::object();
        j["track"] = Json(std::uint64_t(l.trackId));
        j["visible"] = Json(l.visible);
        j["editable"] = Json(l.editable);
        if (l.color) j["color"] = Json(*l.color);
        arr.push_back(std::move(j));
    }
    doc["layers"] = Json(std::move(arr));
    return doc;
}

Result<TrackLayerModel> TrackLayerModel::fromJson(const Json& doc) {
    if (!doc.isObject()) return malformed("layer document must be an object").error();
    if (!doc["kind"].isString() || doc["kind"].asString() != kKind) return malformed("layer document kind must be mg.trackLayers").error();
    if (!doc["version"].isInt()) return malformed("layer document version missing").error();
    const auto version = doc["version"].asInt();
    if (version > kVersion)
        return Result<TrackLayerModel>::fail("pianoroll.layers_version",
                                             "layer document version " + std::to_string(version) + " is newer than supported 1");
    if (version < 1) return malformed("layer document version must be 1").error();
    if (!doc["layers"].isArray()) return malformed("layers must be an array").error();
    const auto& arr = doc["layers"].asArray();
    if (arr.size() > kMaxLayers) return malformed("more than 4096 layers").error();
    TrackLayerModel m;
    std::set<StableId> seen;
    for (const auto& j : arr) {
        if (!j.isObject() || !j["track"].isInt() || j["track"].asInt() <= 0 || !j["visible"].isBool() || !j["editable"].isBool())
            return malformed("each layer needs a positive track id and boolean visible/editable").error();
        TrackLayer l;
        l.trackId = StableId(j["track"].asInt());
        l.visible = j["visible"].asBool();
        l.editable = j["editable"].asBool();
        if (j.contains("color")) {
            if (!j["color"].isString() || !isHexColor(j["color"].asString())) return malformed("layer colour must be #RRGGBB").error();
            l.color = j["color"].asString();
        }
        if (!seen.insert(l.trackId).second) return malformed("duplicate track id in layer document").error();
        m.layers_.push_back(std::move(l));
    }
    if (!doc["active"].isInt() || doc["active"].asInt() < 0) return malformed("active must be a track id or 0").error();
    m.active_ = StableId(doc["active"].asInt());
    if (m.active_ != 0) {
        const TrackLayer* a = m.find(m.active_);
        if (!a || !a->visible) return malformed("active track must be a visible layer").error();
    }
    return m;
}

}  // namespace mg::roll
