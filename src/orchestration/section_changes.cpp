// Sections with changes that wait for a decision (MG-1592). See include/midigenesis/orchestration/section_changes.h.
#include "midigenesis/orchestration/section_changes.h"

#include <algorithm>
#include <set>

namespace mg::orch {

std::vector<SectionChanges> sectionsWithChanges(const Composition& score, const std::vector<SessionProposal>& proposals) {
    std::vector<SectionChanges> all;
    for (const auto& s : score.sections) all.push_back({s.label, s.startBar + 1, s.startBar + s.bars, 0});
    SectionChanges whole{"whole song", 1, std::max(1, score.totalBars()), 0};
    for (const auto& p : proposals) {
        if (p.status != ProposalStatus::Staged && p.status != ProposalStatus::Restaged) continue;
        std::set<int> bars(p.footprint.chordBars.begin(), p.footprint.chordBars.end());
        for (const auto& [track, bar] : p.footprint.cells) bars.insert(bar);
        bool placed = false;
        for (auto& s : all) {
            const auto first = bars.lower_bound(s.fromBar);
            if (first == bars.end() || *first > s.toBar) continue;
            ++s.waiting;
            placed = true;
        }
        if (!placed) ++whole.waiting;
    }
    std::vector<SectionChanges> out;
    for (auto& s : all)
        if (s.waiting > 0) out.push_back(std::move(s));
    if (whole.waiting > 0) out.push_back(std::move(whole));
    return out;
}

}  // namespace mg::orch
