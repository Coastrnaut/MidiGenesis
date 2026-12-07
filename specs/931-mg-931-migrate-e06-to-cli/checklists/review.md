# Requirements Review Checklist: E06 migration (MG-931)

**Purpose**: Unit tests for the requirements of the E06 equivalence migration (frozen computation, adaptive step
mode and step files, recorded inputs, S/P-only inputs, failure paths, constants, old test, pinned behaviours,
condition 9)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all old run files (cases.json copy, cases-result.json, result.json) named as byte-identical outputs? [Completeness, Spec §User Story 1]
- [x] CHK002 - Are every per-pair decision the old Python computed from song data (plan, MCP score, row) assigned to the C++ steps? [Completeness, Spec §FR-003..FR-005]
- [x] CHK003 - Are all summary quantities of the old `summarize`/`analyze` listed, including the lock-leak note and the 50-case cap? [Completeness, Spec §FR-008]
- [x] CHK004 - Are the R6-127 methods of the E06 row (exact binomial, Wilson) placed in a requirement? [Completeness, Spec §FR-008]
- [x] CHK005 - Is the registered constant list for describe complete? [Completeness, Spec §User Story 3, contracts/entry-e06.md]

## Requirement Clarity

- [x] CHK006 - Is the step-file rule (copy, sha256, producer, refusal reasons) defined unambiguously? [Clarity, Spec §Clarifications, FR-007]
- [x] CHK007 - Is "same studio calls" for E06 defined by the list of old calls per pair and the declared new calls? [Clarity, Spec §FR-006]
- [x] CHK008 - Are the oracle revision and the not_run case defined? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the dry-run bound quantified and its mechanism restricted (no edit of SIZES or cases.json)? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK010 - Is the input-class rule (S and P only) consistent across user stories, FRs and assumptions (no R6-004 songs as run inputs)? [Consistency, Spec §FR-011, Assumptions]
- [x] CHK011 - Is the MCP-host-absent behaviour consistent with the no-silent-fallback rule (no switch to CLI)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 - Are success criteria countable (0 different fields, 3/3 failure paths, 7/7 old planted cases, 5/5 refusals, 2/2 override cases)? [Measurability, Spec §SC-002..SC-004]
- [x] CHK013 - Does each pinned behaviour of the E06 row (geometry, both principals, refusal classes) map to a test requirement? [Acceptance Criteria, Spec §FR-010, SC-005]
- [x] CHK014 - Are the CTest names stated? [Acceptance Criteria, Spec §FR-015]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are exception flows (no binaries, tampered case set, missing command, crash/timeout per step, every not_observed reason, no adjacent pair, MDE unreachable) specified with the old record text? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are the planted extra and reordered call cases covered? [Coverage, Spec §FR-006, SC-003]
- [x] CHK017 - Is the overlapping/lock-leak scenario covered? [Coverage, Spec §FR-008]

## Non-Functional, Privacy and No-Peek

- [x] CHK018 - Are forbidden inputs and the S-estimate reporting ban stated? [Coverage, Spec §FR-011]
- [x] CHK019 - Is a time or size bound given for equivalence runs? [Non-Functional, Spec §FR-011, Plan §Technical Context]

## Constants, Overrides and Old Test (B1, B2)

- [x] CHK020 - Are override visibility, registered-mode refusal and result-check rejection specified with planted cases? [Completeness, Spec §FR-009]
- [x] CHK021 - Is the old test change limited to the load path? [Clarity, Spec §FR-010]

## Dependencies and Assumptions

- [x] CHK022 - Are predecessors (MG-909, MG-907, MG-922, MG-900, MG-930 entry command) and the implement-after-main rule documented? [Dependency, Spec §Assumptions]
- [x] CHK023 - Is condition 9 specified for studio and MCP outputs? [Completeness, Spec §FR-013]
- [x] CHK024 - Is the frozen-text rule stated? [Completeness, Spec §FR-014]

## Notes

- Evaluated 2026-12-07 against spec.md, plan.md, research.md and contracts/: 24/24 met, no spec change needed.
