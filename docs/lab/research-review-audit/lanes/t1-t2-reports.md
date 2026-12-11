# T1 and T2 reports (RP-210): shells, filled after T6

Status: **shell, no result read**. Doc-only research record, 2026-12-10 (EST). Spec: `specs/rp-210-t1-t2-reports/`.
Both studies are MIDI-lane exploratory studies, **not evidence**; nothing here is pooled with RC1, with the other
study or with any other lane, and no quality or listening claim is made.

## Header

- Analysis plan: `lanes/t1-t2-analysis-plan.md`, commit ____, sha256 ____ (recorded before any released file is opened).
- Protocol: `midi-lane-studies-protocol.md`, sha256 9c4900dd6ee236739f3c92391cf28d96c96c69369e1b3051eb0f4ac7170cb24f.
- T6 release record: ____ (path, commit). Rulings referenced by the plan: ____ (filled by the research lead).
- Filled on: ____ (EST) by ____. RT reviewer: ____ (wrote neither report nor the plan).

Every figure slot below names its source as "source: <released file>, <field>". A slot whose file is not released reads
"not released".

## T1. MIDI lane exploratory study T1, engineering share; not evidence

### T1.1 Released files (MIDI lane exploratory study T1, engineering share; not evidence)

| Role | Path | sha256 | Release record line |
|---|---|---|---|
| seed-2 half bench result | ____ | ____ | ____ |
| seed-2 half cells | ____ | ____ | ____ |
| seed-2 half wire log | ____ | ____ | ____ |
| seed-3 half bench result | ____ | ____ | ____ |
| seed-3 half cells | ____ | ____ | ____ |
| seed-3 half wire log | ____ | ____ | ____ |
| kept songs index.csv | ____ | ____ | ____ |

Halves completed: ____ (source: release record). Cut: ____.

### T1.2 Paired table (MIDI lane exploratory study T1, engineering share; not evidence)

| | direct ok | direct not ok | total |
|---|---|---|---|
| tools ok | e = ____ | f = ____ | ____ |
| tools not ok | g = ____ | h = ____ | ____ |
| total | ____ | ____ | n pairs = ____ |

source: cells files (T1.1), field `status` per (prompt, seed, arm) (plan T1-R3); complete pairs only.

### T1.3 Primary (MIDI lane exploratory study T1, engineering share; not evidence)

| Figure | Value | Source |
|---|---|---|
| Paired difference, tools minus direct | ____ | T1.2 |
| 90% interval, method 10 (z = 1.644854) | ____ | T1.2; plan §6 code |
| 90% interval, method 8 (sensitivity) | ____ | T1.2; plan §6 code |
| Sensitivity: refused cells counted as not accepted, method 10 | ____ | cells files, attempts |

### T1.4 Decision rules (MIDI lane exploratory study T1, engineering share; not evidence)

| Rule | Threshold | Value | Holds? | Source |
|---|---|---|---|---|
| (a) loop_limit cells, tools arm | <= 3 of 60 (scaled, plan T1-R7) | ____ | ____ | cells, field `error` |
| (b) point >= 0 and lower bound > -0.10 | method 10 | ____ | ____ | T1.3 |
| (c) tools USD per accepted <= 2 x direct | billed USD | ____ | ____ | wire logs; T1.2 |

Verdict sentence (plan T1-R10): ____.

### T1.5 Secondaries, cost, exclusions (MIDI lane exploratory study T1, engineering share; not evidence)

| Figure | tools | direct | Source |
|---|---|---|---|
| Cells run | ____ | ____ | cells |
| loop_limit cells | ____ | n/a | cells, `error` |
| Provider calls per cell (mean) | ____ | ____ | cells / result |
| Repair turns per cell (mean) | ____ | ____ | cells, `repairs` |
| Billed USD | ____ | ____ | wire logs |
| Booked worst case of 0-token refusals (not billed) | ____ | ____ | wire logs, attempts |
| USD per accepted cell | ____ | ____ | wire logs; T1.2 |

Exclusions and missing pairs (each with its class from plan §5): ____ (source: cells files and attempt records, T1.1).
Operational events (0-token refusals, attempts, key switches): ____ (source: wire logs and attempt records, T1.1).

