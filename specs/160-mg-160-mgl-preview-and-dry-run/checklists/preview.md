# Preview Requirements Quality Checklist: MG-160 MGL preview and dry run

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Is every field of the resource estimate defined, with exact vs bounded values distinguished? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all kinds of planned change enumerated with their fields? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the dry-run verdict's relationship to the real apply stated, including what it cannot predict? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is the generated-note upper bound defined numerically and labelled as a heuristic? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "bounded compile time" quantified (plan size, time budget, build type)? [Clarity, Spec §SC-005]
- [x] CHK006 - Is it explicit which diagnostics codes previews reuse from the compiler? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Are preview lock rules consistent with the MG-157 recompile lock rules? [Consistency, Spec §FR-003]
- [x] CHK008 - Are dry-run rules consistent with MG-159 transaction rules (same codes, same op paths)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Can "no generation" be demonstrated objectively for both preview kinds? [Measurability, Spec §SC-001]
- [x] CHK010 - Can "no mutation" be demonstrated objectively (which serialization is compared)? [Measurability, Spec §SC-002]
- [x] CHK011 - Is the upper-bound validity measurable against real compiles? [Measurability, Spec §SC-003]

## Scenario & Edge Case Coverage

- [x] CHK012 - Are plans without sections, tracks, harmony or engines covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are stale, empty and late-failing transactions covered by the dry run? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is behaviour for a base composition with another time map specified? [Edge Case, Spec §Clarifications]

## Non-Functional, Security & Dependencies

- [x] CHK015 - Is the offline/no-I/O constraint stated with no networking path? [Security, Spec §FR-007]
- [x] CHK016 - Is determinism of reports (no clock values) stated? [Clarity, Spec §Clarifications]
- [x] CHK017 - Are dependencies on MG-157 and MG-159 documented? [Dependency, Spec §Assumptions]

## Evidence & Regression

- [x] CHK018 - Is preservation of historical fixtures, MG-159 behaviour and gates required? [Regression, Spec §FR-007]
- [x] CHK019 - Is the evidence to store per build configuration specified? [Traceability, Spec §SC-006]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
