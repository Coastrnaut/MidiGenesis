# Research: MG-622 Anti-gaming guards

## R1 Band values

- Decision: interval entropy hard floor 0.5; stepwise soft ceiling 0.75; region range hard ceiling 36 semitones and soft alarm above 24; region note-count soft floor 0.5 x before; guard objectives `melody.interval_entropy` 0.5..0.85, `melody.stepwise_ratio` 0.6..0.75, `melody.range_usage` 0.4..0.9.
- Rationale: EP-5 (docs/lab/engineering-plan.md) states stepwise about 0.6-0.75 and entropy at least 0.5; the cookbook's gamed leads had entropy 0.31 and stepwise 0.95 (docs/lab/engine-cookbook.md finding 1); the i22 region had 25 of 55 notes (docs/lab/mcp-trial.md); EP-6 asks leads within two octaves; the pop BRIDGE swept 60 semitones (mcp-trial). Upper entropy 0.85 and range_usage 0.4..0.9 are the metric registry's typical bands (src/analysis/metric_registry.cpp). Register (tessitura) constraints shape melodic motion (S120 von Hippel and Huron, bibliographic record only), which motivates a range limit but does not fix its value; S1108 treats corpus percentiles as descriptive; S032/S033: symbolic metrics have limited perceptual meaning, hence guards, not scores. No source fixes these numbers: they are heuristic until calibrated.
- Alternatives: hard stepwise ceiling (rejected: acceptance says soft alarm; pop's healthy result had stepwise 0.53 and jazz's real fix 0.77); pitch-entropy floor (P9 suggestion; not in EP-5 scope, deferred); note-count hard floor (rejected: tuned to a single example).

## R2 Where to measure

- Decision: region scope for search genes; song scope (metric values) for rank and refine.
- Rationale: the i22 song-wide metrics were in band while one section was degenerate.
- Alternatives: song-only (fails i22); per-section metrics registry (MG-623/EP-20 territory).

## R3 Rejection vs demotion

- Decision: search rejects; rank demotes (stable partition); refine refuses new hard findings only.
- Rationale: stored candidates are what agents keep; rank must still report everything; refine must be able to repair a bad start.

## R4 Gate requirement

- Decision: `require_gate` default false; uses `analysis::hardGate` with default config plus lock reference; reject code = first error diagnostic code.
- Rationale: plan says "optional"; MG-618 owns gate reasons; first code is enough to name the cause and stays compatible.

## R5 Sweep demonstration

- Decision: in-process C++ tool replicating docs/lab/cookbook/sweep.py for the lead role (gen::composeSong with strategyOverride), ranking per genre with "more is better" objectives (motif recurrence, stepwise ratio) through `rankWithGuards`.
- Rationale: offline, deterministic, no CLI process storms (process-start limits); uses the same core function as `evolve.rank`.
