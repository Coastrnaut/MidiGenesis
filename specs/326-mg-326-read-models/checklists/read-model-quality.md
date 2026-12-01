# Read Model Requirements Quality Checklist: MG-326 Read models

**Purpose**: Reviewer-owned unit tests for the read-model requirements (immutability, publish after commit, stale
render discard, forward-only publication, concurrency, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked;
`/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [x] CHK001 - Are all fields a reader needs enumerated so readers never query storage again? [Completeness, Spec §FR-001, §US3]
- [x] CHK002 - Is publication-after-commit stated for every mutating path that publishes (commit, restore, branch creation)? [Completeness, Spec §FR-004]
- [x] CHK003 - Are subscriber notification timing and isolation specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "immutable" defined observably (byte-identical serialization, hash still verifies)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "stale render" defined by token comparison, including equal-content newer versions? [Clarity, Spec §FR-005, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is forward-only publication consistent with the global sequence of MG-322? [Consistency, Spec §FR-003]
- [x] CHK007 - Is the publisher's thread model consistent with the writer-queue rules of MG-324 (writer thread publishes, no callbacks into callers)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-003 measurable by automated tests, including a concurrent load/publish run? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK009 - Are out-of-order publication, unpublished branches and throwing subscribers covered? [Coverage, Spec §Edge Cases]
- [x] CHK010 - Is behaviour specified when the post-commit snapshot for publication fails? [Coverage, Gap -> contracts/read-model.md]

## Non-Functional Requirements

- [x] CHK011 - Is the Qt-free placement stated and verifiable? [NFR, Spec §FR-008]
- [x] CHK012 - Is memory retention of old models (held only while referenced) addressed? [NFR, Gap]
- [x] CHK013 - Is UI accessibility explicitly deferred (no UI here)? [NFR, Spec §Non-Goals]

## Dependencies & Assumptions

- [x] CHK014 - Are the single-publisher-per-process and per-branch assumptions documented? [Assumption, Spec §Assumptions]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; compare-and-commit, verified pragmas, single writer, OS lock release and immutable read models cross-checked against the native tests.
