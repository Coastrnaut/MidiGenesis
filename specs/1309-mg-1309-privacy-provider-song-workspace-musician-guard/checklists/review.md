# Review Checklist: MG-1309 synced cloud folder warning

**Purpose**: Requirements quality for the rule, the record, replay, privacy and the split before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Rule

- [x] CHK001 Is the synced-folder rule exact (names, whole-name match, letter case)? [Clarity, Spec FR-002] - met by FR-002 (7 names, whole folder name, any letter case).
- [x] CHK002 Are look-alike names excluded explicitly? [Edge Case, Spec Edge Cases, SC-001] - met by Edge Cases (My Dropbox notes, Boxes) and SC-001 (4 look-alikes, 0 of 4).
- [x] CHK003 Is the checked path defined (full path, every folder)? [Clarity, Spec Clarifications Q1, FR-001] - met by Clarifications Q1 and FR-001 (full database path, every folder).
- [x] CHK004 Is the rule required to be shared with the quick start, keeping its code and message? [Consistency, Spec FR-002, Edge Cases] - met by FR-002 (one shared rule) and Edge Cases (quick start code and text kept); Assumptions now say the list is neither extended nor cut.

## Record

- [x] CHK005 Is the warning order with a network share fixed? [Clarity, Spec FR-003, US1 scenario 3] - met by FR-003 and US1 scenario 3 (network_location, then sync_folder).
- [x] CHK006 Is the read-only case defined (report yes, write no)? [Coverage, Spec US1 scenario 4] - met by US1 scenario 4.
- [x] CHK007 Is "no further record when unchanged" stated? [Consistency, Spec Edge Cases] - met by Edge Cases (MG-337 append-only-when-different rule).

## Replay and privacy

- [x] CHK008 Is it stated that stored records stay unchanged and local songs write identical records? [Replay, Spec FR-004, SC-003] - met by FR-004 and SC-003.
- [x] CHK009 Is the record forbidden to hold the path or folder name? [Privacy, Spec FR-003, Edge Cases] - met by FR-003 and Edge Cases (code only, MG-337 payload rule).
- [x] CHK010 Is "text only, no probing" stated? [Privacy, Spec Edge Cases] - met by Edge Cases (path text only, never asks the sync client, OS or network).
- [x] CHK011 Is it stated that the warning never blocks or changes the open or the saves? [Completeness, Spec FR-005] - met by FR-005.

## Split and tests

- [ ] CHK012 Is it stated which feature shows the studio warning, with its own acceptance? [Scope, Spec FR-006, US2] - opened 2026-12-31: the reason was a split MG-1309b, which does not exist; FR-006 names MG-1315; closeout/converge-group-3-outside.md.
- [ ] CHK013 Is it stated how often the studio warning is shown? [Clarity, Spec Clarifications 2026-12-31, FR-006] - opened 2026-12-31: the reason was "at every open", which the clarification of that day replaced by one notice per song and session; the same report.
- [x] CHK014 Is the planted fault named, and are tests limited to local temporary folders? [Acceptance, Spec US1 scenario 5, FR-007] - met by US1 scenario 5 and FR-007.

## Added 2026-12-31 (open for the reader)

- [ ] CHK015 Is it stated who shows the studio warning, how often, and that no second notice is added? [Consistency, Spec FR-006, Clarifications 2026-12-31]
- [ ] CHK016 Is the full path required for a song named by a relative path? [Clarity, Spec Clarifications 2026-12-31, FR-001]
