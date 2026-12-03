# Research Plan Quality Checklist: RP-162

**Purpose**: Requirements-quality unit tests (scientific validity, measurement, reproducibility, privacy/offline, traceability)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well enough; evaluated by the feature agent before /speckit-analyze (project rule).


## Scientific validity

- [x] CHK001 - Are falsifying results required to be stated for every hypothesis-bearing item? [Completeness, Spec §FR-001]
- [x] CHK002 - Are baselines and ablations required wherever a benefit is hypothesised? [Coverage, Spec §FR-001]
- [x] CHK003 - Is reporting of null and contrary outcomes required, with their consequence for the paper? [Completeness]

## Measurement

- [x] CHK004 - Are metrics framed as diagnostics, with listening and participant evidence excluded? [Consistency, Constitution VI]

## Reproducibility

- [x] CHK005 - Are seeds, pinned builds, hashes and manifests required for every run? [Completeness, Gap]

## Privacy/offline

- [x] CHK006 - Are offline default, owner-capped spend and no silent provider fallback stated as binding? [Coverage]

## Traceability

- [x] CHK007 - Does every item trace to paper claims/reasons and to inventory gaps? [Traceability]

## Boundaries

- [x] CHK008 - Is the research boundary (no product edits, no MG IDs, no engineering ledger edits) stated? [Assumption]

## Acceptance

- [x] CHK009 - Are success criteria countable by a validator without judgement? [Measurability, Spec §SC]

## Statistics

- [x] CHK010 - Are alpha, multiplicity handling, interval methods and units defined? [Clarity, Clarifications]

## Freeze

- [x] CHK011 - Is the freeze-before-run rule with deviation logging defined? [Spec §FR-003]

## Exclusions

- [x] CHK012 - Are exclusion rules restricted to pre-declared technical failures that are counted and reported? [Edge Case]
