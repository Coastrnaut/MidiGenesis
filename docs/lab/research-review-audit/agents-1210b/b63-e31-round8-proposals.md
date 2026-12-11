# B63: E31 Round 8 proposals (rulings §46 and §49)

Date: 2026-12-10 (EST). Author: research agent B63 for the research lead. Doc-only hand-off to engineering. It proposes
behaviour and tests, not code. Nothing was built, run or sent. No outcome figure is used or stated.

Read: rulings-2026-12-10.md §46 and §49, `b33-e31-notes-rulings-draft.md`, `b38-e31-paper-impact.md`. Code read with
`git show 3190b5597:<path>`. Short names: `PY` = scripts/experiments/e31/analysis.py, `SA` = src/cli/studio_auto.cpp,
`AA` = src/composer/autonomous_album.cpp, `AAH` = include/midigenesis/composer/autonomous_album.h, `CPP` =
tools/evidence/entries/e31.cpp. Round 8 has no id for any of these yet (checked `origin/round8/integ` at c75cc899b).
Ids are left to the lead to allocate on `round8/integ`.

## 0. Summary

| # | Proposal | Kind | Suggested placement |
|---|---|---|---|
| P1 | `studio auto log` can address an album run | product (CLI) | new Round 8 id (§49 id 1), alone, with its own test |
| P2 | E31 v2: the entry script reads A's log through P1 and stops ignoring the exit | entry version | new Round 8 id (§49 id 2), after P1 |
| P3 | E31 analyzer: no false zero from `meanOr0` | evidence tool | rides with P2 (same new entry version), or its own small id |

Extra instances: none. At 3190b5597 only PY:75 passes `log_run` to `auto log --run`. See section 4.

## P1. `studio auto log` can address an album run

**Finding.** `auto log --run N` only looks up the song-loop branch `auto/run-N`. `auto album` creates only
`auto-album/run-N` branches. So no `auto log` call can read an album run's decision log. The album result also hands
back `log_run`, which is a decision-log index inside the album session, not a run number; a caller cannot tell it apart
from `run`.

**Evidence (3190b5597).**
- `SA:47` `kBranchPrefix = "auto/run-"`. `SA:121-131` `sessionOfRun` builds `auto/run-<n>` and fails with
  `orch.auto.run_unknown` "no autonomous run N in this workspace" when that branch is missing.
- `SA:462-471` `runRecords` (used by `auto log`, `SA:492`) only goes through `sessionOfRun`.
- `AAH:18-19`, `AAH:46` `kAlbumBranchPrefix = "auto-album/run-"`; `AAH:126` run numbers are per album prefix.
- `AA:326-333` the album session's `logRun` is `log_->beginRun(session)`, a log index; `AA:166` writes it as
  `log_run`. `AA:501` the album loop writes `album_check` records into that log.
- `SA:766-776` the `auto log` registry row: description "decision records of autonomous run N"; no album route; exit 5
  for an unknown run.
- Real fixture `tests/evidence/entries/e31/real/auto_log.json`: `orch.auto.run_unknown`, "no autonomous run 1 in this
  workspace", next to `auto_album.json` with `"log_run": 1`.

**Proposed change.**
1. Add an album route to `auto log` (and, for symmetry, `auto status`): `--album-run N` resolves branch
   `auto-album/run-N` and the album session on it, then reads that session's log records with the same hash-chain
   check. `--run` and `--album-run` are mutually exclusive; giving both or neither is a usage error (exit 2,
   `studio.usage.run`).
2. Add `run` (the album run number N) to the `auto album` result and its output schema, so a caller never has to parse
   it from `branch`. Keep `log_run`; document it in the schema as "decision-log index inside the session, not a run
   number".
3. An unknown album run is refused with `orch.auto.run_unknown` (exit 5), message naming `auto-album/run-N`.
4. `--trace` and `--census-runs` stay song-loop only; with `--album-run` they are a usage error (exit 2), not silently
   ignored.
5. Registry row and its built-in examples updated; read-only, offline, no provider contact, core stays Qt-free.

