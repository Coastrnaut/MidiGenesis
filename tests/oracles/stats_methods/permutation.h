// Permutation and power methods of mg_oracle_stats_methods (MG-1083k): the exact paired sign-flip permutation test and
// the exact power of the exact McNemar test. Standard C++20 only; written from the cited sources (PROTOCOL.md), sharing
// no code with the product or stats.py.
#pragma once

#include "out.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sm {

// Fisher 1935 §21; Good 2005 ch. 3: all 2^m sign vectors of the m non-zero differences; two-sided p = share of vectors
// whose signed sum S* has |S*| >= |S_obs| - 1e-9 sum |d| (floating sums equal in exact arithmetic count as ties).
// Fields p_two_sided, n (all differences), nonzero (m), mean (of all differences). The caller refuses an empty list
// and more than 20 non-zero differences.
Result permutationTestExact(const std::vector<double>& diffs);

// Miettinen 1968; Agresti 2013 §11.1: power of the exact McNemar test over n pairs, each discordant towards b with
// probability pB and towards c with pC: the sum of the trinomial probabilities of the (B, C) whose exact McNemar p for
// the alternative is <= alpha. Fields power and n. The caller checks n in 1..200 and the probabilities.
Result powerMcnemar(std::int64_t n, double pB, double pC, double alpha, const std::string& alternative);

}  // namespace sm
