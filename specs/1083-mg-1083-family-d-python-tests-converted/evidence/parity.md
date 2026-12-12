# Parity evidence for the removed family D scripts (Codex steering rule, relayed by the lead 2026-12-12)

MG-1083 itself (the map, slice plan and audit rows) removes no script. The removals were made by its slices. Every
removed script was a test script, so "output" is its result lines and the product outputs it compared. Read from the
slices' evidence/ files on 2026-12-12; nothing was rerun for this note (no second batch).

| Slice | Removed (commit) | Output, old against new | Exit codes | Planted failures (mutation logs) |
|-------|------------------|-------------------------|------------|----------------------------------|
| b | test_deviation.py, test_unvalidated_method.py (7771bdd08) | both sides pass; assertion maps list every assertion | asserted (DR-014: 2, 2, 3) | 17 of 17 agree |
| c1 | op_check.py (bd447a48b) | both sides pass; map: no assertion dropped | asserted; OP-004 plants a changed code | 36 + 12 + 4 agree |
| c2 | run_entry_check.py, run_rendering_check.py, test_runner_context.py (ead5b32c3) | equal result lines: 137, 95, 16 checks | asserted (RE-001) | 39 + 6 agree |
| c3 | reproduce_check.py, release_check.py, test_reproduce.py, test_release.py (165ed8493) | equal check counts: 53, 51, 76 | both 0 | 33 + 15 agree; tracks 3 of 3 |
| c4 | none (test_recording_step.py and test_helpers.py stay) | equal result line | both 0 | 8 agree; part d 2 of 2 |
| c5 | cleanroom_check.py, run_all_check.py, cleanroom_common.py, test_cleanroom_planted_diff.py (5bb73b3c8) | equal check counts: 56, 32 | both 0 | 10 of 10 agree |
| d | process/planted.py (e7f8e7061) | not applicable: 0 commands and 0 imports used it (caller-proof.txt) | - | - |
| e, f, h, j, k | none | - | - | - |

0 disagreements in any mutation log.

## What this does not show

- Full byte identity is not recorded. c3 and c5 compare stdout with named fields blanked (out folder, citations,
  commit mode, stamp, environment, manifest_sha256), and c1 to c5 record equal counts or result lines, not a hash of
  the whole stdout. "Agree" in the mutation logs means the same verdict on both sides; the refusal text was not
  compared byte for byte.
- The removed scripts are in git history at the parent of each commit. Whether the strict rule must be applied to them
  afterwards is for the lead and Codex.
- The conversion is not finished: the census still has 100 files pending MG-1083 (9 active checks, 34 historical
  parity, 55 helpers, 2 oracles). The ledger acceptance names that residual; see quickstart.md and the slice rows.

## Slice MG-1083-I (2026-12-12): ported, comparison written, not run

`residual_e04.py` and `residual_e34.py` are ported into `tests/r6/e04/test_e04.cpp` and `tests/r6/e34/test_e34.cpp` and
compile. `residual-parity.cmake` compares the whole output and exit code of old and new on 23 cases. It has not been run:
equality is not shown yet, and both Python files stay in place. `waiting-files.md` gives the reason for every other file.
