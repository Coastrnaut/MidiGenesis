# Contract: album duplicates hints (MG-4196)

Same as mg.album.duplicates/1 (specs/746-.../contracts/album-duplicates.md); schema and guard version unchanged. Added,
each only when it applies (so every other report keeps today's bytes):

- `pairs[].level`: `"worth_a_look"` when every flag of the pair is a contour flag; `verdict` stays `flagged`.
- `level` (album): `"worth_a_look"` when the album verdict is `flagged` and every flagged pair is worth a look.
- `masked[].kind`: `"bent"` for a bent prime-form use (data-model.md); whole uses carry no `kind`.
- `detector.hints_version`: `"mg-4196/1"` when any of the three above is present.

Album findings: a worth-a-look pair keeps kind `near_duplicate` and its count; the statement starts "worth a look: contour
resembles OTHER".

## Test album_dup_hints_check (mg_core_tests), cases

| Case | Pass | Planted fault (rejected) |
|---|---|---|
| contour | contour-only pair: verdict flagged, level worth_a_look, flags listed, album level worth_a_look, finding says "worth a look"; the count of pairs with verdict flagged equals the count of pairs with flags | the pair without level (today's output) |
| mode | a melody and its copy from major to minor: verdict flagged, a contour flag listed | — |
| bent | a bible-motif reprise with 2 notes moved by 1-2 semitones: masked kind bent, pair clear; a note moved by 3 or a note missing: not masked | the report without the bent mask |
| same | an album without contour-only pair and bent use: no `level`, no `kind`, no `hints_version` key anywhere | the report with the stored verdict changed to `worth_a_look` |
| studio | `studio album duplicates --json` through the in-process studio: the same level and verdict as the library | — |

The existing guard test (tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake) keeps its recorded report and
Windows checksum: today's bytes.
