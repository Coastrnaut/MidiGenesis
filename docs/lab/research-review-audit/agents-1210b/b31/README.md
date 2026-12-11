# b31: paired-binary analysis script for T1b and RR-1

Research doc-only agent, 2026-12-10 (about 11:45 EST). Exploratory MIDI-lane studies; not evidence.
Outcome-blind: no MidiGenesis-out file was opened. The tests use synthetic cells.jsonl files only.

## Files

| File | sha256 | What |
|---|---|---|
| newcombe.py | 9088cc4bb92339cfbdc5761a4355dd48032c15a71efbe65f7ad04953bba17c25 | Newcombe 1998 method 10 (true, continuity-corrected phi) and method 8 (plain phi) |
| paired_analysis.py | 95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3 | reads cells.jsonl, G2 dedupe, G3/G4 classes, paired 2x2, intervals, frozen rules, b4 shells as markdown + JSON |
| test_newcombe.py | 2eeb4700c3075eb8bba4007742f8e58ebb2f7f4bea1e65412ab956526eff77bc | section 36 goldens and Table III cross-check |
| test_paired_analysis.py | 9c72c9f40f7e556742629de5c8776d9ea3318d2f74a8cae501321f494881c50f | planted synthetic runs |

Python standard library only. Run everything with `python -I -B` (no bytecode cache written next to the files).

## Usage

```
python -I -B paired_analysis.py t1b --line L1=<T1b>/L1 --line L2=<T1b>/L2 ... --line L6=<T1b>/L6 \
    --billed L1=<wire-log USD> ... --billed L6=<USD> [--booked L1=<USD> ...] --md t1b.md --json t1b.json

python -I -B paired_analysis.py rr1 --line RR-1=<OS>/RR-1 [--t1-line T1=<T1-s2> --t1-line T1=<T1-s3>] \
    [--billed RR-1=<USD>] [--billed RR-1:claude-tools=<USD> --billed RR-1:claude-direct-mgl=<USD>] --md rr1.md --json rr1.json
```

- `--line NAME=PATH`: PATH is a line folder (its cells.jsonl is read) or a cells.jsonl. A name may repeat; the files are
  read in the order given. A T1b line that is not given counts as not run (cut study). Line settings (effort, seed,
  limit) come from t1b-protocol.md section 3.
- `--billed`: billed USD from the wire log or result.json `wire_log_totals.charged_usd`. This is the only G5 cost
  source (rulings 45). If a medium line has no `--billed` value, rule (c) is "not estimable: billed USD not given",
  fails, and the verdict is "not estimable at 12: billed USD not given" (rulings 45 addendum). The cells.jsonl `usd` ratio is always shown beside it, as a sensitivity row labelled "not G5" (rulings 20.2:
  that field is cumulative across resumed lines). The same applies to RR-1's per-arm cost
  (`--billed RR-1:<arm>=USD`).
- rr1 without `--t1-line` uses T1's published table (34, 20, 1, 5) from t1-report.md for the T1 row and the pooled row.

## What the script does (rules applied)

- **Fields read:** arm, prompt, seed, status, error, repairs, requests, tool_calls, usd, input_tokens, output_tokens
  (field names from `cellJson` in comparative_benchmark.cpp at 3190b5597, lines 820-849). Every other field is dropped
  at read time.
- **G2 dedupe:** key (line, arm, prompt, seed). The cell is its last attempt that reached the model
  (input + output tokens > 0); if no attempt did, its last attempt (operational missingness). Superseded attempts are
  listed and counted as "billing reruns".
- **Classes:** accepted = `status == "ok"` (A1). cap (G4) = error code `budget.*`, `real.cap`, `real.combined_cap` or
  `consent.max_*`. refused (G3) = 0 tokens, or 0 output tokens with a code that is not a model outcome (`response.*`,
  `tool.*`, `bench.real.*`, `mgl.*`, `provider.refusal`, `provider.max_tokens`). Everything else is failed (an outcome).
  cap and refused cells leave the primary; the sensitivity row counts them as not accepted. A pair with a side not run
  is missing in both.
- **Out-of-protocol records** (wrong arm, seed or prompt outside P001-P030) are listed and dropped.
- **Intervals:** Newcombe method 10 (rulings 36) at 90%, z = 1.644854; method 8 beside it as the sensitivity row.
- **T1b:** pairs (prompt, seed) across @12 and @6 lines per effort; difference @12 - @6. Rule (a): `tool.loop_limit`
  among @12 medium cells that reached the model, threshold 3 when at least 60 ran, else floor(5% of those run) (T1b-1).
  If no @12 medium cell reached the model, the verdict is "not estimable at 12" with the reason (record count and
  lines run), not a vacuous pass of (a) (rulings 45).
  Rule (b): estimate >= 0 and method-10 lower > -0.05. Rule (c): billed USD per accepted at 12 / at 6 over all run
  medium cells of L2+L3 and L1+L4, <= 1.25; 0 accepted or a missing billed value gives "not estimable" and (c) fails
  (the reason is added to the verdict; the 9 rule is used only when the ratio was computed). Rows beside it: cells.jsonl
  usd (sensitivity, not G5) and complete pairs only (T1b-2). Verdict words as in t1b-protocol.md section 6, including the high-replicate addition
  and the 9 rule. Failure codes are the error up to ':', with the first mgl diagnostic code added for invalid plans.