**Acceptance tests (synthetic workspace, offline provider only).**
- A1: fresh workspace, one `auto album --provider offline --seed 1` on a synthetic 2-track album brief. Then
  `auto log --album-run <result.run>` exits 0, `chain.intact` is true, and at least one record has `step.kind ==
  "album_check"`.
- A2: same workspace, `auto log --run <result.run>` still exits 5 `orch.auto.run_unknown` (song route unchanged).
- A3: `auto log --album-run 99` exits 5 `orch.auto.run_unknown`; the message names `auto-album/run-99`.
- A4: `--run 1 --album-run 1` and no run flag both exit 2.
- A5: `--album-run 1 --trace` exits 2.
- A6: a workspace with one song run and one album run, both number 1: each route returns its own session's records
  (planted: different record counts).
- A7: the `auto album` result validates against the updated schema and carries `run >= 1`; existing `auto run`,
  `auto log --run`, `auto curve` CLI goldens unchanged.
- A8: `governance.*` and the CLI registry/schema tests pass.

**Suggested placement.** New Round 8 product id (§49 id 1), CLI group with the other `studio auto` work. Tested alone,
before P2. Size about 2-3 h.

## P2. E31 v2 entry script: read A's album log through P1

**Finding.** The entry script passes `auto album`'s `log_run` to `auto log --run`. That value is a log index, and
`--run` looks up a song-loop branch, so the call fails in every A cell (72 of 72 exit 5 in the RC1 run, b33 line 31).
The script also ignores the exit, so the failure only shows up later as a missing percentile. The same failure was
already in the real fixture and the round 7 equivalence note before the freeze (§49).

**Evidence (3190b5597).**
- `PY:70` `auto album ... --provider offline --seed <seed>`; `PY:74` `r = env["result"]`.
- `PY:75`: `rec["auto_log"] = call(ctx, ["auto", "log", "--project", str(ws), "--run", str(r.get("log_run"))])[3]`.
  The exit code is dropped (`[3]` keeps only the call number).
- `CPP:243-252` the analyzer reads `sequence_percentile` from `album_check` records only when the `auto log` call
  exited 0; otherwise A's `order_percentile` stays null (`CPP:256`).
- Contrast: E29 does it right. `scripts/experiments/e29/analysis.py:26-31` passes `env["result"]["run"]` (a run
  number from `auto run`) and excludes the cell on a non-zero exit.
- Records: `tests/evidence/entries/e31/real/auto_log.json` (b0e55ed88, 12-07), round7/equivalence/e31.md:64.

**Proposed change.**
1. New E31 version (new registration, frozen v1 text and code untouched). PY step for arm A:
   `auto log --project <ws> --album-run <result.run>`.
2. Do not drop the exit. A non-zero `auto log` exit marks the A cell's order-percentile secondary as "no source" with
   the error code recorded in steps, as E29 does with `ctx.exclude(...)`; the primary is not touched by it.
3. Before the entry is frozen, its dry run (`research.r6_e31_dry_run`) must show at least one A cell with a non-null
   `order_percentile` on the dev fixture, so a dead step cannot pass the readiness check again.
4. Readiness matrix and deviation log for the new version name P1 as the dependency.

**Acceptance tests (dev and planted fixtures only; no holdout, no paid call).**
- B1: dry run on the dev fixture: every A cell's `auto_log` step exits 0, and `orders.json` has a number for arm A in
  every ok A cell.
- B2: planted fixture where `auto log` returns exit 5: the A cell's `order_percentile` is null, steps record
  `orch.auto.run_unknown`, and the run's status says "no source" for that secondary (no crash, no 0).
- B3: planted fixture where the album log has two `album_check` records with different `sequence_percentile`: the
  analyzer takes the last one (current rule at `CPP:247-251`), and this is stated in the entry text.
- B4: B and C arms produce byte-identical step records to v1 on the same fixture (only arm A changes).
- B5: `research.r6_e31` and `research.r6_e31_dry_run` pass.

