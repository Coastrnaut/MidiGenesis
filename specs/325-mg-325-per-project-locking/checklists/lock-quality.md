# Project Lock Requirements Quality Checklist: MG-325 Per-project locking

**Purpose**: Reviewer-owned unit tests for the per-project lock requirements (ownership, read-only second opener,
explicit handoff, stale diagnosis, privacy, two-process evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked;
`/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [x] CHK001 - Is it specified what decides ownership (the operating-system lock) versus what only informs (the description)? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 - Are the holder details reported to a second opener enumerated? [Completeness, Spec §FR-002]
- [x] CHK003 - Are clean release and crashed-session outcomes both specified? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 - Is the explicit handoff specified for both the free and the still-held case? [Completeness, Spec §FR-006, §US2]

## Requirement Clarity

- [x] CHK005 - Is "stale" defined without relying on process-number liveness? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "never steal a live lock" stated as a testable prohibition? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK007 - Is the read-only behaviour consistent with MG-323's read-only store (no file modification, typed refusal)? [Consistency, Spec §US1]
- [x] CHK008 - Is the single-writer-per-instance rule (MG-324) consistent with one lock per workspace directory? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-003 measurable with two real processes, including a killed holder and a 5-second bound? [Measurability, Spec §SC, §FR-009]

## Scenario Coverage

- [x] CHK010 - Are same-process double opens, unreadable descriptions and missing directories covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the OS release delay after a kill addressed without weakening the no-steal rule? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK012 - Is the privacy rule for the description (no host, user, path) explicit and checkable? [NFR, Spec §FR-008]
- [x] CHK013 - Are network shares explicitly out of scope with the ADR reference? [NFR, Spec §Non-Goals]
- [x] CHK014 - Is UI wording/accessibility for the read-only notice deferred to the studio features? [NFR, Gap]

## Dependencies & Assumptions

- [x] CHK015 - Is the workspace directory layout assumption and its later compatibility ADR documented? [Assumption, Spec §Assumptions]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; compare-and-commit, verified pragmas, single writer, OS lock release and immutable read models cross-checked against the native tests.
