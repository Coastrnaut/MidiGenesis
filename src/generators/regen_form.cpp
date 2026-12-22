// MG-2719: the place of a regenerated span in the song's form (see regen_form.h).
#include "midigenesis/generators/regen_form.h"

#include "midigenesis/generators/transition_generation.h"

namespace mg::edit {
namespace {

std::string nameOf(const Section& s) { return s.label.empty() ? s.type : s.label; }

// Index (in song order) of the first section whose bars hold `bar`; -1 when none.
int sectionHolding(const std::vector<Section>& sections, int bar) {
    for (std::size_t i = 0; i < sections.size(); ++i)
        if (sections[i].bars > 0 && bar >= sections[i].startBar && bar < sections[i].startBar + sections[i].bars) return static_cast<int>(i);
    return -1;
}

}  // namespace

RegenFormPosition regenFormPosition(const Composition& song, int startBar, int endBar) {
    RegenFormPosition p;
    const auto& sections = song.sections;
    const int at = sectionHolding(sections, startBar);
    if (at < 0) {
        p.reason = "no sections";
        return p;
    }
    p.section = nameOf(sections[static_cast<std::size_t>(at)]);
    p.cue.sectionIndex = at;
    p.cue.sectionCount = static_cast<int>(sections.size());
    p.cue.tension = sections[static_cast<std::size_t>(at)].tension;
    const int last = sectionHolding(sections, endBar - 1);  // the section the span ends in
    const bool endsSection = last >= 0 && sections[static_cast<std::size_t>(last)].startBar + sections[static_cast<std::size_t>(last)].bars == endBar;
    const int following = sectionHolding(sections, endBar);
    if (following >= 0 && sections[static_cast<std::size_t>(following)].startBar == endBar) p.next = nameOf(sections[static_cast<std::size_t>(following)]);
    if (!endsSection) {
        p.reason = "not on a section boundary";
        return p;
    }
    if (p.next.empty()) {
        p.reason = "no following section";
        return p;
    }
    // The MG-766 step shapes only when a section follows the one it reads (sectionIndex + 1 < sectionCount).
    p.boundarySection = last;
    p.onBoundary = true;
    p.reason = "shaped";
    return p;
}

std::string regenFormText(const RegenFormPosition& p) {
    return "form: " + (p.section.empty() ? std::string("none") : p.section) + " -> " + (p.next.empty() ? std::string("none") : p.next) + " (" +
           p.reason + ")";
}

void shapeRegenBoundary(std::vector<Note>& notes, const RegenFormPosition& p, const gen::Context& ctx, Tick a, Tick b,
                        TrackRole role, int low, int high) {
    if (!p.onBoundary) return;
    gen::FormCue cue = p.cue;
    cue.sectionIndex = p.boundarySection;
    cue.cadences.clear();
    gen::tr::applyBoundaryTransition(notes, cue, ctx, a, b, role, low, high);
}

}  // namespace mg::edit