**Suggested placement.** New Round 8 entry id (§49 id 2), after P1 is merged. Separate from P1 because the product change
is tested alone and the entry version is a new registration (§49). Size about 1-2 h plus the Spec Kit run.

## P3. E31 analyzer: no false zero from `meanOr0`

**Finding.** The E31 summary averages per-arm values with `meanOr0`. When an arm has no values, it pushes a 0 and
returns 0. So "no data" is written as a real 0 for A's order percentile and for any arm's `relations_pass`, conformance
and evaluations. The paper already reports these as "no source" and cites the per-cell `orders.json` nulls (§46); the
analyzer should say so itself.

**Evidence (3190b5597).**
- `CPP:326-329`: `double meanOr0(std::vector<double> v) { if (v.empty()) v.push_back(0.0); return xs::mean(v); }`.
- `CPP:461` `relations_pass` and `CPP:463-466` `duplicate_flags_per_album` per arm through `meanOr0`.
- `CPP:474-476` only non-null percentiles enter `pctVals`; `CPP:488-490` `order_percentile` B, C and `A_chosen` through
  `meanOr0`. With every A `auto log` failing, `A_chosen` is written as 0.
- `CPP:480-484` evaluations: a missing `evaluations` field becomes 0.0 before averaging; `CPP:492` `evaluations_used.A`
  through `meanOr0`.
- `meanOr0` exists only in this file at 3190b5597 (`git grep meanOr0`).

**Proposed change.**
1. Replace `meanOr0` with a helper that returns JSON null when the input is empty, and add a sibling count field
   (for example `n` per arm) next to each mean so a reader sees how many values went in.
2. In the summary, an arm with no values gets `status: "no_source"` and a reason, as `diversity` already does
   (`CPP:495-496`), instead of a number.
3. A missing `evaluations` field is skipped, not counted as 0.
4. Frozen v1 output is not rewritten; the change ships in the new E31 version of P2 (or under its own id if the lead
   prefers to keep tool and entry apart). The entry text of the new version states the rule.

**Acceptance tests (synthetic run folders only).**
- C1: planted run where every A cell has `order_percentile: null`: summary `order_percentile.A_chosen` is null with
  `n: 0` and `status: "no_source"`; no 0 appears.
- C2: planted run with A percentiles {0.2, 0.4}: `A_chosen` is 0.3 with `n: 2` (unchanged mean).
- C3: planted run where one arm has no ok cells: its `relations_pass` and `duplicate_flags_per_album` are null with
  `n: 0`.
- C4: planted run where an A cell lacks `evaluations`: it is left out of the mean, not counted as 0.
- C5: a planted run whose value is truly 0.0 (all relations fail) still writes 0.0 with `n > 0`, so a real zero and
  no source stay distinct.
- C6: `research.r6_e31` passes; manifests and schema checks updated for the new fields.

**Suggested placement.** With P2's new E31 version (same Round 8 id), or a small separate evidence-tool id. Size about
1 h.

## 4. Search for other instances

- `git grep -n log_run 3190b5597 -- scripts/experiments`: one hit, PY:75.
- `auto log` calls in scripts/experiments: PY:75 and `e29/analysis.py:27`. E29 passes `env["result"]["run"]` from
  `auto run` (a run number) and checks the exit; it is correct (matches §49).
- E32 calls `auto album` (`e32/analysis.py:100-102`) but never `auto log`; no instance.
- `scripts/experiments/studio.py:821-823` is the generic `auto_log` wrapper with a `run` argument; it passes what the
  caller gives and is not a fault by itself. After P1 it should gain the `album_run` argument.
- `scripts/experiments/README.md:87` describes E31 as reading "A's sequence percentile from `auto log`"; the P2 version
  should update this line.
- No other `meanOr0`-style empty-to-zero mean helper in tools/ or src/ at 3190b5597 (`tools/ledger/commands.cpp:95`
  `pyIntOr0` is a ledger field reader, not a mean, and out of scope).

No third proposal is needed.
