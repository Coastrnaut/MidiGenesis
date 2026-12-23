# Review Checklist: MG-1371 remaining budget each turn

**Purpose**: Requirements quality for counting, placement and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Clarity and Completeness

- [x] CHK001 Is the counting rule exact (what counts as a call left, and whether the carrying request counts)? [Clarity, Spec FR-001, Clarifications Q1] - met by FR-001 (counts the carrying request) and Clarifications Q1 (final turn not counted).
- [x] CHK002 Is the token figure defined, including the unknown-usage case? [Clarity, Spec FR-002, US1 scenario 3] - met by FR-002 and US1 scenarios 2-3.
- [x] CHK003 Is the exact notice text fixed? [Clarity, Spec Key Entities] - met by Key Entities; the final "." is now stated so it matches the examples and data-model.md.
- [x] CHK004 Is the scope (which conversations) stated? [Completeness, Spec Clarifications Q2] - met by Clarifications Q2 (tool conversation only).

## Consistency

- [x] CHK005 Is the placement consistent with the cache marks of MG-1368 (tail only)? [Consistency, Spec FR-004, Edge Cases] - met by FR-004 and Edge Cases (newest user turn only, never the system prompt or the song-context turn).
- [x] CHK006 Is the conflict with MG-1367's timing-term check settled? [Conflict, Spec FR-005, Assumptions] - met by FR-005 (no timing terms, "left" only) and Assumptions (MG-1367 rule holds).
- [x] CHK007 Is the MG-1101 final turn's "nothing added" rule kept? [Consistency, Spec Edge Cases, FR-004] - met by Edge Cases and FR-004 (no notice on the final turn).
- [x] CHK008 Is the example in the Independent Test consistent with FR-001 and SC-001? [Consistency, Spec US1, SC-001] - met: limit 4, replies of 500/700/400 tokens against 3000 give 3/2/1 calls and 2500/1800/1400 tokens, as FR-001 and SC-001 state.

## Replay and Safety

- [x] CHK009 Is off-by-default byte identity stated, including old journals? [Replay, Spec FR-006, US2] - met by FR-006 and US2 scenarios 1-2.
- [x] CHK010 Is a resumed run with the notice on covered? [Replay, Spec Edge Cases] - met by Edge Cases (rebuilt from saved usage, hashes match).
- [x] CHK011 Are tests limited to scripted providers with no spend? [Safety, Spec FR-007] - met by FR-007.
- [x] CHK012 Is the fail mode (a fixed starting figure) given a planted case? [Acceptance, Spec US1 scenario 4, SC-003] - met by US1 scenario 4 and SC-003.
