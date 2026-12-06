# Research: Counterfactual planted-fault critique harness (MG-748)

## R1 Intervention test of a critique
- Decision: plant a labelled fault, expect a located mention; remove it (the original song), expect the mention to stop.
- Rationale: Atanasova et al. 2023 (doi:10.18653/v1/2023.acl-short.25) test explanations by counterfactual edits;
  Lanham et al. 2023 (arXiv:2307.13702) and Turpin et al. 2023 (arXiv:2305.04388) show stated reasons can be
  unfaithful, so the check is behavioural. The construct here is narrower: support and sensitivity of located findings,
  not model internals and not musical judgement.
- Alternatives: text-only mention matching (rejected: no locator, cannot separate a lucky guess from a location).

## R2 Fault planting
- Decision: a new file beside the frozen MG-681 suite, same conventions (top voice and bass track choice, labels from
  construction, sha256 of input and output, RandomStream substreams, integer arithmetic).
- Rationale: MG-681 classes are frozen with a committed answer key; adding classes there would bump its version.
- Alternatives: extending `plantFault` (rejected: changes a frozen suite).

## R3 Baseline
- Decision: exact expected mention probability under uniform random start bars (widths and tracks kept).
- Rationale: equals the limit of the E47 permutation baseline; deterministic; no seed dependence.
- Alternatives: 1,000 permutations (rejected for noise; recorded as a reversible lead decision for MG-803).

## R4 Guard-fact arm
- Decision: `specialistGuardFacts` on per-section copies of each pitched track, frozen bands from the MG-625 brief rules
  (stepwise share about 0.3 too jumpy, about 0.9 dull; strong-beat chord tones below one half; register overlap above
  one half).
- Rationale: the critic measures deviation from the song's own median, guard facts check absolute brief bands; the two
  arms separate the two detector designs (clarification Q3).

## R5 Mapping freeze
- Decision: embed the table bytes and a sha256 constant; refuse a differing table before running.
- Rationale: makes "the mapping changed after data were seen" detectable (spec failure mode).
