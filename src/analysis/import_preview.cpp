// MG-2995: see midigenesis/analysis/import_preview.h.
#include "midigenesis/analysis/import_preview.h"

#include "midigenesis/analysis/lead_lane_rule.h"

namespace mg::analysis {
namespace {
bool canLead(const Track& t) { return !t.notes.empty() && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }
}  // namespace

ImportPreview importPreview(const Composition& song) {
    ImportPreview p;
    for (const Track& t : song.tracks) {
        if (t.role == TrackRole::Lead && !p.lead) p.lead = p.parts.size();
        p.parts.push_back({t.name, t.notes.size(), t.role, canLead(t)});
    }
    if (!p.lead) p.suggestion = leadLaneByRule(song).track;
    return p;
}

bool applyLead(Composition& song, std::size_t part) {
    if (part >= song.tracks.size() || !canLead(song.tracks[part])) return false;
    for (Track& t : song.tracks)
        if (t.role == TrackRole::Lead) t.role = TrackRole::Other;
    song.tracks[part].role = TrackRole::Lead;
    return true;
}

}  // namespace mg::analysis
