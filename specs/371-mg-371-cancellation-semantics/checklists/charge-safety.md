# Cancellation and Charge-Safety Checklist: MG-371 Cancellation semantics

**Purpose**: Unit tests for the requirements of cancellation propagation, retained work, in-flight uncertainty and no automatic retries.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all recipients of the cancellation signal enumerated (providers, stream consumers, waiting workers)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every request state at cancel time mapped to an outcome (never sent, dispatched, completed)? [Completeness, Spec §FR-005, §FR-006]
- [ ] CHK003 - Are the fields of the durable cancellation record specified? [Completeness, Clarifications]
- [ ] CHK004 - Is "completed work" enumerated (succeeded tasks, candidates, staged versions, checkpoints, decisions)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "promptly" quantified for waits? [Clarity, Spec §FR-003, §SC-002]
- [ ] CHK006 - Is "stop at the next event" defined for streams? [Clarity, Spec §FR-002, §SC-001]
- [ ] CHK007 - Is the difference between person and system cancellation explicit? [Clarity, Spec §FR-006, Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Is the cancelled-stream outcome consistent with MG-341 (response incomplete, retry or abandon offered)? [Consistency, Clarifications]
- [ ] CHK009 - Is the task outcome consistent with MG-359 cancel (non-final tasks cancelled)? [Consistency, Spec §FR-004]
- [ ] CHK010 - Is "no automatic retry" consistent with explicit MG-341 person retries? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the mid-stream and wait criteria measurable with counts and times? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK012 - Is "no request after cancel" measurable as a count? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK013 - Is a late successful response after cancel covered? [Exception Flow, Spec Edge Cases]
- [ ] CHK014 - Is double cancellation covered? [Edge Case, Spec Edge Cases]
- [ ] CHK015 - Is a process stop after cancel (no worker report) covered? [Recovery, Clarifications]

## Non-Functional Requirements

- [ ] CHK016 - Is thread safety of the signal required? [Concurrency, Spec §FR-008]
- [ ] CHK017 - Is the absence of real network transports in tests stated? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
