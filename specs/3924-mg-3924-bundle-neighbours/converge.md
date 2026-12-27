# MG-3924 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md, src/export/package.cpp (bundle writer, failAfterFile at :1574, swap fault) and
tests/core_standalone/bundle_neighbour_check.cpp (registered backlog.cap_0502.ac06_replace_keeps_similar_folder; passes
after the 2026-12-22 test fix). No product file changed (FR-005). Constitution: test-only, mg_core, Qt-free, offline.

| Item | Met by | Result |
|---|---|---|
| FR-001 a failed replace leaves every other folder unchanged (names and bytes) | test: snapshot of each neighbour before/after each fault (failAfterFile per written file, failAfterSwap) | met |
| FR-002 a successful replace leaves them unchanged | test: one successful replace, snapshots equal | met |
| FR-003 colliding section names kept apart; explicit list refused `duplicate name` | test: clipPreview gives clips/Verse_1 and "clips/Verse_1 2"; explicit list refused (production.clip_range ... duplicate name) | met |
| FR-004 planted `touch-neighbour` fails | test: appended byte reported, file restored | met |
| FR-005 product code only where the check finds a gap; bytes kept; offline | no product change; in-process test | met |
| SC-001 0 bytes change at every fault point | 15 file fault points + the swap (16 logged) | met. manifest.json is written after the other files outside the per-file test switch, so it is not a switch point; the swap fault covers the step after it (tasks.md T003 note) |
| SC-002 2 clip folders, 1 refusal | test clip part | met |
| US1/AC1-AC3 | as FR-001, FR-002, FR-004 | met |
| US2/AC1-AC2 | as FR-003 | met |
| Edge: volume that does not tell "Song" from "song" | test skips that neighbour and logs "Song: not told apart on this volume" | met |
| Edge: link neighbours out of scope | snapshot does not follow links; no link made | met (as specified) |

Outcome: converged; tasks.md unchanged.
