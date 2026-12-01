# Durability Requirements Quality Checklist: MG-359 Session lifecycle

**Purpose**: A reviewer-owned check of the quality of the session persistence and recovery requirements. It reviews the requirements, not the implementation.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer has judged that the requirement meets the quality criterion. It does not mean that the implementation is done.

## Persistence Completeness

- [ ] CHK001 - Is every persisted field listed (config, mode, branch target, stage, status, brief, queue order, states, dependencies, history)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the mapping of each field onto an existing workspace record documented, so that no data needs a new table? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the size bounds for the brief, config and scope stated? [Completeness, Spec §Edge Cases, Key Entities]

## Atomicity and Stale Updates

- [ ] CHK004 - Is it explicit that a task move, its coarse status and its history event are written in one atomic write? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is the stale-move rule defined (expected from-state and transition count) together with its error? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the behavior after a failed write specified, so that nothing partial is visible? [Coverage, Spec §User Story 3]

## Restart Recovery Honesty

- [ ] CHK007 - Is the dispatch-intent signal defined precisely enough to choose between interrupted and uncertain? [Clarity, Spec §FR-007, §FR-009]
- [ ] CHK008 - Is recovery required to be idempotent, recorded and separate from loading? [Consistency, Spec §FR-009, §Clarifications]
- [ ] CHK009 - Is the session status after recovery (interrupted) defined, along with who may leave that status? [Completeness, Spec §FR-005]
- [ ] CHK010 - Is corrupt or inconsistent history reported rather than repaired? [Edge Case, Spec §Edge Cases, §FR-008]

## No Network on Reopen

- [ ] CHK011 - Is it a requirement, and not just a design note, that loading and recovery never start, queue or send work? [Coverage, Spec §FR-010]
- [ ] CHK012 - Is the "0 provider calls" outcome measurable in the success criteria? [Measurability, Spec §SC-001]

## Actor Rules

- [ ] CHK013 - Are the actors for pause, resume, cancel, complete, mode and stage changes specified without overlap or gaps? [Consistency, Spec §FR-004..006]
- [ ] CHK014 - Is the main-branch target restriction consistent with the section 6 mode semantics? [Consistency, Spec §Edge Cases]
- [ ] CHK015 - Are task moves while a session is paused, interrupted, cancelled or completed specified? [Coverage, Spec §User Story 3, data-model rules]

## Parity and Privacy

- [ ] CHK016 - Is identical behavior required for the in-memory store and the file-backed store, including after close and reopen? [Non-Functional, Spec §FR-011, §SC-004]
- [ ] CHK017 - Do the requirements exclude credentials, account e-mail and personal paths from the persisted session data? [Non-Functional, Gap]

## Notes

- Every item is left unchecked for the lead reviewer.
