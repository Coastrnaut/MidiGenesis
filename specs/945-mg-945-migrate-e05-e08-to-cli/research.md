# Research: E05 and E08 migration (MG-945)

The shared M1 design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md) applies unchanged: the `mg_evidence entry
describe|analyze|step` command in tools/evidence/entries/, steps.json, test-mode-only overrides, the merge-base oracle,
planted roots and Python-compatible JSON. The decisions below (Y1-Y9) are the M6 specifics for MG-945; Y8 is shared
with MG-946. Each is a reversible lead decision of 2026-12-07.

## Y1. E05 item generator in C++

- Decision: `mg_evidence entry step --entry E05 --step items --root DIR --run DIR` writes `<run>/items/<class>-NN.mgl`
  and `<run>/items-plan.json` (id, class, label, song, seed, sha256, file) in the old order; the step list lists the
  items' files and the plan's sha256 in steps.json `inputs`. The 18 rules are ported one function each: `_pick`
  (`randrange(len(matches))` over all matches in order), the look-behind patterns (`(?<=MOTIF )`, `(?<=RHYTHM )`,
  `(?<=THEME )`, `(?<=ENGINE )`, `(?<=REGISTER )`, `(?<=HARMONY main \{ )`) as hand-written scanners because
  std::regex has no look-behind, `random.choice`, `random.random`, `shuffle` and `randrange` through PyRandom (same
  call order as the Python rule), and Python `str.split()` whitespace semantics in `bad_note` and `rhythm_count`.
  Text is UTF-8 bytes (the `title` rule writes `Ä`); matching works on code points where Python does (`re.M`, `\b`,
  `\S`) and the port refuses non-ASCII input outside quoted titles with a technical failure (none in the R6-004 or
  development songs; checked by the pinned test).
- Rationale: the generator is ~130 lines of Python logic; the owner moved generators into C++ and the step list must
  stay 50-120 lines. Byte identity is checked on every class.
- Alternatives: keep `make_items` in the step list (rejected: line bound and B1 constants); a `studio` command
  (rejected: entry-specific input construction belongs to the entry command, D1).
- Test (pinned): the new items equal the oracle's `make_items` output (exported old module run on the same planted
  root by the M6 shim) for all 18 classes x PER_CLASS 50 with the registered formula on development songs (an input
  construction check, no studio call and no estimate), and for the shifted seeds used by the equivalence.

## Y2. E05 call flow and analysis split

- Decision: the step list makes the catalog check, then per item `plan lint` and, when the item's label is invalid and
  the lint call completed (exit 0..10), `plan apply ... --replace --dry-run`; the branch reads only the exit code and
  the plan's label. Everything else (classification, visibility, tallies, Wilson, exact binomial, MDE, outcome) is in
  e05.cpp. `RAW_TABLE_NOT_REPRESENTABLE` stays as the runner attribute in the step list and a test pins it equal to
  `describe`.

## Y3. E05 overrides and seed shift

- Decision: overridable PER_CLASS and SEED_SHIFT (test-only, default 0, added to every draw seed but not to the listed
  `seed`); the old side's shim sets `PER_CLASS` and wraps `mod.random.Random` with `lambda s: Random(s + SHIFT)`.
  BRIEFS and SONGS are not overridable (planted roots carry a song under each of the 24 names).

## Y4. E08 scripts and kill moments in C++

- Decision: `entry step --entry E08 --step calibration-scripts --run DIR` writes `<run>/calibration-scripts.json`
  (per k: seed, song, other, the fixed four steps); after the calibration calls, `entry step --entry E08 --step
  history-scripts --run DIR` reads the recorded calibration calls and clock readings, writes `<run>/history-scripts.json`
  with the medians, completed counts, `calibration_complete` and, per history, seed, song, steps, stopped step, op and
  moment = frac x median[op] (double product as Python). When a median is missing the file says so and the step list
  goes straight to `entry analyze`, which writes the not_estimable record.
- Rationale: the random draws and the median are logic; the loop only needs the values.
- Test (pinned, kill points): every script and moment equals the oracle's `script()` / `calibrate` medians on the
  same recorded calibration durations.

## Y5. E08 loop, clock readings and no-resend

