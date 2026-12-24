# Converge MG-4196
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Entry points: `midigenesis_ws studio album duplicates` -> `src/cli/studio/studio_album_duplicates.cpp:102` (registration) -> `cmdAlbumDuplicates` :29
-> :60 `analysis::albumDuplicates` (`src/analysis/album/album_duplicates.cpp`) -> `albumDuplicatesJson`; `studio album findings` ->
`src/cli/studio/studio_album_findings.cpp:48` `album::albumFindings` (`src/composer/album_findings.cpp:47`). The autonomous album embeds the
same report. Gate tests (all tier_gate, Passed in test-product.log): `core.album_dup_hints_contour` #483, `_mode` #484, `_bent` #485,
`_same` #486, `_studio` #487 (tests/r6/autonomy/album_duplicates/album_dup_hints_check.cpp); `cli.r6_album_duplicates` #3305 (recorded
report bytes), `core.r6_album_dup_guard` #480, `core.r6_album_dup_mask` #481, `core.album_dup_controls` #482, `cli.album_dup_controls` #3306,
`cli.r6_auto_album` #3339, `core.r6_auto_album_loop` #463.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | `album_duplicates.cpp:340-343` pair level when every flag is contour; verdict unchanged | `core.album_dup_hints_contour`, `core.album_dup_hints_studio` (through the command) (Passed) | JSON `"level": "worth_a_look"` (both tests) | - |
| FR-002 | `album_duplicates.cpp:351` album level | `core.album_dup_hints_contour` (album level) (Passed) | as FR-001 | - |
| FR-003 | `album_findings.cpp:151-157` statement; command description `studio_album_duplicates.cpp:85,101`; docs/cli/README.md:3944 | `core.album_dup_hints_contour` :142-160 (statement starts "worth a look: contour resembles ", kind and count unchanged) (Passed) | "worth a look: contour resembles OTHER (...)" (`core.album_dup_hints_contour`, library call of `albumFindings`; `studio album findings` is a direct wrapper at studio_album_findings.cpp:48); README row not checked by a test | - |
| FR-004 | flags listed as for a flagged pair (unchanged JSON writer) | `core.album_dup_hints_contour` (each contour flag with value and threshold) (Passed) | - | - |
| FR-005 | `album_duplicates.cpp:175-222` `maskBentUses` (fragmented prime, rhythm, half exact, others within 2) | `core.album_dup_hints_bent` (2 bent entries, 16 notes, pair clear; without the motif not clear; near misses by 3 and a missing note not masked) (Passed) | - | - |
| FR-006 | new keys only when they apply (`album_duplicates.cpp:360,374,412`) | `core.album_dup_hints_same` (no level/kind/hints_version keys), `cli.r6_album_duplicates` (recorded report SHA-256 and text) (Passed) | - | - |
| FR-007 | `album_duplicates.cpp:412` `"kind": "bent"`; :374 `hints_version` = `mg-4196/1` (`album_duplicates.h:30`) | `core.album_dup_hints_bent`, `core.album_dup_hints_contour` (hints_version checked) (Passed) | - | - |
| FR-008 | readers unchanged (verdict keeps its meaning) | `core.album_dup_controls`, `cli.album_dup_controls`, `cli.r6_auto_album`, `core.r6_auto_album_loop`, `core.r6_album_dup_guard` (Passed); E31/E32 experiment scripts by reading only | - | - |
| FR-009 | test-side | planted faults in `core.album_dup_hints_contour` (no level), `_bent` (bent unmasked), `_same` (verdict changed to the level) (Passed) | - | - |
| FR-010 | test-side | `core.album_dup_hints_studio` runs `studio album duplicates --json` in process; others call the library on synthetic songs (Passed) | - | - |
| SC-001 | as FR-001..003 | `core.album_dup_hints_contour` (Passed) | as FR-003 | - |
| SC-002 | verdict rule | `core.album_dup_hints_mode` (flagged, contour flag listed) (Passed) | - | - |
| SC-003 | as FR-005 | `core.album_dup_hints_bent` (Passed) | - | - |
| SC-004 | as FR-006 | `cli.r6_album_duplicates` (r6_album_duplicates.cmake:320-334) (Passed) | - | - |
| SC-005 | as FR-009 | the three planted faults (Passed) | - | - |
| SC-006 | research measurement after the build, not a test of this branch (spec) | n/a | - | - (out of scope by the spec) |

## Gaps
None. Record note: tasks.md T012 and T014 are unticked; the output description and README row they name are present at fc642405e1,
and the tests T014 names passed in gate 2.
