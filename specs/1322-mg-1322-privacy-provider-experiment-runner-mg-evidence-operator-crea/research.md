# Research: MG-1322

## R1 What a resume does today
- Finding: run.cpp:195-219 reads attempts.jsonl (torn lines skipped), removes artifacts/*.part, and appends a `failed`
  line with `evidence.kit.interrupted` for every attempt whose last status is `started`. `failed` is in `kTerminal`
  (run.cpp:36), so the main loop (run.cpp:331) skips it: the campaign ends without that cell's output. `ok` attempts are
  never rerun (FR-014 of MG-1043).
- Decision: keep this exactly; add the rerun as a separate step after the interrupted lines are written, only with the
  new option.

## R2 How the rerun is recorded
- Decision: the rerun reuses the attempt id (same brief, seed, arm and plan position) and writes `started`, then its
  terminal line, both with `"attempt": 2` and `"rerun_of": <1-based line number of the interrupted failed line>`. The
  `last` map then holds the rerun's terminal status, so the result counts the cell once. Its artifact is named
  `<id>-a2-<artifact name>` so `no_overwrite` (run.cpp:399) can never fire against attempt 1.
- Alternatives: a new attempt id (breaks pairing and the plan's id set, rejected); deleting the interrupted line
  (rewrites the journal, rejected: append-only).

## R3 Which interrupted cells may rerun
- Decision: modes offline_development, mock, replay only (definition.cpp:176 lists the zero-budget modes; dry_run never
  writes an output). A cell is rerun only when: its interrupted line exists, it has no line with attempt 2, and no
  `artifacts/<id>-*` file without `.part` exists (an output without a finish line, research R5). paid and local_model:
  refused with exit 7 `evidence.kit.rerun_not_allowed` before any write (the run already refuses those modes, run.cpp:255,
  but the option's refusal is explicit and comes first).

## R4 The stop point in tests
- Decision: the existing pause hook (`--test-pause-file`, `--test-pause-at`): every ok attempt passes three kill points
  (artifact, index, terminal). In a campaign of `mock_reply` cells the 4th point is cell 2's artifact write, so
  `--test-pause-at 4` with a 20 s timeout kills the run during cell 2 (as the MG-1043 cancel test does at point 7).
- A second case pauses at point 5 (`index:` of cell 2, artifact already renamed) to exercise "output without finish
  line" (not rerun, check fails).

## R5 The campaign check rules
- Decision: `kit campaign-check --run-dir DIR [--out FILE] [--json]` reads plan.json, attempts.jsonl, index.csv and the
  artifacts listing, and uses the in-process operation registry (`findOperation`) for maxCalls and maxOutputBytes.
  Rules C1..C8 in data-model.md. Exit 0 pass, 7 fail, 3 unreadable/malformed folder, 2 usage.
- The planted full restart is built by the test from a finished campaign: it appends, for every ok cell, a `started`
  line and a second `ok` line (and a second artifact and index row), the shape a resume that ignored the journal would
  leave. No product code writes that shape.

## R6 Old route
- `evidence.r8_kit_ops_cancel` (tests/evidence/kit/run.cmake:659-710) asserts one terminal line per attempt without the
  option; it is run unchanged as the regression.

## R7 Several seeds in the test campaign
- Decision: seeds [1, 2] and the arms `reply` (`mock_reply/1`) and `tune` (`regen_basic/1`), 3 x 2 x 2 = 12 cells. The plan's
  order is brief, seed, arm; every ok cell passes three kill points, so point 4 is cell 2 (seed 1) and point 10 is cell 4
  (seed 2). The tune is made from the cell's seed, so a rerun with a wrong seed gives other notes.
- Rationale: the acceptance asks for several briefs and seeds; `kit plan` needs at least two arms, so 6 cells with two
  seeds is not possible with three briefs.
- Alternative: two `mock_reply` arms. Rejected: their text comes from the attempt id only, so a wrong seed would not show.

## R8 A test for the zero-budget rule
- Decision: the test edits the budget in a copy of plan.json and computes plan_sha256 itself, over the compact form that
  `mg_evidence canon --form compact` prints. It first computes the unedited plan's hash the same way and compares it with
  the one `kit plan` wrote, so the method is shown to be right.
- Alternative: a switch in the product that skips the definition check. Rejected: no switches for planted faults.

## R9 A rerun whose preparation fails
- Finding: preparation runs for all cells before the first start. On a failure the loop wrote the failed line but left the
  cell in the rerun list, so the main loop started it without its prepared request.
- Decision: write the line with `attempt` 2 and `rerun_of` and take the cell off the list. A later resume sees the attempt 2
  and leaves the cell alone.
- Test: the scoped operations store each brief's request during preparation. The test cuts a journal after its first started
  line, as a kill leaves it, damages that stored request record and resumes twice.