- Decision: the step list keeps the History state needed for argv (main and draft heads from each accepted reply's
  top-level `revision`, the `revision show` read-back after an acceptance), `prepare_step`, the stopped call with
  `timeout=moment`, and the recovery calls (up to RETRIES `info`, `time.sleep(RETRY_WAIT)` between failed attempts, a
  stop on a crash, then one `revision show --revision` per accepted revision and `revision show --branch`). It reads
  `time.perf_counter()` at exactly the old points (before and after each call, recovery start, reopen success) and
  appends each reading to steps.json `clock` in order; every call entry carries its timeout. The analysis computes
  durations, `reopen_s` and the medians as the same float differences, so replay is byte-exact.
- No-resend (pinned): after the stopped call, the call log of that history contains only `info` and `revision show`;
  a test checks every killed history in the simulated, replay and bounded real runs.
- If the step list exceeds 120 lines, the History bookkeeping moves to `entry step --entry E08 --step next` (returns
  the next argv from steps so far) with a byte-identity test; preferred order: keep it in Python first.

## Y6. E08 equivalence: simulated store and replay

- Decision: (1) the old test's `Sim` becomes a test-only planted studio (tests/evidence/entries/m6/e08_sim.py) that
  both the old module and the new step list call through the same context API, with the clock shim (perf_counter a
  counter step 0.25 s, sleep no-op); planted cases: no loss, losses, a half-present write, a refused reopen, missed
  kills, a missing command. (2) Bounded real run (S, 3 calibration, 6 histories): the new step list runs on the slot's
  binaries; the replay shim (tests/evidence/entries/m6/e08_replay.py) serves the old module the recorded replies in
  call order, `None` for recorded timeouts, and the recorded clock readings; an argv or timeout mismatch or a reading
  count mismatch fails the comparison with the first differing call.
- Rationale: the wall-clock kill makes two independent real runs differ; replaying one run through both pipelines
  proves the logic equivalent on real-shaped replies (condition 9) without nondeterminism.

## Y7. Exact binomial near n = 1000

- Decision: keep `binomialExact` from mg_core (MG-900 parity); a pinned test compares p at n = 1000 (k = 0, 1, 10) and
  n = 6 with stats.py values captured in the fixtures (sha256 pinned). The registered n stays len(seen) <= 1000.

## Y8. Test files disjoint from M1-M5; failing-verdict guard (shared with MG-946)

- Decision: tests/evidence/entries/m6/ holds one C++ test program for MG-945 and MG-946, `equiv.cmake`, the Python
  shims for the old side and fixtures per entry, registered from one include line. Each `research.r7_equiv_eNN` CTest
  prints `OK` only when the verdict is ok and sets `FAIL_REGULAR_EXPRESSION` on `"verdict": "different"` and
  `technical_failure`. Per entry a planted failing verdict (one field changed in a copy of the new result) runs through
  the same wrapper as `research.r7_equiv_eNN_failing_verdict` with `WILL_FAIL TRUE`.

## Y9. Required versus optional keys (condition 10)

- Decision: each key in the contract table is classed from its emitter with src file:line; the implementing agent
  confirms every line at the merge-base and fills the census in each report. Preliminary: envelope `error.code` is
  written only on failure (src/cli/studio_core.cpp:962-965): optional, old default None (E05 `lint_code`, E05
  visibility, E08 reopen error). Envelope top-level `revision` is written on every envelope (studio_core.cpp:970-977),
  null without a branch snapshot: required, null kept. `revision show` `result.revision`, `content_hash`,
  `score_hash`, `parents` are written on every success path (src/cli/studio_branch.cpp:284-296): required on exit 0;
  on a non-zero exit the old code never reads them. Catalog `result.commands[].id` (src/cli/studio_catalog.cpp:172):
  required. So the old `.get(...)` defaults on success replies become exit 5 on planted missing-key inputs only
  (declared difference).
- Plan text note: round7-plan.md names `studio stats proportion`; per D4 the analysis calls the same mg_core functions
  in process, so no `studio stats` call is added (O10 would flag it).

## E05/E08 findings

- E05's items are edits of registered songs; equivalence never uses them (stand-ins under the same names, Y3).
- E08 calls `ctx.workspace_import` (a runner setup attempt, kind `setup`, not a studio call); it stays runner-owned and
  is listed in steps.json with its exit so the analysis sees import failures.
- E08's old `run_history` writes `accepted` only for histories that reach the end of the loop or the stop; the C++
  keeps that shape (excluded rows carry no `accepted`).
