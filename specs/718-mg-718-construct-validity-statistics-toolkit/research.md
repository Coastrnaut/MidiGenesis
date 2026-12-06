# Research: MG-718

- R1 Known groups (Cronbach and Meehl 1955, doi:10.1037/h0040957): AUC of the Mann-Whitney U and Cliff's delta, both
  rank-based and scale-free. Decision: AUC with ties one half; delta = 2 AUC - 1. Alternative: Cohen's d (rejected:
  assumes interval scale).
- R2 MTMM (Campbell and Fiske 1959, doi:10.1037/h0046016): four criteria. Decision: counts per criterion on signed
  Spearman; criterion 4 as rank agreement of heterotrait patterns. Alternative: CFA-based MTMM (rejected: needs a
  modelling library and many more songs).
- R3 Effective number: participation ratio (sum lambda)^2 / sum lambda^2 of the correlation spectrum (equals 1 for
  rank 1, k for identity). Kaiser count and threshold clustering as secondary views.
- R4 Eigenvalues: cyclic Jacobi rotations for symmetric matrices (Golub and Van Loan, Matrix Computations, 4th ed.,
  sect. 8.5), converged when the off-diagonal norm is below 1e-14 of the Frobenius norm.
