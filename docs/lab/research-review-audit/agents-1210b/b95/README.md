# B95: analysis prep for T1b, RR and protocol O (outcome-blind, 2026-12-10)

Research doc-only agent, analysis-prep lane. Nothing under C:/GIT/MidiGenesis-out was opened; no build, binary, token,
paid call or commit. Rulings were read only by line range: §47, §52, §58, §61-§64, §70, §73-§77 (§27, §55 and §34 not
read). Code facts are from 3190b5597 (`git show`). Protocol shas (research/paper working tree, 2026-12-10):

| Protocol | sha256 |
|---|---|
| t1b-protocol.md | d63e947c6dd370d4641f4b7af51435263329e42c8294d67155620a71cf1d4b41 |
| rr-replication-protocol.md | 262284573a3d2e335c743b432a34d7d57c9c02065fd7f619473846d16c4972bd |
| midi-frozen-vs-optimised-draft.md (protocol O) | febea772db7773e2b74513e7fb69deaa048ae410841d01011144868ae2998ee9 |

## Files

| File | What |
|---|---|
| t1b-plan.md | T1b: inputs, fields (process vs outcome), estimand, L2 segment pooling (§74, §76, §77), §70 columns, missing data, blank tables |
| rr-plan.md | RR: RR-1a/RR-1b pooled as RR-1 (§52, §58), final folder only (§62), RR-1a attempt 1 (§75), §70 columns, blank tables |
| o-plan.md | O: F vs O primary, O vs O-min T0 pilot (§47), cap priority (§61, §63), parallel lane (§64), §70 columns, blank tables |
| check_t1b.py | structure check, one T1b line's cells.jsonl |
| check_rr.py | structure check, RR bench lines; `--pair-check` for RR-1a + RR-1b |
| check_o.py | structure check, O process extracts (f-rows.jsonl, o-rows.jsonl) |
| make_fixtures.py | writes the synthetic fixtures under fixtures/ |
| run_tests.py | runs 31 fixture cases; all pass (`31/31 cases pass`) |

All scripts: Python 3.12, `python -I`, standard library only. The checkers verify structure only and never print status
or completion counts. Exit 0 pass, 1 structure failure, 2 usage.

```
python -I make_fixtures.py
python -I run_tests.py
python -I check_t1b.py --line L2 <T1b>/L2/cells.jsonl [--notrun notrun.jsonl]
python -I check_rr.py --line RR-1a <RR>/RR-1a/cells.jsonl
python -I check_rr.py --pair-check <RR>/RR-1a/cells.jsonl <RR>/RR-1b/cells.jsonl
python -I check_o.py --f f-rows.jsonl --o o-rows.jsonl
```

## Not-run record (T1b, RR), one JSON object per line

`{"arm": "claude-tools", "prompt": "P021", "seed": 4, "reason": "not run (budget)"}`. Reasons: `not run (budget)`,
`not run (cap)`, `not run (time)`. A reason that mentions a lock or "blocked" is refused: a run-lock block is
operational and never a not_run (§77).

## O extract schema (built by the analyst from process fields, before any outcome is tabulated)

One JSON object per row; `f-rows.jsonl` has the 40 F rows (from M3-run.log per-brief lines and M3 result.json),
`o-rows.jsonl` the 80 O and O-min rows in order-file order (6411c6e3).

| Field | Type | Source |
|---|---|---|
| `row` | int 1..80 (O, O-min only) | order file |
| `arm` | "F", "O", "O-min" | order file / M3 |
| `brief`, `seed` | string, 4 or 5 | order file |
| `position` | "first" or "second" (O, O-min only) | order file |
| `state` | "ran" or "missing" | run log |
| `rc` | int on ran rows, null on missing | run log (F: M3-run.log per-brief lines) |
| `missing_reason` | null, or one of: O and O-min `cap stop`, `lane-cap stop`, `time stop`, `not run (budget)`, `all keys refused`; O-min also `cap priority for O`, `o-min closed: S2 unreadable`; F `operational: billing refusal` | run log, §61, §63 |
| `folder` | final folder (never a copy) | run log |
| `billed_usd` | S2 - S (O, O-min ran rows) | run log, §61 |
| `complete` | filled only in the analysis step, never read by the checker | result.json `final.committed`, songs index |

## Points for research before the read

1. Plans rely on b4 Part 0 defaults in places (marked "[b4 default, confirm §34]"). §34 ruled on b4 but was outside this
   agent's read list; confirm each against §34.
2. Whether bench (T1b, RR-1/2/4) has any role fallback path is a lead fact still owed (b81 §2.7); until then the bench
   `trunc_roles_lower` column reads "n/a (bench)".
3. At 3190b5597 a bench cell refused before any request is not written to cells.jsonl (real_validation.cpp:2380-2384),
   and a resume skips written keys (:2347-2369). So a duplicate key in a final cells.jsonl is a structure fault, and a
   key-switch rerun appears as one row.
4. The O extract needs the lead's confirmation of the exact run-log reason strings, so the checker's allowed list can
   be matched to them before use.
5. Disclosures: b4 quotes the T1b L1 aggregate (§27) and protocol O's O1 gives F's rc counts; both were seen in those
   files. t1-report.md (T1's published result) was read for RR's beside-T1 row. Nothing here was chosen because of them.
