#pragma once
// MG-3050: what no longer fits after the song around it changed. checkProposal says what `studio proposals accept --merge-stale` would do
// with a waiting proposal, by the same rules, and stores nothing. staleParts names the parts of a prepared merge that would sound over
// other chords, another key or another metre than in the version their notes come from; it is a warning and blocks nothing.
// Contract: specs/3050-mg-3050-cap-workspace-locks-proposal-staleness-check-eng/contracts/stale-parts.md. Qt-free.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct ProposalCheck {
    std::string state;   // current | fits | stale | conflict | locked | unknown
    std::string code;    // the refusal of the acceptance; empty for current and fits
    std::string detail;  // what changed, or what cannot be read
    std::string proposalBase, head;
    bool admitted() const { return state == "current" || state == "fits"; }
};
ProposalCheck checkProposal(WorkspaceService& service, std::string_view candidate, std::string_view candidateHash);

struct StalePart {
    StableId track = 0;  // number in the merged song
    std::string trackName;
    std::string from;                // song | draft: where its notes come from
    std::vector<std::string> kinds;  // chords, key, metre
    std::vector<int> bars;           // 1-based, ascending
    bool operator==(const StalePart&) const = default;
};
std::vector<StalePart> staleParts(const StagedMerge& merge);
// MG-4737: only the draft's parts, and only for what the song changed since the common version.
std::vector<StalePart> stalePartsSinceDraft(const StagedMerge& merge);
Json stalePartsJson(const std::vector<StalePart>& parts);
// "Bass, bars 5-6 (chords); Lead, bar 9 (key)"; empty for none.
std::string describeStaleParts(const std::vector<StalePart>& parts);

}  // namespace mg::ws
