# Writer Queue Requirements Quality Checklist: MG-324 Single writer queue

**Purpose**: Reviewer-owned unit tests for the single-writer requirements (ordering, thread affinity, transaction
ownership, non-blocking submission, shutdown, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked;
`/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [ ] CHK001 - Are ordering (FIFO, one at a time) and the owning thread both stated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is transaction ownership per job stated, including that jobs never overlap? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are bounded-queue, stop, drain and exception behaviours each given a typed outcome? [Completeness, Spec §FR-004..FR-006]
- [ ] CHK004 - Is the reader-thread rule (own handle, never the writer's) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is "no UI blocking" quantified (submission latency, heartbeat gap)? [Clarity, Spec §SC-002, §Clarifications]
- [ ] CHK006 - Is "valid ordered revisions" defined (gap-free sequences, predecessor links, non-decreasing reader view)? [Clarity, Spec §US1]

## Requirement Consistency

- [ ] CHK007 - Is the no-retry/no-rebase rule consistent with the MG-322 compare-and-commit contract? [Consistency, Spec §FR-011]
- [ ] CHK008 - Is the writer-thread ownership consistent with MG-323 thread affinity (store opened on the thread that uses it)? [Consistency, Spec §FR-001, §FR-010]

## Acceptance Criteria Quality

- [ ] CHK009 - Can SC-001..SC-004 be measured by automated tests on both stores? [Measurability, Spec §SC]
- [ ] CHK010 - Are latency thresholds marked as test bounds rather than performance claims? [Measurability, Spec §Assumptions]

## Scenario Coverage

- [ ] CHK011 - Are start failure, stop with queued jobs and destruction covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is concurrent reading during writes covered on the persistent store? [Coverage, Spec §SC-004]

## Non-Functional Requirements

- [ ] CHK013 - Is the Qt-free core placement stated and verifiable in the core-only build? [NFR, Spec §FR-010]
- [ ] CHK014 - Is durability explicitly left to the store's commit (no in-memory job persistence claim)? [NFR, Gap -> data-model.md]
- [ ] CHK015 - Is UI accessibility out of scope (no UI here)? [NFR, Gap]

## Dependencies & Assumptions

- [ ] CHK016 - Are dependencies on MG-322/MG-323 and the hand-off to MG-326/MG-327 documented? [Dependency, Spec §Non-Goals]
