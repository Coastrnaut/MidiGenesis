# Review Checklist: MG-1309 synced cloud folder warning

**Purpose**: Requirements quality for the rule, the record, replay, privacy and the split before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Rule

- [ ] CHK001 Is the synced-folder rule exact (names, whole-name match, letter case)? [Clarity, Spec FR-002]
- [ ] CHK002 Are look-alike names excluded explicitly? [Edge Case, Spec Edge Cases, SC-001]
- [ ] CHK003 Is the checked path defined (full path, every folder)? [Clarity, Spec Clarifications Q1, FR-001]
- [ ] CHK004 Is the rule required to be shared with the quick start, keeping its code and message? [Consistency, Spec FR-002, Edge Cases]

## Record

- [ ] CHK005 Is the warning order with a network share fixed? [Clarity, Spec FR-003, US1 scenario 3]
- [ ] CHK006 Is the read-only case defined (report yes, write no)? [Coverage, Spec US1 scenario 4]
- [ ] CHK007 Is "no further record when unchanged" stated? [Consistency, Spec Edge Cases]

## Replay and privacy

- [ ] CHK008 Is it stated that stored records stay unchanged and local songs write identical records? [Replay, Spec FR-004, SC-003]
- [ ] CHK009 Is the record forbidden to hold the path or folder name? [Privacy, Spec FR-003, Edge Cases]
- [ ] CHK010 Is "text only, no probing" stated? [Privacy, Spec Edge Cases]
- [ ] CHK011 Is it stated that the warning never blocks or changes the open or the saves? [Completeness, Spec FR-005]

## Split and tests

- [ ] CHK012 Is the studio part marked as a GUI split with its own acceptance? [Scope, Spec FR-006, US2]
- [ ] CHK013 Is the repeat-at-every-open rule for the studio warning stated? [Clarity, Spec Clarifications Q2, FR-006]
- [ ] CHK014 Is the planted fault named, and are tests limited to local temporary folders? [Acceptance, Spec US1 scenario 5, FR-007]
