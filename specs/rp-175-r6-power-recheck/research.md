# Research: Round 6 power recheck (RP-175)

## R1 Signed-rank power
- Decision: exact one-sided signed-rank critical value by enumeration of the null distribution (n <= 30), power by
  simulation of normal paired differences with standardised effect d, 20,000 replicates, seed 20261203.
- Rationale: matches the model the registered power sentences assume (d 0.55 at n 24, d 0.8 at n 12).
- Alternatives: asymptotic ARE 0.955 times t power (shown as a cross-check only).

## R2 Binomial and McNemar
- Decision: exact enumeration (no simulation) for one-sample binomial tests and the exact conditional McNemar test
  (sum over the discordant count).
- Rationale: exact and deterministic.

## R3 Cluster t tests (E04, E32, E50, E52)
- Decision: t quantiles from a regularised incomplete beta implementation (bisection); power by simulation of
  normal cluster means; MDE reported in SD units and in rate units at stated between-cluster SDs.
- Alternatives: noncentral t series (not in stdlib).

## R4 AUC (E59)
- Decision: null SE from the Mann-Whitney variance; power by binormal simulation (5,000 replicates).

## R5 Non-inferiority (E63)
- Decision: normal approximation over an SD grid plus a percentile-bootstrap simulation (300 datasets x 500
  resamples, seed 20261203) on prompt-level rates drawn from a lattice of attribute shares.
- Rationale: the entry registers a bootstrap lower bound; the simulation checks the normal figure.

## R6 Holm
- Decision: m_round = 18 (all contrast entries; 17 families, C13-R1 has E43 and E59); worst case alpha/m; a
  step-down simulation (independent primaries, 20,000 replicates) with per-entry pass probabilities documented.

## R7 Effect sources
- Decision: X2 ceiling (all stated attributes met, 24/24), X3 rho values, X4 refusal 80/80, X7 ND fraction 0.68 vs
  null 0.70, X8 P-text key 20/30 then 30/30 after the parser fix and tempo 1/30; where none applies, MDE only.