### T1.6 Differences from the working note t1-report.md (MIDI lane exploratory study T1, engineering share; not evidence)

| Item | Working note | This report | Reason |
|---|---|---|---|
| ____ | ____ | ____ | ____ |

## T2. unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence

### T2.1 Released files (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

| Role | Path | sha256 | Release record line |
|---|---|---|---|
| per-song result.json (96 rows; attempt folder per row) | ____ (list) | ____ | ____ |
| per-song wire logs | ____ | ____ | ____ |
| t2run.sh log (start/end per song, preceding MIDI batch) | ____ | ____ | ____ |
| kept songs index.csv | ____ | ____ | ____ |
| field map (lead, file:line), accepted on ____ | ____ | ____ | ____ |

### T2.2 Blocks (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

| Figure | Value | Source |
|---|---|---|
| Rows run / 96 | ____ | result.json list |
| Complete blocks n / 24 | ____ | plan T2-R5 |
| Incomplete blocks (listed) | ____ | plan T2-R5, T2-R15 |
| Blocks with an undefined f (listed; out of tokens estimand only) | ____ | plan T2-R4 |

### T2.3 Per cell over complete blocks (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

| Cell | songs | mean f | loop_limit hits per song | approved proposals per song | completed songs | `budget.tokens` refusals | reduced caps | billed USD per song | wall time per song |
|---|---|---|---|---|---|---|---|---|---|
| (400, 4) baseline | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ |
| (400, 8) | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ |
| (1500, 4) | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ |
| (1500, 8) | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ | ____ |

source: result.json fields per the accepted field map (T2.1); all-row counts beside in T2.6.

### T2.4 Estimands (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

| Estimand | Point | 90% bootstrap (nearest rank) | resamples used | Excludes 0 favourably? |
|---|---|---|---|---|
| Tokens effect (failure, 400 minus 1500) | ____ | ____ | ____ | ____ |
| Turns effect on loop_limit hits (4 minus 8) | ____ | ____ | ____ | ____ |
| Turns effect on approvals (8 minus 4) | ____ | ____ | ____ | ____ |

source: T2.3 inputs; plan §6.1 code (sha256 930d8ca5…4473), seed 20261209, 10,000 resamples.

### T2.5 Decision rules (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

| Rule | Threshold | Value | Holds? |
|---|---|---|---|
| Mean f at 1500 | <= 0.30 | ____ | ____ |
| Tokens lower bound | > 0 | ____ | ____ |
| Completed songs at 1500 vs 400 | >= 400 minus floor(2n/24) | ____ | ____ |
| Mean billed USD per song at 1500 | <= 2 x at 400 | ____ | ____ |
| Tokens positive | all four | | ____ |
| Turns positive | both turns intervals exclude 0 favourably | ____ | ____ |

k* for later optimised-build songs (protocol §4): ____ (8 if turns positive, else 4).

### T2.6 Cost, exclusions, operational events (unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence)

- Billed USD total and per cell: ____ (source: wire logs). Booked worst case of 0-token refusals, not billed: ____.
- All-row counts (including incomplete blocks): ____ (source: result.json list, T2.1).
- Songs stopped by cap, key refusal, reserve 100.00 or the 22:30 time stop (listed): ____ (source: t2run.sh log, T2.1).
- Failures after tokens (plan T2-R6), listed: ____ (source: result.json, field map, T2.1).
- `budget.tokens` refusals or reduced caps in the 400 cells (expected 0 at 32768): ____ (source: result.json, field map, T2.1).

## RT. Non-writer review (after both reports are filled)

| Item | Verdict | Citation |
|---|---|---|
| RT-1 released file trace | ____ | ____ |
| RT-2 lane labels | ____ | ____ |
| RT-3 rules as pre-registered | ____ | ____ |
| RT-4 exclusions listed | ____ | ____ |
| RT-5 interval and bootstrap methods | ____ | ____ |
| RT-6 decision-rule verdicts | ____ | ____ |
| RT-7 billed vs booked cost | ____ | ____ |
| RT-8 no pooling | ____ | ____ |
| RT-9 no quality or listening claim | ____ | ____ |
| RT-10 working-note differences; field map accepted first | ____ | ____ |

Overall: ____ (PASS only when RT-1..RT-10 all PASS).
