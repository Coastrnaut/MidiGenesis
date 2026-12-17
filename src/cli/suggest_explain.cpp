#include "suggest_explain.h"

namespace mg::cli {
// The melody.* terms of the MIDI side come from the pinned lead track. Every other melody-line metric
// (development.*, phrase and interval families in analyze --all) reads the whole-song melody source, whose last
// fallback is the pitched track with the highest mean pitch, so moving another track on top can make them unknown.
void addTermExplanations(Json& out, const Composition& imported, const std::string& leadTrack,
                         const std::vector<analysis::MetricResult>& measured, const Json& chartReport) {
    const auto source = analysis::melodySource(imported);
    Json tracks = Json::array();
    for (const auto& t : source.tracks) tracks.push(t);
    out["midi"]["melody"] = JsonObject{{"weighted_terms_track", leadTrack},
        {"melody_source", analysis::melodySourceKindName(source.kind)}, {"melody_source_tracks", tracks},
        {"note", source.note}};
    out["midi"]["unknown"] = Json::object();
    out["midi"]["explanations"] = Json::object();
    for (const auto& m : measured) {
        if (m.unknown) out["midi"]["unknown"][m.id] = m.explanation;
        else out["midi"]["explanations"][m.id] = m.explanation;
    }
    out["chart"]["unknown"] = Json::object();
    for (const auto& [id, v] : chartReport["metrics"].asObject())
        if (!v.isNumber()) out["chart"]["unknown"][id] = std::string("unknown in the chart analysis (no reason recorded there)");
}

void classSoundLanes(Composition& imported, const std::string& weights) {
    for (auto& t : imported.tracks)
        if (analysis::unpitchedSoundLane(weights, t.name)) t.role = TrackRole::Percussion;
}
}  // namespace mg::cli
