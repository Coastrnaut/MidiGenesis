# Conversion Requirements Checklist: MG-981 entry-test conversion (e10, e60, e14, e15, e26)

**Purpose**: Unit tests for the requirements of this conversion: T1-T4, row O10, section 5.5, conditions 5 and 10, the
registration freeze and the rulings that bind these entries (E10 D only, E15 timing-only run-varying fields, E26 planted
only, never registered mode).
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is the subject of each converted file named, including E15's runner poller part and E26's runner run? [Completeness, Spec §FR-002]
- [x] CHK002 Are the old assertion counts per file, with E10's shared-helper checks, and the counting rule stated? [Completeness, Spec §FR-003]
- [x] CHK003 Are the five O10 refusals plus extra and reordered calls required for every entry, including how they apply to E26, which makes no studio call? [Completeness, Spec §FR-006, §US2]
- [x] CHK004 Is condition 5 (required matches and old-raise unit class) stated? [Completeness, Spec §FR-014]
- [x] CHK005 Is condition 10 stated with a planted missing-key case named for at least one entry? [Completeness, Spec §FR-013, §US4-3]
- [x] CHK006 Is the registration freeze stated, naming E60's frozen cases.json and the E15 C22 deviation-log row? [Completeness, Spec §FR-017]
- [x] CHK007 Is the old-file-as-oracle rule stated? [Completeness, Spec §FR-015]
- [x] CHK008 Is a "when implementable" line present, naming M6/M7, HA, HB, HC, MG-922, C22, C30 and the OA runner for E15's poller rows? [Completeness, Spec §When implementable]
- [x] CHK009 Is an estimate stated with a split path if one entry overruns? [Completeness, Spec §Estimate, Research R16]

## Requirement Clarity

- [x] CHK010 Is the OK-line rule (pass expression kept, OK line after every check, FAIL expression, planted failing cases) stated? [Clarity, Spec §FR-010, §FR-011]
- [x] CHK011 Is "E10 D only" applied explicitly to every E10 fixture, resolving the section 2 row's D and I? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK012 Is "run-varying fields timing only" for E15 stated with the fields that compare exactly? [Clarity, Spec §Clarifications, §US4-4]
- [x] CHK013 Is the E26 path without registered mode specified, with a fallback when no test-mode surface exists? [Clarity, Spec §FR-019, §Clarifications]
- [x] CHK014 Is the E60 small case set specified without writing the registered file? [Clarity, Spec §FR-020]

## Requirement Consistency

- [x] CHK015 Are the timeouts and PROCESSORS in FR-010 consistent with tests/r6/experiments.cmake (e10 900, e60 600, e14 300, e15 3600 with PROCESSORS 2, e26 1800)? [Consistency, Spec §FR-010]
- [x] CHK016 Do the baseline site counts (e10 1, e60 7, e14 5, e15 4, e26 14) match the residual baseline? [Consistency, Spec §FR-008]
- [x] CHK017 Is the Qt-dependency rule consistent across E10 (midigenesis and midigenesis_ws), E14/E15/E60 (midigenesis_ws) and E26 (none)? [Consistency, Spec §FR-016, §Edge Cases]
- [x] CHK018 Is the network rule consistent with E15's planted loopback sockets? [Consistency, Spec §FR-018]

## Acceptance Criteria Quality

- [x] CHK019 Are the success criteria measurable (145 mapped sites, planted counts, refusals, zero registered fixtures, zero registered-mode runs, zero frozen bytes changed)? [Measurability, Spec §SC-002..SC-005]
- [x] CHK020 Does SC-001 match the plan of record's ctest regex? [Measurability, Spec §SC-001]

## Scenario Coverage

- [x] CHK021 Does each binding have an acceptance scenario (E10 budget and C13, E60 stale-base, E14 cells/determinism/resend, E15 C16/C22, E26 differing-file list and control)? [Coverage, Spec §US4, §FR-012]
- [x] CHK022 Are E14's existing mock fixtures and E10's raw-table helper checks covered? [Coverage, Spec §Clarifications, §FR-004]

## Edge Case Coverage

- [x] CHK023 Are the slow Windows-only poller part, the stale fixture case and the I-class rule addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 Are runner-module residual sites (the `RX` alias) and their fate when the runner moves to C++ addressed? [Edge Case, Spec §Clarifications, Research R13]

## Non-Functional Requirements

- [x] CHK025 Are no-provider, no product-source change and Qt-free core stated? [Non-Functional, Spec §FR-018]
- [x] CHK026 Is the run-time expectation reported only, never a pass condition? [Non-Functional, Spec §SC-007]

## Dependencies & Assumptions

- [x] CHK027 Are contract assumptions (overrides, test-mode surfaces) documented with the residual fallback? [Assumption, Spec §Assumptions]
- [x] CHK028 Is T1 oracle independence stated, including that E26's bundles built with MG-910 code feed no expected value? [Dependency, Spec §FR-001, §Clarifications]

## Notes

- Evaluated by the feature agent before analyze (CLAUDE.md lesson 2026-12-03).
- Evaluation 2026-12-07 (feature agent, before analyze): 28/28 met after one fix: CHK009 (the spec Estimate now names
  the E15 split path that research R16 already held).
