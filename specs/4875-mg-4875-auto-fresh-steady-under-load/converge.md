# Converge: MG-4875 (auto fresh end-to-end test steady under load)

- Source: the outside closeout read of gate 8 (independent reader, built none of it), 2026-12-26, read at main 57efd16f75,
  whose code, tests and cmake equal the gated commit c2fe184ad3: MidiGenesis-tmp/closeout-gate8-reader.md, section B, MG-4875.
  This file copies that reading; nothing here was judged by the builder.
- Outcome: **CONVERGED** (full reading, test only).

| Item | Where | Verdict |
|---|---|---|
| FR-001..FR-004 | tests/cli/group4/auto_fresh_end_to_end.cmake (the KILL step; it deletes only at line 21) | met |
| SC-001 | 20 of 20 repeats passed (spec-handover/mg-4875/repeat20.log) | met |
| T003 | cli.group4.auto_fresh_end_to_end passed in gate 8 (MG-1807 run 20261226T203601Z, test #3480); the task says gate 7, the change joined at gate 8 | confirmed |
| spec.md Edge Cases | "always ends within 900 s" was not proven; "should end" fits (repaired in the same change as this file) | wording |

No new task. No money, privacy or lost-work gap: the test sends nothing.

## speckit-converge, 2026-12-30, at b40115a3d4

Outcome: **CONVERGED**, no finding. Checked: FR-001 to FR-004, SC-001, SC-002, US1 scenarios 1 to 3, both edge cases, the plan's three design
points. All in tests/cli/group4/auto_fresh_end_to_end.cmake: the points list 1..12 and 10 x (3 4 5 6), the count of stored runs before each
start after the twelfth, the folder `kill-<start number>`, the final checks, and one delete, at the start. At most 52 starts (SC-002).
Log: Passed in 10.9 s in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log. SC-001's 48 copies at once rest on the Mac's own count (spec.md,
Assumptions); no log of it is kept here.

## Gate 31, 2026-12-30: one more cause of a chance failure

- What happened: in gate 31 (run 20261230T222057Z at 7a6ffd4fdd) the test failed once after 2.6 s and passed on the rerun in 11.1 s. The
  watcher stopped at `file STRINGS file ".../kill-4/pid" cannot be read` (tests/cli/kill_at_write.cmake:91). It was no timeout, and no
  other test uses that folder.
- Cause: the launcher writes `pid.tmp` and renames it to `pid`. On Windows the new name can be seen a moment before the file can be opened,
  and CMake stops the script when it can't open it. Shown apart from the test: of files renamed that way and read at once, the 93rd could
  not be read.
- Repair: the watcher no longer reads `pid`. It never used the number (the launcher ends the program); only the file's existence counts.
  All four tests that use kill_at_write.cmake get it. FR-001 to FR-004 and the final checks are unchanged.
- Checked without a build: kill_at_write with a harmless program, 6 of 6 killed at start, and two starts that ended by themselves were
  reported so. The test itself is still to be run by a gate.
