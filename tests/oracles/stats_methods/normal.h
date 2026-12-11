// Standard normal distribution of mg_oracle_stats_methods (MG-1048). Phi through the complementary error function
// (Abramowitz and Stegun 26.2.2 with 7.1.2: Phi(x) = erfc(-x / sqrt 2) / 2); Phi^-1 by bisection on Phi, so no long
// rational-approximation coefficients are needed (research R7).
#pragma once

namespace sm {

double phi(double x);
// Inverse of phi on (0, 1): bisection on [-40, 40] until the bracket stops shrinking, its width is at most 1e-15
// relative, or 200 halvings; returns the bracket midpoint.
double phiInv(double p);

}  // namespace sm