- **RR-1:** pairs (prompt, seed), seeds 31 and 32 (C2); tools - direct. Verdict: "T1 replicated" only when the
  method-10 lower bound is > 0, else "not replicated" (also when nothing is estimable). T1 row shows the recomputed
  method-10 (0.203371, 0.422641) and method-8 values (rulings 36.3). Pooled T1 + RR-1 table with intervals,
  descriptive, no verdict. T1's (a)-(c) reported as values only (b4 RR-b).
- **Not covered:** T2 and protocol O analyses, the RR arm-sample analysis (RR-2..RR-5, waits for T6), and the process
  fields that are not in cells.jsonl (times, rc, S/W/C, key switches, re-hash logs); those come from the run logs.

## Interpretation choices (rulings 45: 1-3 accepted, 4 replaced)

1. "Reached the model" (G2) is input + output tokens > 0, as cells.jsonl has no answer flag.
2. A cell that was sent but got no answer (input tokens > 0, output tokens 0, a provider or transport code) is
   provider-refused under G3. A provider failure after output tokens is an outcome (G3: "failures after an answer are
   outcomes"); a `budget.*` stop after tokens is G4 missingness.
3. Rule (a) counts "cells run" as @12 medium cells that reached the model, so 0-token refused cells lower the
   denominator.
4. Replaced by rulings 45: if no @12 medium cell reached the model, the verdict is "not estimable at 12" with the
   reason.

## Test output (2026-12-10 11:47 EST, after the rulings 45 addendum)

```
$ python -I -B test_newcombe.py
test_computed_six_digits ... ok
test_correction_floors_at_zero ... ok
test_empty_table_not_estimable ... ok
test_exact_six_digits ... ok
test_margin_zero_gives_phi_zero ... ok
test_negative_phi_used_as_computed ... ok
test_t1_phi ... ok
test_table_iii_four_digits ... ok
Ran 8 tests ... OK

$ python -I -B test_paired_analysis.py
test_classes (Classify) ... ok
test_empty_direct_arm (RR1) ... ok
test_replicated_and_pooled (RR1) ... ok
test_t1_from_cells (RR1) ... ok
test_cost_fails_only (T1b) ... ok
test_cut_study_lines_not_run (T1b) ... ok
test_high_replicate_negative (T1b) ... ok
test_no_12_cell_reached_model (T1b) ... ok
test_no_billed_cost_not_estimable (T1b) ... ok
test_planted_tables_and_default_change (T1b) ... ok
test_still_binding (T1b) ... ok
Ran 11 tests ... OK
```

## Goldens (95% unless stated; all pass)

| e, f, g, h | method 10 | method 8 | Table III printed m10 / m8 |
|---|---|---|---|
| 20, 12, 2, 16 | 0.056156, 0.329207 | 0.061805, 0.324162 | 0.0562, 0.3292 / 0.0618, 0.3242 |
| 34, 20, 1, 5 (T1, 90%) | 0.203371, 0.422641 | 0.207473, 0.419933 | (t1-report printed 0.208, 0.420 = m8) |
| 35, 14, 0, 1 | 0.146074, 0.417462 | 0.157320, 0.414872 | 0.1461, 0.4175 / 0.1573, 0.4149 |
| 1, 98, 0, 1 | 0.917087, 0.991643 | 0.917406, 0.991584 | 0.9171, 0.9916 / 0.9174, 0.9916 |
| 27, 0, 0, 27 | -0.035070, 0.035070 | 0.000000, 0.000000 | -0.0351, 0.0351 / 0.0, 0.0 |
| 54, 0, 0, 0 (margin zero) | -0.066414, 0.066414 | same | -0.0664, 0.0664 |
| 0, 30, 0, 0 (margin zero) | 0.839468, 1.000000 | same | 0.8395, 1.0 |
| 2, 97, 1, 0 (phi -0.571489) | 0.872116, 0.985366 | same | 0.8721, 0.9854 |

## Synthetic planted runs (test_paired_analysis.py)

- **T1b medium:** planted complete table (@12 first) 20/12/2/16, plus 5 pairs with a 0-token refused @12 cell (each
  written as two 0-token attempts), 3 pairs with a `budget.cost` @6 cell, 2 pairs whose L3 cells were never run, one
  0-token attempt before a real one (L2, L4), one later 0-token attempt after a real one (L1, must not replace it),
  and one out-of-protocol L1 record (seed 5). Recovered: primary [20, 12, 2, 16], sensitivity [20, 15, 7, 16],
  8 excluded, 2 missing, rule (a) 2 of threshold 2 (53 run), (c) 35 vs 29 accepted, verdict "12 supports a default
  change". High: empty L6 gives "not estimable".
- **Verdict branches:** a third @12 loop_limit gives "12 still binding"; billed 8 + 8 at @12 gives "no gain per USD
  shown at 12" plus "12 not cost-effective; 9 untested"; a high table 10/0/10/10 adds "not supported at high effort;
  the default stays 6"; L1+L2 only gives lines L3-L6 not run and 30 pairs.
- **Rulings 45 cases:** L1+L4 only, and L1+L4 with an L2 of 30 zero-token records, both give "not estimable at 12"
  with the reason. No `--billed` (or L3 missing from `--billed`) gives (c) "not estimable: billed USD not given" (fails, no 9 rule),
  the verdict "not estimable at 12: billed USD not given", and the cells.jsonl
  sensitivity ratio (0.3 x 53 / 35) / (0.3 x 60 / 29) = 0.731905.
- **RR-1:** planted 30/18/2/8 with 2 refused direct cells and one billing rerun: "T1 replicated", pooled
  [64, 38, 3, 13]; T1 rebuilt from planted cells gives (34, 20, 1, 5) and 0.203371 to 0.422641; an empty direct arm
  gives 60 missing pairs, no interval and "not replicated".
