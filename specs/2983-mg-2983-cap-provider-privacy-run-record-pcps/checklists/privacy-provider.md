# Privacy and Provider Requirements Checklist: MG-2983 provider run record

**Purpose**: Unit tests for the requirements of the provider run record (effective route, no substitution, fallback
announced, repair turn completeness, separate outcome counts, planted faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are all route settings shown per role named (route, source, kind, origin, model, label)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the set and order of roles that get a row defined? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the three fields every repair turn must carry named? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the four outcome counts named and their deciding rule stated? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "effective route" defined by the same precedence the dispatcher uses (task, role, default; offline-only forced offline)? [Clarity, Spec §FR-001, US1]
- [x] CHK006 - Is the announcement line wording given exactly? [Clarity, Spec §US1/AC5]
- [x] CHK007 - Is "path" defined, including the value for the whole answer (`/`)? [Clarity, Spec §US2]
- [x] CHK008 - Is the source of the task id for task overrides stated (passed by the caller, never guessed)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Are the repair turn definitions in FR-004, Key Entities and the clarification consistent (attempt 2 or more carries the previous rejection)? [Consistency]
- [x] CHK010 - Is the fallback code rule (`fallback` when none recorded) consistent with the MG-2826 summary wording? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK011 - Are success criteria countable (100% rows, each count exactly 1, 2 of 2 planted, 0 calls)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK012 - Is one planted record named for each test? [Acceptance Criteria, Spec §FR-007]

## Privacy, Provider and No-Substitution Rules

- [x] CHK013 - Does the spec forbid showing another profile when the routed one is missing? [Coverage, Spec §FR-002]
- [x] CHK014 - Does the spec state that the record carries no key, token or credential, and clips messages? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Does the spec state that the existing plan request and repair prompt are unchanged? [Scope, Spec §FR-006]
- [x] CHK016 - Is the handling of roles outside the run order stated? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is it stated that the fixtures are synthetic and not evidence? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
