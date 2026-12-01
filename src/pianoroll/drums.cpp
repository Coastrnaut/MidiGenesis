// Layered piano roll drum lanes (MG-426). Qt-free. RED-PHASE STUB: replaced by the implementation.
#include "midigenesis/pianoroll/drums.h"

namespace mg::roll {
std::string_view gmPercussionName(int) { return {}; }
bool isValidChannel(int) { return false; }
bool isPercussionChannel(int) { return false; }
std::string laneLabel(int) { return {}; }
std::string laneDescription(int) { return {}; }
LanePresentation lanePresentation(StableId, int, TrackRole, bool) { return {}; }
LanePresentation lanePresentation(const Scene&, StableId, bool) { return {}; }
DrumLaneLayout drumLaneLayout(const Viewport&) { return {}; }
}  // namespace mg::roll
