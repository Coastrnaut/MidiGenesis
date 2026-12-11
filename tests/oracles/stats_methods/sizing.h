// Sizing half-widths and the known-groups estimate of mg_oracle_stats_methods (MG-1083k). Standard C++20 only; written
// from the cited sources (PROTOCOL.md), sharing no code with the product or stats.py.
#pragma once

#include "out.h"

#include <vector>

namespace sm {

// Wilson 1927: half the width of the score interval at the planned proportion p and n:
// z sqrt(p (1 - p) n + z^2 / 4) / (n + z^2). Field value.
Result wilsonHalfwidth(double n, double p, double z);

// Newcombe 1998 method 10 (unpaired) at planned proportions: Wilson limits of each arm at p_i, n_i;
// half of U - L, L = d - sqrt((p1 - l1)^2 + (u2 - p2)^2), U = d + sqrt((u1 - p1)^2 + (p2 - l2)^2). Field value.
Result newcombeHalfwidth(double n1, double p1, double n2, double p2, double z);

// Fisher 1921 z transform with the Bonett and Wright 2000 standard error sqrt((1 + rho^2 / 2) / (n - 3)): half of
// tanh(atanh(rho) + z se) - tanh(atanh(rho) - z se). Null with a reason at n <= 3 or |rho| = 1. Field value.
Result spearmanHalfwidth(double n, double rho, double z);

// Known groups (Bamber 1975; Cliff 1993): every song's high and low values pooled (a song with one empty side still
// contributes its other side); AUC and Cliff's delta of the pooled groups. Fields auc, cliffs_delta, n_units, n_high,
// n_low; null estimates with a reason when a pooled group is empty.
Result knownGroupsEstimate(const std::vector<std::vector<double>>& high, const std::vector<std::vector<double>>& low);

}  // namespace sm
