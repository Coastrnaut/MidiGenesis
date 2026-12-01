# Durability Requirements Quality Checklist: MG-359 Session lifecycle

**Purpose**: A reviewer-owned check of the quality of the session persistence and recovery requirements. It reviews the requirements, not the implementation.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer has judged that the requirement meets the quality criterion. It does not mean that the implementation is done.

## Persistence Completeness

- [x] CHK001 - Is every persisted field listed (config, mode, branch target, stage, status, brief, queue order, states, dependencies, history)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the mapping of each field onto an existing workspace record documented, so that no data needs a new table? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the size bounds for the brief, config and scope stated? [Completeness, Spec §Edge Cases, Key Entities]

## Atomicity and Stale Updates

- [x] CHK004 - Is it explicit that a task move, its coarse status and its history event are written in one atomic write? [Clarity, Spec §FR-003]
- [x] CHK005 - Is the stale-move rule defined (expected from-state and transition count) together with its error? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the behavior after a failed write specified, so that nothing partial is visible? [Coverage, Spec §User Story 3]

## Restart Recovery Honesty

- [x] CHK007 - Is the dispatch-intent signal defined precisely enough to choose between interrupted and uncertain? [Clarity, Spec §FR-007, §FR-009]
- [x] CHK008 - Is recovery required to be idempotent, recorded and separate from loading? [Consistency, Spec §FR-009, §Clarifications]
- [x] CHK009 - Is the session status after recovery (interrupted) defined, along with who may leave that status? [Completeness, Spec §FR-005]
- [x] CHK010 - Is corrupt or inconsistent history reported rather than repaired? [Edge Case, Spec §Edge Cases, §FR-008]

## No Network on Reopen

- [x] CHK011 - Is it a requirement, and not just a design note, that loading and recovery never start, queue or send work? [Coverage, Spec §FR-010]
- [x] CHK012 - Is the "0 provider calls" outcome measurable in the success criteria? [Measurability, Spec §SC-001]

## Actor Rules

- [x] CHK013 - Are the actors for pause, resume, cancel, complete, mode and stage changes specified without overlap or gaps? [Consistency, Spec §FR-004..006]
- [x] CHK014 - Is the main-branch target restriction consistent with the section 6 mode semantics? [Consistency, Spec §Edge Cases]
- [x] CHK015 - Are task moves while a session is paused, interrupted, cancelled or completed specified? [Coverage, Spec §User Story 3, data-model rules]

## Parity and Privacy

- [x] CHK016 - Is identical behavior required for the in-memory store and the file-backed store, including after close and reopen? [Non-Functional, Spec §FR-011, §SC-004]
- [x] CHK017 - Do the requirements exclude credentials, account e-mail and personal paths from the persisted session data? [Non-Functional, Gap]

## Notes

- Every item is left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; durability/orchestration rules cross-checked against the fault-injection, crash and lifecycle tests and the lead-assigned integration (unified store, budget link, move-only permit).
