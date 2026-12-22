#pragma once
// MG-2517 (specs/2517-mg-2517-extends-mg-457-candidate-generation-ui): the critique rounds of one loop grouped by the
// fact they cite (metric, slice kind, track, first bar, bar count), each group labelled in words: the fact, its rounds,
// how many were kept and the kept rounds' candidate branches. Pure and Qt-free; reads stored MG-374 records only.
// Contract: specs/2517-mg-2517-extends-mg-457-candidate-generation-ui/contracts/critique-groups.md.
#include <string>
#include <vector>

#include "midigenesis/orchestration/durable_critique.h"

namespace mg::orch {

struct CritiqueFactGroup {
    std::string metric, kind, track;  // track is "" unless kind is "track"
    int bar = 1, bars = 1;
    std::vector<int> rounds;          // round numbers, in round order
    int kept = 0;
    std::vector<std::string> candidates;  // one per kept round: its branch, or "candidate not stored"
    std::string label;
};

// Rounds of one loop grouped by their cited fact, in the order of each group's first round. The same records give the
// same groups; measured values never split a group (the first round's value and typical value are shown as context).
std::vector<CritiqueFactGroup> groupCritiqueRounds(const std::vector<CritiqueRoundRecord>& rounds);

}  // namespace mg::orch
