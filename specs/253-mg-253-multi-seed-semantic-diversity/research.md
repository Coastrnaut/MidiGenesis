# Research: MG-253 Multi-seed semantic diversity

Sources (already in `docs/research/sources.json`, feature map MG-253): S032 Yang & Lerch 2020 (intra-set and
inter-set distance distributions for evaluating generative music systems) and S063 Sturm et al. 2019 (report
diversity as measurement, never as quality). The order-aware unit design follows the project's MG-270
invariant fingerprint (interval/rhythm units). No new source is added; no listening or perceptual claim is made.

## Decisions

- **Descriptor** — Decision: Jaccard distance over shingles of 3 consecutive onset events whose token combines
  sounding pitch-class set (relative to tonic), metric position, micro-timing, accent, duration, IOI and top-line
  interval. Rationale: order-aware, captures harmony, rhythm and expressive timing; cheap (sorted 64-bit sets).
  Alternatives: MG-270 `invariantFingerprint` alone (transposition-invariant skyline units; rejected: ignores
  drums, chords and pedals, and works on Compositions); histogram distances (rejected: order-blind).
- **Intra-set (seeds) and inter-set (strategies)** — Decision after S032: intra-set = pairwise distances over 8
  seeds; inter-set = symmetric mean nearest-neighbour distance over the two seed sets.
- **Thresholds** — merge 0.10, open needs >= 4 classes and mean >= 0.25, near-duplicate < 0.20. Measured spike:
  seed distances bimodal; 63 strategies fully seed-independent; 6 with 2-3 classes; closest pair 0.281.
- **Seed policy in metadata** — Decision: enum + reason on `StrategyInfo`, declared post-registration from one
  table. Alternatives: per-file edits in 30 registration files (rejected: wide churn); a side table only in the tool
  (rejected: caller requires metadata).
- **Instability** — invalid output / non-determinism / exception in any context fails unless disabled with reason.
