# Adherence Requirements Checklist: Brief key scored against the key heard in the notes (MG-2040)

**Purpose**: Unit tests for the requirements of the brief key item (verdict, wording, edge cases, boundaries, tests)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it is not implementation progress.

## Requirement Completeness

- [x] CHK001 Is the single rule that decides the key verdict named, with the status that counts as satisfied? [Completeness, Spec §FR-001]
- [x] CHK002 Are the not-estimable reasons (no pitched note, flat distribution) and their outcome specified? [Completeness, Spec §FR-004]
- [x] CHK003 Are the ambiguous outcomes (tie, third-poor) and their outcome specified? [Completeness, Spec §FR-005]
- [x] CHK004 Are all surfaces that show the key item listed? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 Is the order and wording of the actual text (estimated first, declared marked unused) defined precisely enough to test? [Clarity, Spec §FR-003, contracts/key-item.md]
- [x] CHK006 Is "the key estimated from the notes" defined by reference to an existing shared rule rather than a new one? [Clarity, Spec §Assumptions]
- [x] CHK007 Is the text for a song that declares no key defined? [Clarity, contracts/key-item.md]

## Requirement Consistency

- [x] CHK008 Is the brief key rule consistent with the per-field adherence instrument's notes-only rule? [Consistency, research.md R1]
- [x] CHK009 Do the clarification on ties and FR-005 agree (a requested key among tied keys is not met)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Does each user story have Given/When/Then scenarios with a single observable outcome? [Measurability, Spec §User Stories]
- [x] CHK011 Is the planted failure case (declared key equals the request, notes elsewhere) stated as a success criterion with its test name? [Acceptance Criteria, Spec §SC-001]

## Scope and Boundaries

- [x] CHK012 Are the files and records that must not change (key estimator, instrument, CHART, registry, E-records, section keys) listed? [Boundary, Spec §FR-008]
- [x] CHK013 Is the treatment of stored reports (no migration) stated? [Gap, Spec §Clarifications]
- [x] CHK014 Are existing test expectations that encode the old verdict acknowledged as changing? [Dependency, Spec §SC-004]
