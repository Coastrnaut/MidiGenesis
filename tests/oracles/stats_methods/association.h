// Association methods of mg_oracle_stats_methods (MG-1083j): Spearman rank correlation, Mann-Whitney AUC, Cliff's
// delta, the cluster-mean one-sample t test and Cohen's kappa. Standard C++20 only; written from the cited sources
// (PROTOCOL.md), sharing no code with the product or stats.py.
#pragma once

#include "out.h"

#include <string>
#include <vector>

namespace sm {

// Spearman 1904: Pearson correlation of the mid-ranks of x and of y (ties share their average rank). rho null with a
// reason when a side is constant. The caller refuses unequal lengths and fewer than 2 pairs.
Result spearman(const std::vector<double>& x, const std::vector<double>& y);

// Mann and Whitney 1947; Bamber 1975: AUC = (#{h > l} + #{h = l} / 2) / (n_h n_l) over all (high, low) pairs.
// Null with a reason when a group is empty.
Result mannWhitneyAuc(const std::vector<double>& high, const std::vector<double>& low);

// Cliff 1993: delta = (#{h > l} - #{h < l}) / (n_h n_l). Null with a reason when a group is empty.
Result cliffsDelta(const std::vector<double>& high, const std::vector<double>& low);

// One-sample Student t test on the k cluster means against mu (df = k - 1); p values from the Student t tails through
// the regularized incomplete beta (Abramowitz and Stegun 26.7.1 and 26.5.8, continued fraction). t and the p values
// null with a reason when k < 2 or the cluster means do not vary. The caller refuses an empty list or empty cluster.
Result clusterMeanT(const std::vector<std::vector<double>>& clusters, double mu);

// Upper tail P(T > t) of Student's t with df degrees of freedom, t >= 0.
double studentUpper(double t, double df);

// Cohen 1960: kappa = (po - pe) / (1 - pe), po the share of agreements, pe = sum over categories of the product of
// the two raters' marginal shares. kappa null with a reason when pe = 1. The caller refuses unequal or zero lengths.
Result cohenKappa(const std::vector<std::string>& rater1, const std::vector<std::string>& rater2);

}  // namespace sm
