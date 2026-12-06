# Build Requirements Quality Checklist: Development detector

**Purpose**: Merge-gate review of the requirement quality of MG-680 (R6-016), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate. Out of scope per preamble P2.

## Requirement Completeness

- [ ] CHK001 - Does every occurrence type named in the spec (exact, reharmonised, transposed, augmented, diminished, re_rhythmed, varied, fragmented) have a Given/When/Then scenario? [Completeness, Spec §US1]
- [ ] CHK002 - Are negative scenarios (motif absent, motif too short, no pitched track) written as Given/When/Then with their named outcome? [Completeness, Spec §US1-8, §US1-9]
- [ ] CHK003 - Is the detectable failure "planted developments are not found at all" covered by a scenario that would fail on a detector that finds nothing? [Completeness, Spec §US2-3]
- [ ] CHK004 - Are all report fields required by FR-002 defined with type and meaning in the contract? [Completeness, Spec §FR-002, contracts/development-report.md]
- [ ] CHK005 - Is the handling of inner-voice and refused plantings stated in the requirements? [Completeness, Spec §US2-2, §US2-4]

## Requirement Clarity

- [ ] CHK006 - Is each occurrence type defined by measurable criteria (pitch shift, onset offsets, durations, ratio, added notes, run length)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Are all thresholds quantified with default values and units (notes, ticks, ratio bounds)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "top voice" defined without ambiguity (track choice and per-onset note choice)? [Clarity, Spec §FR-001]
- [ ] CHK009 - Is "found by type" defined operationally (track, start inside window, mapped type)? [Clarity, Spec §US2-1]
- [ ] CHK010 - Is the transform-to-type mapping stated explicitly for every R6-018 transform? [Clarity, Spec §US2-1, contracts]
- [ ] CHK011 - Is the overlap-resolution rule specified as a deterministic order? [Clarity, Spec §FR-005]
- [ ] CHK012 - Is "chord differs" (for reharmonised) defined? [Clarity, Plan §Assumptions]

## Requirement Consistency

- [ ] CHK013 - Do the requirements agree with the Clarifications (thresholds fixed with documented defaults, top voice only, offline)? [Consistency, Spec §Clarifications, §FR-004, §FR-009]
- [ ] CHK014 - Is the type precedence order the same in the spec edge cases, FR-005 and plan assumptions? [Consistency]
- [ ] CHK015 - Do the plan's assumptions and the spec's assumptions agree on scope (motif supplied by caller, no CLI/MCP change)? [Consistency, Spec §Assumptions, Plan §Assumptions]

## Error and Exit-Code Semantics

- [ ] CHK016 - Are the error codes named and their trigger conditions stated, with no new CLI exit code introduced? [Spec §FR-006, Plan §Summary]

## Acceptance Criteria Quality and Traceability

- [ ] CHK017 - Are success criteria measurable (counts, percentages, byte-identity)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK018 - Does every acceptance scenario map to the named test `core.r6_development_detector` and to an evidence file? [Traceability, Spec §FR-008, Plan §Assumptions]
- [ ] CHK019 - Is it stated that error rates are out of scope here and belong to E04? [Scope, Spec §SC-005]
- [ ] CHK020 - Is the oracle's independence from the detector stated (labels from construction, no second generator)? [Traceability, Spec §FR-008, Plan §Constitution Check]

## Constraints

- [ ] CHK021 - Is the Qt-free core constraint stated for the detector? [Constraint, Spec §FR-009]
- [ ] CHK022 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §Clarifications]
- [ ] CHK023 - Are privacy requirements stated (no credentials or paths in reports and evidence)? [Constraint, Plan §Constitution Check]
- [ ] CHK024 - Is determinism (byte-identical reruns) a stated requirement? [Constraint, Spec §FR-007, §SC-004]

## Edge Cases

- [ ] CHK025 - Are edge cases for simultaneous notes, overlap with the source passage and a re-rhythm that is a constant stretch addressed? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
