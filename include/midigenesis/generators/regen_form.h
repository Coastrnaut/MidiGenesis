#pragma once
// MG-2719 (extends MG-766): the place of a regenerated span in the song's form. The section holding the span's start bar
// gives the engine the MG-673 position-in-form cue (index, count, declared tension; no cadence cue); when the span ends
// exactly where that section ends and another section starts there, the MG-766 boundary step shapes the span's last bar
// (fill ramp for drum roles, pickup for pitched roles). It reads only the sections, the span, the declared chord and
// the key, draws no random numbers and names no held-out measure (governance.r6_boundary_transition_heldout).
// See specs/2719-mg-2719-extends-mg-766-boundary-aware-transition-engine. Pure C++20, no Qt.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"

namespace mg::edit {

struct RegenFormPosition {
    std::string section;  // name of the section holding the start bar (label, else type); "" when none
    std::string next;     // name of the section starting at the span end; "" when none
    gen::FormCue cue;     // sectionIndex -1 and sectionCount 0 when no section holds the start bar
    bool onBoundary = false;
    int boundarySection = -1;  // index of the section the span ends (the one the boundary step reads); -1 when none
    std::string reason;   // "shaped" | "not on a section boundary" | "no following section" | "no sections"
};

// Position of [startBar, endBar) among the song's sections (first section in song order whose bars hold a bar).
RegenFormPosition regenFormPosition(const Composition& song, int startBar, int endBar);
// "form: <section> -> <next|none> (<reason>)"
std::string regenFormText(const RegenFormPosition& p);
// The MG-766 step on `notes` (the fresh notes of one track in [a, b)) when p.onBoundary; otherwise no change.
void shapeRegenBoundary(std::vector<Note>& notes, const RegenFormPosition& p, const gen::Context& ctx, Tick a, Tick b,
                        TrackRole role, int low, int high);

}  // namespace mg::edit
