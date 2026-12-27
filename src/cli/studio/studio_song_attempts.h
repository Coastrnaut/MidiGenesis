// MG-1406: best-of-N plan attempts of `studio song create --attempts N`. One attempt is the reviewed generation plan made
// at one seed and scored with the MG-086 composite; the rule that picks the kept attempt is here so that it can be
// tested with planted values. Qt-free.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/engine_swap.h"

namespace mg::studio {

struct Attempt {
    std::uint64_t seed = 0;
    bool failed = false;
    std::string reason;  // why it failed; empty when scored
    double score = 0.0;
    double coverage = 0.0;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: of this attempt
};

// The index of the kept attempt: the highest score among the attempts that did not fail; on exactly equal scores the
// lowest seed. -1 when every attempt failed (or the list is empty).
int bestAttempt(const std::vector<Attempt>& attempts);

// The result and flow-record block: requested, kept_seed (null when none), profile, profile_note (only when not
// empty), and list (seed order; outcome kept | scored | failed; score, coverage and engine swaps when scored; reason when failed).
Json attemptsJson(const std::vector<Attempt>& attempts, int kept, const std::string& profile, const std::string& profileNote);

}  // namespace mg::studio
