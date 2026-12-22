# Cap-prefix Requirements Quality Checklist: MG-1350

**Purpose**: Requirements quality of the capped/uncapped prefix check (evidence integrity, refusals, privacy, offline)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the record that defines "what was sent" named, with the fields the comparison uses? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 - Is the cap point defined precisely enough to locate one position in a run? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the full list of refusal codes that count as a cap stated, and what does not count? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Are all exit codes and the report fields specified for pass, fail and refused? [Completeness, Spec §FR-004, §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "equal request" defined without ambiguity (which fields, recorded or recomputed)? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "same cell" defined by named fields, with the cap-only exemptions listed? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is a paused or resumed run defined by observable record contents? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the clarifications, the functional requirements and the key entities name the same input (checkpoint only, no wire log)? [Consistency]
- [x] CHK009 - Are the refusal codes in the acceptance scenarios the same as in FR-005 and the edge cases? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK010 - Is the planted fault of AC-1 (a cap changing prompts before the cap point) an explicit acceptance scenario with an expected code and position? [Acceptance Criteria, Spec §US1]
- [x] CHK011 - Are the success criteria countable (n of n cases) rather than qualitative only? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are a cap at the first request (nothing to compare) and an uncapped run with its own later cap covered? [Coverage, Spec §Edge Cases, §Clarifications]
- [x] CHK013 - Are uncertain (dispatched, unanswered) requests and tool-loop runs addressed? [Coverage, Edge Case]
- [x] CHK014 - Are damaged lines, a missing final line break and checkpoints of other commands covered? [Coverage, Exception Flow]

## Non-Functional (privacy, offline, honesty)

- [x] CHK015 - Does the spec state the report never holds prompts, responses, request ids, key labels or absolute paths? [Privacy, Spec §FR-007]
- [x] CHK016 - Are zero outbound connections, no program start and no credential or environment reads stated for the check and its tests? [Offline, Spec §FR-006, §FR-009]
- [x] CHK017 - Is the sealed holdout refused before any read? [Security, Spec §US2]
- [x] CHK018 - Is the mock label required, and is a mock pair stated to never count as real-model evidence? [Honesty, Spec §Edge Cases, §FR-009]

## Dependencies and Assumptions

- [x] CHK019 - Is the operator-only part (making real paid pairs) stated plainly and kept out of agent scope? [Assumption, Spec §Background]
- [x] CHK020 - Is it stated that the paid-run client and its record format are not changed? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
