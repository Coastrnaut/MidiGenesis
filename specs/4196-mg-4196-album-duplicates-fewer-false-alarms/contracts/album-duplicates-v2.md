# Contract: mg.album.duplicates/2 (MG-4196)

Same as mg.album.duplicates/1 (specs/746-.../contracts/album-duplicates.md) except:

- `detector.guard_version`: `mg-4196/1`; `schema`: `mg.album.duplicates/2`.
- `pairs[].verdict`: `flagged` when a flag of representation interval (whole or span) or onset (whole) exists;
  `worth_a_look` when all flags are contour; `clear` without flags.
- `verdict`: `flagged` > `worth_a_look` > `clear`; `too_few_songs` as before.
- `masked[].kind`: `whole` or `bent`; `mask` text names both.
- `thresholds[].rule`: "flag when ... at least the threshold; a pair whose flags are all contour is worth a look".
- Every number is as in /1 for an album without a bent use.

## Test album_dup_hints_check (mg_core_tests), cases

| Case | Pass | Planted fault (rejected) |
|---|---|---|
| contour | contour-only pair: worth_a_look, flags listed, album worth_a_look, 0 near_duplicate findings | the pair verdict `flagged` |
| mode | a melody and its copy from major to minor: not clear, a contour flag listed | — |
| bent | a bible-motif reprise with 2 notes moved by 1-2 semitones: masked kind bent, pair clear; a note moved by 3 or a note missing: not masked | the report without the bent mask |
| studio | `studio album duplicates --json` on a synthetic project: schema /2, verdict words as above | — |
