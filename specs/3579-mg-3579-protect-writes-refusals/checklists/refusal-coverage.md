# Refusal-coverage Checklist: Refusal tests for protected writes

**Purpose**: Requirements quality for the refusal suite
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text sufficient. Reviewed by the feature agent (BUILD-1000 autonomous rule).

## Completeness

- [x] CHK001 Is each of the eight refusals of the steer given its own acceptance scenario? [Completeness, Spec §US1]
- [x] CHK002 Is the expected refusal code named for every refusal that has one? [Completeness, Spec §US1]
- [x] CHK003 Is "song unchanged after a refusal" required? [Completeness, Spec §FR-002]

## Clarity

- [x] CHK004 Are "disconnect" and "autonomous resume" defined without a provider? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the stale-variant route (kept adoption, then hand edit) defined? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK006 Do the codes match those of MG-3575..3578 (regen.outside_scope, variant.other_song, candidate.*)? [Consistency, Spec §US1]
- [x] CHK007 Is the split between this suite and the GUI cases stated? [Consistency, Spec §Clarifications]

## Acceptance criteria

- [x] CHK008 Is coverage countable (8 of 8)? [Measurability, Spec §SC-001]

## Edge cases

- [x] CHK009 Are a bend on the scope track and resume after undo covered? [Edge Case, Spec §Edge Cases]

## Non-functional and assumptions

- [x] CHK010 Are Qt-free, no files, no provider calls stated? [Non-functional, Spec §SC-002]
- [x] CHK011 Is "written, not run until the pinned gate" stated with the test name? [Assumption, Spec §FR-004]
