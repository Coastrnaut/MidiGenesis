# Protocol Requirements Quality Checklist: MG-145 Experimental protocol

**Purpose**: Validate that the experimental-protocol requirements are complete, precise and honest before implementation
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete.

## Preregistration Completeness

- [x] CHK001 Are all required preregistration parts (hypotheses, primary/secondary outcomes, arms, blinding, sample sizes, analysis plan) enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 Is the versioning rule (immutable frozen versions, predecessor plus rationale for changes) stated unambiguously? [Clarity, Spec §FR-002, §US1]
- [x] CHK003 Is the mechanism for detecting a changed frozen version defined, including line-ending normalisation? [Clarity, Spec §Clarifications]
- [x] CHK004 Is it recorded who freezes version 1, and that this is not an owner approval? [Assumption, Spec §Clarifications]
- [x] CHK005 Are ablation arms required to declare exactly what they change against a reference arm? [Clarity, Spec §Edge Cases]

## Holdout Sealing

- [x] CHK006 Are prompt-set disjointness rules defined by both identifier and normalised text? [Clarity, Spec §US2]
- [x] CHK007 Is "references a holdout prompt" defined precisely (paths scanned, identifier as whole word, normalised text, exclusions)? [Clarity, Spec §Clarifications]
- [x] CHK008 Are minimum prompt count and holdout fraction quantified? [Measurability, Spec §SC-002]
- [x] CHK009 Is the limitation of sealing in a public repository documented? [Assumption, Spec §Assumptions]
- [x] CHK010 Are originality constraints on prompts (no lyrics, artist or song names) stated? [Completeness, Spec §US2]

## Statistical Plan Precision

- [x] CHK011 Are test, alpha, multiple-comparison correction and minimum sample size required to be stated? [Completeness, Spec §US1]
- [x] CHK012 Is the sample-size default labelled as a planning default rather than a power analysis, with the owner of the justification named? [Assumption, Research R4]
- [x] CHK013 Must every outcome resolve to a registered metric or a defined rating scale? [Measurability, Spec §FR-007, §SC-003]

## Human Evidence Honesty

- [x] CHK014 Is the human-evidence record required to start pending with zero results and to refuse machine-authored entries? [Completeness, Spec §FR-006]
- [x] CHK015 Is it explicit that running studies is owner work in later features and that no document may claim listening results now? [Scope, Spec §Assumptions, §SC-004]
- [x] CHK016 Is the blinding procedure required to cover anonymisation and ordering? [Completeness, Spec §FR-008]

## Reproducibility

- [x] CHK017 Are all reproducibility-manifest fields enumerated, including the preregistration version it must cite? [Completeness, Spec §FR-005, §US3]
- [x] CHK018 Is the full set of seeded defects for acceptance countable (7 of 7)? [Measurability, Spec §SC-001]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
