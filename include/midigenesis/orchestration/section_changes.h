#pragma once
// Which sections of a song have changes that wait for the person's decision (MG-1592). Contract:
// specs/1592-mg-1592-role-orchestration-musician-interact/contracts/paused-work.md. Read only: nothing is sent, resumed
// or decided here. Part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/coordinator.h"

namespace mg::orch {

struct SectionChanges {
    std::string label;           // section label, or "whole song"
    int fromBar = 1, toBar = 1;  // 1-based, inclusive
    std::size_t waiting = 0;     // staged proposals that touch the section
};

// Sections with at least one staged proposal, in song order. A proposal that touches several sections counts in each; one
// without bars (a plan or a whole track) counts as "whole song", which comes last.
std::vector<SectionChanges> sectionsWithChanges(const Composition& score, const std::vector<SessionProposal>& proposals);

}  // namespace mg::orch
