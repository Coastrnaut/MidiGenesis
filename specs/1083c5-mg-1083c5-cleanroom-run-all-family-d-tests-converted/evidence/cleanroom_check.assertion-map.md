# Assertion map: tests/r6/r7/cleanroom_check.py (evidence.r7_cleanroom)

Old file: tests/r6/r7/cleanroom_check.py at c0bab139a (with its helpers cleanroom_common.py and
test_cleanroom_planted_diff.rewrite). New: tests/r6/r7/pipeline_harness.cpp `--case cleanroom` (CR ids).
Expected values: H = hand-written in the new source, O = the oracle's (pre-MG-964 evidence.py) own output.
The old `both()` helper makes 3 or 4 checks per call (exit parity, wanted exit, report bytes, error line when the exit
is non-zero); the new `CleanRoom::both` makes the same checks in the same order, with one id per call site.

| Old line | Old check | New id(s) | Expected |
|---------:|-----------|-----------|----------|
| 63/65/66/68 | identical pair: exit parity, exit 0, reports equal, error line | CR-001..004 | O, H (0) |
| 63/65/66/68 | one content byte | CR-005..008 | O, H (0) |
| 97 | one content byte: `content_differs` | CR-009 | H |
| 63/65/66/68 | volatile only | CR-010..013 | O, H (0) |
| 63/65/66/68 | edited bundle (rewrite: first "run" of content/plan.json to "rUn") | CR-014..017 | O, H (0) |
| 107 | edited bundle: `invalid_bundle` | CR-018 | H |
| 63/65/66/68 | no reference (exit 2) | CR-019..022 | O, H (2) |
| 63/65/66/68 | candidate and commit (exit 2) | CR-023..026 | O, H (2) |
| 63/65/66/68 | dev-bin without commit (exit 2) | CR-027..030 | O, H (2) |
| 63/65/66/68 | missing bundle (exit 3) | CR-031..034 | O, H (3) |
| 115 | planted report byte is reported | CR-035 | H |
| 130 | reference run-all on the planted E81 root exit 0 with bundle.zip | CR-036 | H |
| 63/65/66/68 | dev clean room (commit mode, stamp and environment part blanked) | CR-037..040 | O, H (0) |
| 134 | dev clean room: identical, worktree_removed, main_checkout.unchanged | CR-041 | H |
| 63/65/66/68 | missing commit | CR-042..045 | O, H (0) |
| 138 | missing commit: failed_step worktree_add | CR-046 | H |
| 63/65/66/68 | changed reference | CR-047..050 | O, H (0) |
| 148 | changed reference: content_differs | CR-051 | H |
| 63/65/66/68 | missing reference (exit 3) | CR-052..055 | O, H (3) |
| 63/65/66/68 | no preset (registered mode) | CR-056..059 | O, H (0) |
| 157 | no preset: steps hold {name: configure, exit_code: 5} | CR-060 | H |
| 63/65/66/68 | broken registry | CR-061..064 | O, H (0) |
| 162 | broken registry: failed_step run_all | CR-065 | H |
| (crash) | an exception or a missing oracle stopped the old script | CR-000 | harness error, always a failure |

Checks with a conditional (error line only when the old exit is non-zero) keep the old condition, so the totals agree.

## Reach (mutation proof)

From evidence/mutation-log.txt (oracle evidence.py copies, one literal each; old and new verdicts agree in every case,
with equal failed-check counts):

| Mutant | Old failed | New failed | New ids reached |
|--------|-----------:|-----------:|-----------------|
| base | 0 of 56 | 0 of 56 | - |
| m_identical (`identical` outcome word) | 3 | 3 | CR-003, CR-012, CR-039 |
| m_invalid (`invalid_bundle` outcome word) | 1 | 1 | CR-016 |
| m_exit_io (io exit 3 -> 4) | 2 | 2 | CR-031, CR-052 |
| m_doc_control (docstring only, control) | 0 | 0 | - |

The report-byte checks (CR-003/012/016/039) and the exit parity checks (CR-031/052) are reached through the oracle;
the hand-value checks (CR-009, CR-018, CR-041, CR-046, CR-051, CR-060, CR-065) hold the new tool alone and were
exercised by the first new run, which found the CR-060 harness defect (new-run.txt).
