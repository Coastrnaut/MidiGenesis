# Review Checklist: MG-1371 remaining budget each turn

**Purpose**: Requirements quality for counting, placement and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Clarity and Completeness

- [ ] CHK001 Is the counting rule exact (what counts as a call left, and whether the carrying request counts)? [Clarity, Spec FR-001, Clarifications Q1]
- [ ] CHK002 Is the token figure defined, including the unknown-usage case? [Clarity, Spec FR-002, US1 scenario 3]
- [ ] CHK003 Is the exact notice text fixed? [Clarity, Spec Key Entities]
- [ ] CHK004 Is the scope (which conversations) stated? [Completeness, Spec Clarifications Q2]

## Consistency

- [ ] CHK005 Is the placement consistent with the cache marks of MG-1368 (tail only)? [Consistency, Spec FR-004, Edge Cases]
- [ ] CHK006 Is the conflict with MG-1367's timing-term check settled? [Conflict, Spec FR-005, Assumptions]
- [ ] CHK007 Is the MG-1101 final turn's "nothing added" rule kept? [Consistency, Spec Edge Cases, FR-004]
- [ ] CHK008 Is the example in the Independent Test consistent with FR-001 and SC-001? [Consistency, Spec US1, SC-001]

## Replay and Safety

- [ ] CHK009 Is off-by-default byte identity stated, including old journals? [Replay, Spec FR-006, US2]
- [ ] CHK010 Is a resumed run with the notice on covered? [Replay, Spec Edge Cases]
- [ ] CHK011 Are tests limited to scripted providers with no spend? [Safety, Spec FR-007]
- [ ] CHK012 Is the fail mode (a fixed starting figure) given a planted case? [Acceptance, Spec US1 scenario 4, SC-003]
