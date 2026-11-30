#pragma once
// Layered piano roll: track layer model (MG-409). Qt-free, part of mg_core.
// Per stable track ID: visible, editable, display position and an optional colour override, plus one active track.
// The model is a view preference: it never reads or writes the song beyond track IDs (no mute/solo/lock, no
// metadata), creates no song revision and is saved as its own versioned document ("mg.trackLayers").
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/hittest.h"

namespace mg::roll {

struct TrackLayer {
    StableId trackId = 0;
    bool visible = true;
    bool editable = true;
    std::optional<std::string> color;  // "#RRGGBB" user override; accessibility checked by MG-410
    bool operator==(const TrackLayer&) const = default;
};

bool isHexColor(std::string_view s);  // ^#[0-9A-Fa-f]{6}$

class TrackLayerModel {
public:
    static constexpr int kVersion = 1;
    static constexpr std::size_t kMaxLayers = 4096;
    static constexpr const char* kKind = "mg.trackLayers";

    // Errors: pianoroll.duplicate_track_id.
    static Result<TrackLayerModel> fromSong(const Composition& song);
    // Keeps known IDs (order and flags), appends new IDs visible+editable, drops missing IDs. On error the model is
    // unchanged. Errors: pianoroll.duplicate_track_id.
    Status reconcile(const Composition& song);

    const std::vector<TrackLayer>& layers() const { return layers_; }  // display order, top of the track list first
    StableId active() const { return active_; }                       // 0 = none
    const TrackLayer* find(StableId trackId) const;

    // Every failed operation leaves the model unchanged.
    Status setVisible(StableId trackId, bool visible);   // hiding the active layer moves active (see data-model)
    Status setEditable(StableId trackId, bool editable);
    Status setActive(StableId trackId);                  // 0 clears; errors pianoroll.unknown_track, pianoroll.layer_hidden
    Status move(StableId trackId, std::size_t index);    // index clamped to the list
    Status setColor(StableId trackId, std::optional<std::string> color);  // pianoroll.color_malformed

    LayerOrder renderOrder() const;  // MG-407 input: display order, active drawn in front

    Json toJson() const;
    // Errors: pianoroll.layers_version (newer), pianoroll.layers_malformed. Unknown extra fields are ignored.
    static Result<TrackLayerModel> fromJson(const Json& doc);

    bool operator==(const TrackLayerModel&) const = default;

private:
    std::vector<TrackLayer> layers_;
    StableId active_ = 0;
    TrackLayer* findMut(StableId trackId);
    StableId nextActiveAfter(std::size_t index) const;
};

}  // namespace mg::roll
