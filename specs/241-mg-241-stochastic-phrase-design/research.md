# Research: MG-241 Stochastic phrase design

All samplers and fixtures are original and hand-written; no corpus, recording, score or learned model is used. New
sources were located and their bibliographic records verified on 2026-11-30 via the Crossref API (claims limited to
title, venue and standard attribution; no article text read). Added to the register as S106-S109.

## Sources (register; feature map MG-241: S045, S046, S052, S055, S106-S109)

| Id | Source | Used for |
|---|---|---|
| S045 | Pachet and Roy (2011), Markov constraints: steerable generation of Markov sequences (existing) | context: constraint-steered generation of first-order sequences (background for the constrained first-order line, which uses an unweighted successor relation with boolean feasibility) |
| S046 | Papadopoulos, Roy, Pachet (2014), Avoiding plagiarism in Markov sequence generation (existing) | context only: MG-241 has no corpus, so no copying risk arises |
| S052 | Xenakis (1992), Formalized Music (existing, bibliographic) | historical basis of probability-driven composition |
| S055 | Voss and Clarke (1975) (existing) | background on stochastic fluctuation models; not used for a parameter |
| S106 | S. Goldstein (1951), Q. J. Mech. Appl. Math. 4(2):129-156, DOI 10.1093/qjmam/4.2.129 | correlated (persistent) random walk |
| S107 | W. L. Smith (1958), J. R. Stat. Soc. B 20(2):243-284, DOI 10.1111/j.2517-6161.1958.tb00294.x | renewal processes (i.i.d. intervals) |
| S108 | T. L. Booth, R. A. Thompson (1973), IEEE Trans. Computers C-22(5):442-450, DOI 10.1109/T-C.1973.223746 | probabilistic (weighted) grammars |
| S109 | S.-Z. Yu (2010), Artificial Intelligence 174(2):215-243, DOI 10.1016/j.artint.2009.11.011 | explicit state durations (semi-Markov idea) |

## Decisions

1. **Constrained first-order sampling over an unweighted successor relation.** Decision: unweighted successor
   relation, boolean backward reachability, uniform choice among feasible successors. Rationale: guarantees the
   constraints whenever feasible and reports infeasibility with a typed error. Alternative: rejection sampling with
   restarts (unbounded; rejected).
2. **Renewal rhythm** with three original interval distributions on 1-4 half beats, one per seed; legato; chord-tone
   cycle for pitch (so the rhythm is the only stochastic dimension).
3. **Correlated walk** with persistence 3/4 and reflection; single scale steps only, so the property is exact.
4. **Weighted grammar** with a finite language (five S strings, two R strings): membership and exact probabilities are
   checkable; bar restarts at a fixed anchor keep the register bounded (anchor - 3 .. anchor + 4).
5. **Duration-conditioned sampling**: state type (chord tone / non-chord tone) conditions the duration distribution;
   non-chord tones only where a stepwise resolution exists before the span end.
6. **Comparators**: `random_walk_melody`, `markov_order1`, `poisson_onsets`, `brownian_bridge_melody`,
   `chord_tone_weighted`, `is_prime_gap_rhythm`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Constrained first-order line | random conjunct line guaranteed to land on chord tones at downbeats and on the tonic at the end | uniform successor choice; the move set |
| Renewal rhythm | irregular but statistically stable rhythm with no memory between intervals | the three weight vectors |
| Correlated walk | runs of rising or falling steps of random length (persistence) | 3/4 persistence |
| Weighted grammar | bars built from rise-and-fall cells and turns | the five rules and weights; fixed anchor |
| Duration-conditioned line | long chord tones, short stepwise non-chord tones (passing/neighbour-like) | weights 3, 1, 2; 1/3 attempt rate |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation and fixtures, MIT; no code, data or corpus copied; no network access at runtime.
