# Metric Quality Checklist: MG-269 Audio preview descriptors

**Purpose**: Unit tests for the requirements text of the audio family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer (lead); focus analytic PCM fixtures and timbre/composition separation, plus offline, dependency and regression constraints.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are all seven descriptors specified with formula, units, normalization, unknown rule, overlap and confidence? [Completeness, Spec §FR-001, §FR-002, Data model]
- [x] CHK002 Are the preview render settings (rate, tail, gain, limiter, mute/solo, length bound, instrument set) fully stated? [Completeness, Spec §Assumptions, §Clarifications]
- [x] CHK003 Is the quantization of the render to 16-bit samples specified exactly enough to be reproduced from an exported file? [Completeness, Spec §Clarifications]
- [x] CHK004 Are the error paths (render failure, length bound, zero frames, bad channel count, bad rate, malformed WAV) each mapped to an outcome? [Completeness, Spec §US3, Contract]

## Requirement Clarity

- [x] CHK005 Are window length, silence threshold, transient rise ratio, absolute floor and refractory time quantified? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the spectral centroid definition unambiguous (block length, window type, bin range, frequency mapping, block selection, averaging)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the mono fold-down rule stated, and is it clear which descriptors use every channel sample instead (peak, clipping)? [Clarity, Spec §Edge Cases]
- [x] CHK008 Is "clipping" defined by a sample-value threshold rather than a perceptual notion? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Do normalizations and units agree between the spec Clarifications and the data model? [Consistency, Spec §Clarifications, Data model]
- [x] CHK010 Is the silent-clip rule consistent across descriptors (which stay known, which become unknown) in spec and data model? [Consistency, Spec §US3, Data model]
- [x] CHK011 Are all seven declared neutral descriptors, consistent with the non-goal of loudness, brightness or quality claims? [Consistency, Spec §FR-002, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 Does every analytic PCM fixture have a closed-form expected value and an explicit tolerance? [Measurability, Spec §US1, Research]
- [x] CHK013 Is the half-silence tolerance ("one analysis window") justified by the window definition? [Measurability, Spec §US1]
- [x] CHK014 Is the timbre/composition acceptance measurable (which descriptor must differ, which values must be identical)? [Measurability, Spec §US2, §SC-002]
- [x] CHK015 Is oracle independence defined (recomputation from the same samples, not from C++ intermediate values) with a stated tolerance? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK016 Are mute/solo, release tails, slow-attack instruments (no transient) and naive-oscillator aliasing addressed? [Coverage, Spec §Edge Cases, Research]
- [x] CHK017 Is the case of a clip shorter than one spectral block covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are drums-only and empty compositions covered by unknown or known rules? [Coverage, Spec §US3]

## Non-Functional, Dependencies and Constraints

- [x] CHK019 Is the offline default explicit: no network, no downloads, no third-party audio models or samples, only the project's own renderer? [Constraint, Spec §FR-003]
- [x] CHK020 Is the Qt-free core boundary preserved and is any cross-module include (analysis -> export) justified against the dependency rules? [Dependency, Plan §Constitution Check]
- [x] CHK021 Is a performance bound stated for the preview of the longest reference fixture? [Non-Functional, Plan §Technical Context]
- [x] CHK022 Are lock invariants addressed (read-only analysis; no note, track or section mutation)? [Constraint, Spec §Assumptions]
- [x] CHK023 Is the license/provenance position stated (original renderer, sources used as concepts only, no copied code)? [Provenance, Research]

## Regression and Evidence

- [x] CHK024 Is byte-identity of the 39 baseline values, the round-1 catalog and the composite required and tied to named gates? [Regression, Spec §FR-008]
- [x] CHK025 Is the expected registry count after the feature stated? [Traceability, Spec §SC-003]
- [x] CHK026 Are evidence locations (red phase, Debug/Release/core-only logs with exit codes and test counts) specified? [Evidence, Gap]
- [x] CHK027 Is what a rendered-audio descriptor cannot say documented for users (perception, real instruments, composition)? [Clarity, Spec §FR-006, Research]

## Notes

- Generated autonomously; all items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, research and docs/metrics/round2-families.md; spot checks of the no-legal-determination wording (MG-270), dBFS-not-loudness limits (MG-269), unchanged composition under localization (MG-272) and holdout isolation (no source/test reference to P031-P040; governance.protocol clean); all items confirmed.
