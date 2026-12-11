# Fill runbook: closeout shells, RP-031 v2 report and T1/T2 reports, after the lanes end

Written 2026-12-11 (EST), before any slot of any shell was filled. Doc-only research record, new file; no existing file
is edited. This runbook is a procedure: it adds no rule, threshold or class. Where it and a governing note differ, the
governing note wins and the filler records the difference in the trace row. `docs/lab/paper/v2/rc1-operational-rules.md`
(the "rules file") governs over closeouts notes 001-003, RP-031 R-3 and T1/T2 deviations 210-8 and 002-6 where they
differ; the filler cites the rules file item by number and does not restate it.

- Exposure statement: the writer did not open rulings-2026-12-10.md, anything under `steer13/`, any cells file,
  result.json, wire log, checkpoint, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run folder or output,
  and asked git for no commit subject. No held-out path was opened, listed or searched. Nothing was built, run or sent;
  no token; 0 USD.
- Inputs (all read at research/paper HEAD): `lanes/exploratory-closeouts.md` and its notes 001, 002 and 003;
  `lanes/waiting-steps-2-5.md` and `lanes/waiting-steps-lead-confirmations.md`; `docs/lab/paper/v2/rp031-report-v2.md`;
  `rp-031/fill-record.md`, its notes 001, 002 and 003 and `rp-031/skeleton-v2-record.md`; `lanes/t1-t2-analysis-plan.md`
  with deviations 001-003; `lanes/t1-t2-reports.md` with notes 001-002.
- Short names used below: "shared rules" = closeouts note 001 §1 as amended by note 002 §1 and note 003;
  "§1.1" rounding, "§1.2" the seven classes, "§1.3" lead facts, "§1.6" reached the model, "§1.7" class 2 and the fix
  note, "§1.8" waiting steps. "Field line" = the dated R-4 field line of `waiting-steps-2-5.md` step 2c, confirmed by
  the lead. All paths are under `docs/lab/research-review-audit/` unless they start with `docs/` or are run-folder
  patterns such as `<run folder>/wire.jsonl`.
- Rounding everywhere: all sums, means, medians and ratios are computed from unrounded per-cell values (wall time in
  milliseconds from the `utc` values). Each shown value is rounded once, at the end, by shared §1.1 (half away from
  zero; a tool's own rounding is not used). Every threshold and verdict is judged on the unrounded value (§1.1 item 1).
  The "Rounding" columns below give the shown precision only.
- Hash wording: "sha256 of the blob bytes" means `git show <commit>:<path>` piped to `sha256sum` (64 hex characters).
  It is not `git hash-object` (a 40-character SHA-1).

## 0. Before you start (once, by the filler)

1. Confirm you may read: T6 (or the lane's ENDED reference for a closeout) exists as a committed lead fact under §1.3.
   No value file is opened before this. Closeouts are filled one lane at a time, each after its own ENDED reference.
2. Read nothing whose path contains "holdout". In every search, skip such folders first. If a released file list names
   one, stop (stop condition S1).
3. Open `fill-log` lines in the trace record you are filling (see §8 for the line format). Every file you open for a
   value gets one "values first seen at" line, written before you read any value in it.
4. Waiting steps (§1.8): for each step 1-5 record its file's last commit hash and commit time EST (git hash and time
   only, no subject). Step 1 is `rp-031/fill-record-deviation-003.md`; steps 2-5 are `lanes/waiting-steps-2-5.md` with
   `lanes/waiting-steps-lead-confirmations.md`. A step counts only if committed before Fri 2026-12-11 06:00 EST or T6,
   whichever came first; a missed step uses its §1.8 fallback, with no later choice.
5. Check that every item of §0.1 that the report needs is committed as a lead fact. A missing item is not estimated:
   its slot reads "unknown (lead: no checkable citation)" (S8).

### 0.1 Lead facts needed before fill

These facts come only from the lead (§1.3). The filler copies them, never computes them, and cites the commit holding
each line. One line per fact, in this exact format (times EST to the minute; `<source>` is a file:line or log line the
lead cites):

- Lane or segment start and end (used by: closeouts §1a, O, P5, P2 (per batch), L2):
  `lead fact | <lane> <segment or "whole"> | start <YYYY-MM-DD HH:MM> EST | end <YYYY-MM-DD HH:MM> EST | ENDED reference <citation> | source <source>`
- Pause of any kind (host reboot, alarm, PAUSE marker, quiet window, planned pause) (used by: every closeout it affects; rules file §1):
  `lead fact | <lane> | pause <reason> | stop <YYYY-MM-DD HH:MM> EST | resume <YYYY-MM-DD HH:MM> EST | ruling <reference> | source <source>`
- Key used and key-switch events (used by: closeouts §1a, attempts row (L-5), T1.5 operational events):
  `lead fact | <lane> <segment> | key <n> from <YYYY-MM-DD HH:MM> EST | switch from key <n> to key <m> at <YYYY-MM-DD HH:MM> EST, reason <spend refusal or other> | source <source>`
- Reboot-cancelled or spend-refused attempt (used by: §3.4 labels; rules file §2, §3, §5):
  `lead fact | <cell id> | attempt <n> | <cancelled (host reboot) or spend refusal> at <YYYY-MM-DD HH:MM> EST | own output on disk <yes or no> | record attempt <n> | ruling <reference> | source <source>`
- Contention (the other lane's line logged per row) (used by: O):
  `lead fact | O row <n> | other lane <id> line <id> running <yes or no> | source <source>`
- R, N_O, Cmax logs; C per row (used by: O; P2 "C at batch 03 start"):
  `lead fact | <lane> | <R or N_O or Cmax or C> = <value as logged> | at <YYYY-MM-DD HH:MM> EST | source <source>`
- Lane texts not in this repository (protocol, driver, wrapper, test, order, brief, run-script files) (used by: U-1 row of §2.1):
  `lead fact | <lane> | <role> <path> | repo <name> commit <hash> | sha256 <64 hex> | line count <n or n/a> | source <source>`
- ENDED and reconciliation references; deviation items; labels; owner words (used by: closeouts O, P5, P2):
  `lead fact | <lane> | <ENDED or reconciliation or deviation item <n> or label or owner words> | "<text as written>" | at <YYYY-MM-DD HH:MM> EST | source <source>`
- Run-lock blocked events; segment P-ranges and boundaries (used by: L2):
  `lead fact | L2 | <run-lock blocked or segment <id> P<a>-P<b>> | at <YYYY-MM-DD HH:MM> EST | source <source>`
- P5 retries, role outcomes, fallback counts, MG-1101 probe (used by: P5):
  `lead fact | P5 <arm> | <field> = <value as logged> | source <source>`
- T2 field map at 8555d5e46 (used by: T2.1 and every T2 column):
  `lead fact | T2 field map | <slot> = <result.json field> at <file:line at 8555d5e46> | accepted <YYYY-MM-DD HH:MM> EST`, committed before any T2 result.json is opened
- Result.json fields outside the field line (used by: §3.3, §3.5):
  `lead fact | field | <name> | <file:line at 3190b5597 or 8555d5e46> | <YYYY-MM-DD HH:MM> EST`, committed before the first result.json is opened
- T1/T2 header: T6 release record, rulings, filled-on, RT reviewer (used by: T1/T2 header lines 11-12):
  `lead fact | T1/T2 header | T6 release record <path> at <commit> | rulings <references, research lead> | filled on <YYYY-MM-DD HH:MM> EST by <filler> | RT reviewer <name>`
- T1 halves completed and cut (used by: T1.5 header):
  `lead fact | T1 | halves completed <n> | cut <text> | source release record <path> at <commit>`

## 1. Order of work (fixed)

Work in this order for every report. Do not start a later phase on a report until the earlier phase of that report is
written and its check is signed.

| Phase | What | Why first |
|---|---|---|
| P1 Pins | re-hash every governing text, the skeleton, the method-8 pins, the binaries (lead fact) and every released file; write the header and pin lines | a value from an unpinned file is not usable |
| P2 Counts | attempts, the class of each attempt and cell, the balance line, sends, tokens | USD and latency use the cell sets these define |
| P3 USD | billed, booked, mean and max per cell, medians, ranges | needs the "reached the model" set from P2 |
| P4 Latency | wall time, timeout and cancel counts | needs the record attempt from P2 |
| P5 Analyses | the registered analyses, from the named analysis files only | needs P2-P4 inputs; never run before them |
| P6 Wording and review | label check, wording check, non-writer check | last |

## 2. Phase P1: re-hash and pin

### 2.1 Governing texts and skeletons

| Item | Expected value | Source of the value | How to re-hash |
|---|---|---|---|
| RP-031 skeleton `docs/lab/paper/v2/rp031-report-v2.md` | 9f65d7524fa9ee6be18ab203e6f3832f9577f2d6e7ccddccd5c3ee56e24f5eb7, 324 empty cells | `rp-031/fill-record-deviation-003.md`; `rp-031/skeleton-v2-record.md` §3-4 | `git show HEAD:<path>` piped to `sha256sum` |
| RP-031 registered texts | protocol f84834c5..., supplement cbab5b65..., command file 855b2894... | `rp-031/fill-record.md` §1 | same |
| Method-8 pins | stats.py b037dabb..., experiment_stats_proportion.cpp 01b08b87..., midigenesis_ws.exe 5d935f57... | `rp-031/fill-record.md` §3 | `git show 3190b5597:<path>` piped to `sha256sum`; the exe from the manifest line and a lead fact |
| Closeouts shell `lanes/exploratory-closeouts.md` | blob 20a18cc9...; `{` counts 48, 25, 10, 9, 16 | closeouts note 001 §1.4 | sha256 of the blob bytes (`git show <commit>:<path>` piped to `sha256sum`); count `{` characters per `##` section by hand or with a plain character count |
| T1/T2 shell and its 11 header texts | the commit and sha256 values in `waiting-steps-2-5.md` step 5, lines 1-9, plus lines 10-11 (closeouts note 003 and `check-shell-fixes-002.md`) confirmed by the lead; plus the T6 release record (path, commit), the rulings line (research lead), the filled-on time EST and the RT reviewer name (§0.1 header line) | `waiting-steps-lead-confirmations.md`; §0.1 | sha256 of the blob bytes at the named commit; header items copied |
| R-4 source `tests/tools/real_validation.cpp` at 3190b5597 | dae6b9f5... | field line | `git show 3190b5597:<path>` piped to `sha256sum` |
| Analysis files of each closeout lane (L-3) | the commit and sha256 of each pointer in `waiting-steps-2-5.md` step 3 | lead confirmation of step 3 | sha256 of the blob bytes at the named commit |
| Closeout lane texts (protocol, driver, wrapper, test, order, brief and run-script files the shell names: §1a protocol, driver and wrapper shas; O protocol, wrapper, driver, test and order-file shas; P5 protocol sha, p5-order.txt LF sha, brief paths and sha256; P2 brief files per batch with path, sha256 and line count, the 5-brief re-read and the no-overlap hash check; L2 wrapper mw5.3, t1bseg and its test result, blocked-case fix and run-script shas) | the commit and sha256 of the blob bytes where the file is in this repository; otherwise the §0.1 lane-text line | lead fact (§1.3, §0.1) | copied; for a file in this repository, `git show <commit>:<path>` piped to `sha256sum`; line count by a plain line count |
| T2 field map at 8555d5e46 | the lead's dated field-map line (§0.1), committed before any T2 result.json is opened | lead fact (§1.3) | its commit and sha256 of the blob bytes; without it every T2 column is S5 |

- Rounding: none (hashes are copied in full).
- Feeds: no row class; it gates all of them.
- Second-person check: re-runs each hash and compares character by character; recounts the 324 empty RP-031 cells
  table by table with the hand rule of shared §1.4 (lines starting with `|`, skip separator lines and the
  column-definition tables, count empty or space-only cells).
- Stop: any mismatch is S2.

### 2.2 Released run files

For every file a value will come from (per run folder: `result.json`, `wire.jsonl`, the checkpoint file, `index.csv`,
`cells.jsonl` for bench lines; per lane: the lane ledger or lead log the lead cites):

1. Write the "values first seen at" line (§8) before opening it.
2. Re-hash with `cmake -E sha256sum <file>` (ruled method, RP-031 §5 step 2) and compare with the release record or the
   run's `index.csv`. For RP-031, every file of every run folder is re-checked against its `index.csv` (step 2).
3. Record path, sha256 and the out-repo commit (RP-031) or the lead citation (closeouts) in the trace row.

- Feeds: no row class; gates all.
- Second-person check: re-hashes a sample of at least one file per run folder plus every file behind a T3, T4 or §7
  value, and confirms the "first seen" line is earlier than any trace row that cites that file.
- Stop: mismatch is S3; a file not in the release record is "not released" and is never estimated.

### 2.3 Binary and setting pins per line (closeouts §1a, L2, O, P2, P5; RP-031 §3)

- Binary sha256 and the 46/46 re-hash result: lead fact (§1.3). Never run or hash a frozen binary yourself.
- Before any value of a segmented line is opened, cite for each segment the five settings (binary sha256, model id,
  effort, driver version, key) with file and line (closeouts note 003 n-1). Segments split only as rules file §6 says.
  A setting with no citable source is written "unknown" on the settings line and does not by itself split the line; a
  protocol change alone does not split it either. Record this difference from note 002 §1.5 and note 003 n-1 in the
  trace row.
- Second-person check: each of the five settings has a citation of §1.3 form 1 or 2.

## 3. Phase P2: counts

### 3.1 Join sends to cells

- Aisong folders (RP-031 arm C, C2): one folder is one cell; its `wire.jsonl` is that cell.
- Bench folders (arms A, B, D, var-A; T1; frozen-ring bench lines): wire rows carry no cell id. Read the checkpoint file
  of the same folder; its dispatch rows carry `key` = "<arm>|<prompt>|<seed>#<n>" in the same order as the wire
  dispatch rows. Match the k-th wire dispatch row to the k-th checkpoint dispatch row (lead-confirmed join). A wire
  dispatch row is a line whose `event` is `dispatch`; a checkpoint dispatch row is a line that has a `key` and a
  `request_hash`. Number each list from 1 in file order.
- Saved answers replayed from a checkpoint write no wire row and are not a new attempt.
- Check: the number of wire dispatch rows equals the number of checkpoint dispatch rows in each folder; if not, S4.

### 3.2 Attempts and the record attempt

- Each attempt has its own `--out` folder and its own `wire.jsonl`. List every attempt of every cell: cell id, attempt
  n, key, folder, start EST, class, citation.
- Record attempt, study failures only: the first attempt that produced model output; if none did, the last attempt
  (§1.2; RP-031 R-3; T1/T2 deviation 001 210-8). Under this rule a class 6 first attempt stays the record (002-6).
  Later attempts are listed, never used.
- After an operational stop (host reboot or spend refusal) this rule does not apply: the record attempt is the one
  rules file §5 names, even when attempt 1 holds partial model output; see §3.4. Non-record attempts are handled as
  rules file §5 says.

### 3.3 Classes (the seven row classes)

Assign every attempt one class and every planned cell the class of its record attempt (§1.2):

| Class | Report name | How to tell from the files and lead facts |
|---|---|---|
| 1 | finished | model output, ended rc 0 or rc 3 with a model failure code |
| 2 | operational (rerun) | attempt dispatched nothing or got only a zero-token spend refusal, and the same cell was rerun on the lane's next approved key, or after a dated fix note committed before the rerun (§1.7); or, under rules file §2, §3 and §5, was stopped by a host reboot or spend refusal without its own output on disk and was rerun; attempt class only |
| 3 | not run (funds) | zero-token spend refusal on the lane's last approved key, not rerun |
| 4 | not run (cap) | refused before dispatch by a cap, room or share check, C formula, key-room floor, reserve limit or written ruling; also a same-key rerun with no dated fix note (§1.7; for T1 and T2, plan §5 row 1 governs and §1.7 adds disclosure only, closeouts note 003 n-3) |
| 5 | not run (time) | not started before the Sat 2026-12-12 23:59 EST hard stop or the lane's own time stop |
| 6 | stopped mid-cell | stopped after the first dispatch by a spend refusal, cap or budget code, or dispatched with no result (uncertain); never resent, except the operational reruns of §3.4 (`rc1-operational-rules.md` §2 and §3) |
| 7 | provider-side | provider refused before any answer, or `response_model` differs from the dispatch `model` (C2 mismatch) |

Fields: wire `ok`, `failure_code`, `failure_kind`, `http_status`, `failed_before_sending`, `input_tokens`,
`output_tokens`, `response_model`; dispatch `model`; `refused` rows; `uncertain_not_resent` and `replay_refused`
notices; result.json `wire_log_totals` (`dispatched_without_result`, `refused_by_cap`); the lead's attempt facts.
Fields outside the step 2 field line (result.json `replayed`, `refused`, `real.uncertain`, fallback, exit code, role
results with `ok` false or `stop_reason` max_tokens) are used only once named with file and line in the §0.1
"Result.json fields" line, committed before the first result.json is opened; a field not so named is S5.

"Reached the model" (§1.6): sum `input_tokens` + `output_tokens` over every result row of every attempt of the cell;
above 0 means reached. A request with no usage counts as 0. Counted once per cell.

### 3.4 Operational stops: pauses, host reboots and spend refusals

The rules are those of `docs/lab/paper/v2/rc1-operational-rules.md` (the "rules file"), the single source; this section applies them to
the fill in the same words and adds no rule. Where this section and that file differ, that file governs. The labels
below are filled only from a lead fact under §1.3 that names the pause, reboot or refusal, the time and the attempt;
the filler also cites the ruling reference the lead gives. Without such a fact the attempt is classed by §3.3 alone.

| Label written | Rule (rules file) | Class | USD | Latency |
|---|---|---|---|---|
| operational pause | rules file §1: each host reboot or planned pause gets one line in the closeout of every lane it affects | no class (not an attempt) | no USD or per-row figure is adjusted | reported as wall-clock time only; no time is subtracted from any measure |
| cancelled (host reboot) | rules file §2: attempt 1 of a cell in flight at an unplanned reboot; never scored | listed beside the cell; the cell takes the class of its record attempt (rules file §5) | booked at worst case: `charged_usd` of its result rows plus `worst_usd` of each dispatch with no result ("booked, not billed") | counted in the cancel count and in the latency denominators |
| done check | rules file §2: attempt 1's own output is on disk (a result row plus its out files) | attempt 1 is the record; the cell is not rerun | as recorded | as recorded |
| reboot rerun, attempt 2 | rules file §2: otherwise the cell is rerun once, whole, as the same cell (attempt 2), at the end of its lane, on that lane's key, under the lane's own funds rule | the record attempt (rules file §5); if the lane cannot fund it, the cell is "not run (funds)" | billed and booked as usual, added to the cell's all-attempt totals | wall time is taken from the record attempt |
| spend-refusal rerun, attempt 2 | rules file §3: the refused cell is rerun once, whole, as the same cell (attempt 2), on the lane's next approved key under the per-lane key mapping; that may happen at the end of the lane; never on another lane's key | the record attempt (rules file §5); if the lane has no further approved key, the cell stays recorded and is rerun only if a later approved key is assigned to that lane, otherwise it is "not run (funds)" | billed and booked as usual | wall time is taken from the record attempt |
| attempt 1 after a pause | rules file §4: a planned cell never sent before a pause runs later as an ordinary attempt-1 cell | its own §3.3 class | as usual | as usual |

- Record attempt (rules file §5): after an operational stop, the record is the attempt the done check names: attempt 1 if its
  output is on disk, otherwise attempt 2. Attempt 2 stays the record even when attempt 1 holds partial model output.
  "The first attempt with model output is the record" (§3.2) applies to study failures only. Non-record attempts are
  never scored; their tokens and USD count in the cost totals and the reruns row. A cell is counted once, in one of the
  seven row classes, by its record attempt; a cancelled attempt is listed beside it.
- Segments (rules file §6): a lane is split into segments only when the binary, model, effort, driver or key changes.
- Operational pause line (rules file §1), one per pause, in the closeout of every lane it affects, with no `{`:
  "operational pause: <reason> <stop> to <resume> EST", followed by the §1.3 citation. This covers every pause kind
  (host reboot, alarm, PAUSE marker, quiet window, planned pause), each from its §0.1 pause line.
- Check: every cancelled (host reboot) attempt has its done check recorded, and either is the record or has an
  attempt 2 listed or reads "not run (funds)"; every spend-refusal rerun is on the lane's own next approved key; every
  pause line has both times. A case `rc1-operational-rules.md` does not cover is S6, and so is a cell whose attempt 1
  passed the done check (its own output is on disk) but which was still rerun: which attempt the lead released is then
  unclear.

### 3.5 Count tables

| Report and slot group | Fields and file pattern | Computation in words | Rounding | Feeds classes | Second-person check |
|---|---|---|---|---|---|
| Closeouts §1a "cells planned / sent / reached" (each line or segment); L2 "pooled cells.jsonl rows, distinct cells"; O and P2 "rows planned / sent per arm"; P5 "rows sent per arm" | planned: protocol or order file; sent: cells with at least one wire dispatch row; reached: §1.6; lead facts citing the lane ledger | count cells, not attempts; a rerun cell counts once; for P2, per batch (01, 02, 03) as well as per arm | whole numbers | 1-7 (planned); 1, 6, 7 (sent) | recount planned from the order file and sent from the wire dispatch rows of one line |
| Closeouts §1a "rc classes"; O and P2 "rc 0; rc 3 by failure_code class" | result.json exit code per cell; `failure_code` of the record attempt | count rc 0; group rc 3 by `failure_code`; write "k of n rows sent, per arm"; for P2, per batch (01, 02, 03) as well as per arm; never a rate | whole | 1, 6 | regroup one arm by hand |
| O "O-min rows skipped 'cap priority for O'" | protocol O order file; lead facts citing the driver log | O-min rows skipped for cap priority are class 4 (not run (cap)), counted on their own field row | whole | 4 | each skipped row has its cited log line |
| P5 per-row table and MG-1101 probe row | wire rows; result.json; §0.1 P5 lines | tokens and calls per §3.6, billed and booked per §4, wall time per §5, repairs per §3.6; retries, role outcomes, fallback counts and the MG-1101 probe copied from §0.1 lead facts, never computed | as §3.6, §4, §5 | 1, 6, 7 | recompute one row; copied items match their cited lines |
| Closeouts §1a "provider-refused cells"; O/P2 "refusals; reruns; 429s" | `output_tokens` 0 with a provider or transport `failure_code`; `http_status` 429 | list cell ids; 429s are operational, never a rerun or key switch | whole | 7, 2 | each listed id has a matching wire row |
| Closeouts attempts row "Attempts; attempt-2 reruns; key of each attempt (note 001 L-5)" | attempt folders; lead key facts | list per §3.2, including host-reboot labels | whole | 2 and the record class | every attempt folder appears once |
| Closeouts balance line (L-6) | class of each cell | "Balance: planned n = finished + not run (funds) + not run (cap) + not run (time) + stopped mid-cell + provider-side"; per segment too when the line is per segment | whole | 1, 3, 4, 5, 6, 7 | the sum holds; else "unreconciled, under review", never 0 |
| Closeouts truncated role answers (all lanes; RP-031 T7 C and C2 columns, ruling fcb838c67) | result.json role results with ok false or stop_reason max_tokens | count per line | whole | 1 | recount one line |
| RP-031 §3 provenance (one row per paid command line) | result.json (rc, `replayed`, `refused`, `real.uncertain`, fallback), wire dispatch rows (requests, `model`), result rows (`response_model`), `wire_log_totals.dispatched_without_result`, checkpoint, index.csv, out-repo commit | requests = dispatch rows; requested ids = distinct `model`; served ids = distinct `response_model`; C2 pass only when every id is the pinned model; uncertain = `real.uncertain` + dispatched without result | whole; hashes in full | 7 (C2 fail), 6 (uncertain) | recompute C2 for every line |
| RP-031 §4 attempt ledger | operator log and run notes (lead facts), wire dispatch rows (sent), result.json rc | one row per attempt in time order; class string from §4 mapped by R-3; host-reboot labels as §3.4 | whole; times EST to the minute | all, through R-3 | each attempt has a class and an ITT yes/no consistent with R-3 |
| RP-031 T2 validity, T2b, T4b | T2: cell map (step 5), validate and compile outputs; T2b: class 3-7 per arm; T4b: pairs with either arm in classes 3-6 or 7 | T2 counts per arm; class 7 and non-uncertain class 6 cells in no T2 outcome column (note 002 m-2); T2 "top failure codes" = the three most frequent `failure_code` values of the record attempts of the arm's class 1 failed cells, with counts; T2b per arm; T4b per comparison | whole | T2: 1, 3-6; T2b: 3-7; T4b: 3-7 | per arm: cells = realises + failed + uncertain + not started + (stopped mid-cell - uncertain) + provider-side; else "unreconciled, under review" |
| T1 T1.2 paired table; T1.5 cells run, loop_limit, exclusions, wrong-model line | cells files `status`, `error`; attempts | e, f, g, h over complete pairs; exclusions per deviation 002-3 and 003-1; T1.5 provider calls per cell (mean) = wire dispatch rows / cells run; repair turns per cell (mean) = sum of `repairs` / cells run; "Halves completed" and "Cut" from the §0.1 T1 line (release record) | whole | 1 (primary), 3 and refused-before-answer 7 (sensitivity), 4-6 listed | recount e, f, g, h |
| T2 T2.2 blocks; T2.3 songs, completed, `budget.tokens`, reduced caps | result.json per the accepted field map at 8555d5e46 | complete blocks per T2-R5; counts over rows of complete blocks; T2.2 "undefined f blocks"; T2.3 "mean f", "approved proposals per song", "loop_limit hits per song" and "wall time per song" (§5, shown "mean; median (min to max)", report note 001), each per the accepted field map (§0.1); T2.6 stop reasons by class: a song not started because of the cap or the reserve 100.00 is class 4, because of a key refusal on the lane's last key class 3, because of the 22:30 time stop class 5; a song stopped after its first dispatch by any of them is class 6 | whole; means and wall time as §5 | 1; 3-7 make a block incomplete | recount complete blocks; each T2.6 song has its t2run.sh log line |

### 3.6 Tokens and calls (RP-031 T1; closeouts where the lead gives them)

- Fields: `input_tokens`, `output_tokens`, `cache_read_tokens`, `cache_creation_tokens` from wire result rows; calls =
  wire dispatch rows. Sum over every request of every attempt of the cell (note 002 m-5). For a cell with more than one
  attempt the trace row adds "record attempt: <values>" from the record attempt's own folder.
- Arm D: sum over its 10 plans per brief. Arm R: "n/a (offline arm, sends no request)" (R-7).
- Medians over cells that reached the model (§1.6), by hand from the sorted list (§1.1 item 5); cache shown "read /
  write", each with its own median.
- Repairs: bench cell `repairs` (arms A, B, D); aisong `plan.attempt` in result.json (1 means no repair turn), as the
  lead confirmed; record attempt only.
- Tool-call share: cells with a result row whose `tool_calls` is above 0, out of cells with a dispatch row whose
  `tools_offered` is above 0; "k of n (share)"; arm B always, other arms only if offered, else n/a.
- Rounding: counts whole; medians of an even count may end in .5; share 3 decimals.
- Feeds class 1 (and 6, 7 cells that reached the model).
- Check: second person recomputes the medians for one arm and the tool-call share for arm B.

## 4. Phase P3: USD

| Slot group | Field and file | Computation in words | Rounding | Feeds | Check |
|---|---|---|---|---|---|
| Billed per cell (all reports) | wire result `charged_usd`, `usage_reported` | as rules file §8 defines "billed", over every result row of every attempt of the cell (result rows with `usage_reported` false are not billed; they are listed and go to the booked row) | shown 4 decimals; sums use the unrounded value | 1, 6, 7 | re-add one cell's rows |
| Booked, not billed (closeouts "billed / booked"; RP-031 §4 totals row only; T1.5 and T2.6 "booked, not billed") | wire result `charged_usd`, `usage_reported`; dispatch `worst_usd` and `id` | as rules file §8 defines "booked, not billed", all attempts, including cancelled (host reboot) attempts (rules file §2). A dispatch row has no result when no result row has the same `id`. `refused` rows are not added (nothing was dispatched); they are listed as cap refusals | totals 2 decimals | 2, 3, 6 | each dispatch is matched to a result row by `id`, or counted once in the worst-case part |
| Line or lane total | billed per cell; booked per cell | billed and booked totals shown apart (rules file §8); "line total (sum of segments)" when per segment; for P2, per batch (01, 02, 03) as well, including "line 60.00 + batch 03 booked" | 2 decimals | all sent | billed plus the `charged_usd` part of booked equals result.json `wire_log_totals` sum, or the gap is written "unreconciled, under review" |
| Mean per cell (closeouts L-4) | billed | line billed total (all attempts) / cells that reached the model; per segment as rules file §6 says | 4 decimals | 1, 6, 7 reached | recompute from the per-cell list |
| Max per cell | billed | largest per-cell all-attempt sum; per segment as above | 4 decimals | same | sort check |
| RP-031 T1 charged median, range; §7 cost per cell | billed per cell | median and "min to max" over cells that reached the model; arm D per brief = sum of its 10 plans; arm R pre-filled | 4 decimals | 1, 6, 7 reached | recompute one arm by hand |
| RP-031 §4 totals row | `RV spend-total` output (lead fact), attempt list | attempts, requests sent, charged USD, share spent before and after; booked worst cases labelled | USD 2 decimals; share copied at 6 decimals | all | totals equal the sum of §4 rows |
| Closeouts S, C, W, study spend; P5 sub-cap | lead logs citing the driver | copied, not computed | 6 decimals as logged | none | matches the cited log line |
| Closeout process facts (start/end, pauses of every kind, key-switch events, ENDED and reconciliation references, deviation items, labels, owner words, R, N_O, Cmax, C per row, contention, run-lock events, segment boundaries) | §0.1 lead fact lines | copied, not computed | times EST to the minute; values as logged | none | each copied item matches its cited line |
| Tail alarms (> 6.00) | per-cell billed | list cells above 6.00 with times | 4 decimals | 1, 6 | each listed cell exceeds 6.00 unrounded |
| O + P2 pooled row (L-2) | per arm counts and USD of O and P2 | only when the two lanes are equal on all five settings of rules file §6 (binary, model, effort, driver, key); "k of n rows sent"; else "not computed (settings differ: <names>)" | USD 2 decimals | 1, 3-7 | the five settings match |
| T1 rule (c); T1.5 USD per accepted | billed per cell, complete pairs only | per arm billed / accepted cells in complete pairs; zero-accepted cases per 210-2; all-cell figure beside, labelled "all cells, not the rule (c) set" | judged unrounded; shown 4 decimals | 1 | ratio recomputed |
| T2 billed per song; T2-R9 USD ratio | billed per row | mean over rows of complete blocks per cell; 1500 vs 400 per 210-4 | shown 4 decimals; judged unrounded | 1 | recompute one cell |

The cells.jsonl `usd` field is never the figure; it is allowed only as a labelled "not G5" sensitivity (common rules).

## 5. Phase P4: latency

- Wall time per cell: first dispatch `utc` to last result `utc` of the record attempt (lead-confirmed; `millis` and
  `wall_ms` are not used). After an operational stop the record attempt is the one `rc1-operational-rules.md` §5
  names; no time is subtracted for a pause (same file, §1). Arm D: summed over the 10 plans. Kept in milliseconds
  for means and medians (§1.1 item 5); each shown value, a median included, is computed unrounded and then shown in
  whole seconds. T2 wall time per song is shown "mean; median (min to max)" (T2 report note 001).
- Timeout and cancel counts, one plain line per line, lane, arm or T2 cell, with no `{`:
  "Timeouts and cancels: <t> timeouts, <s> stream idle, <c> cancelled (host reboot), out of <N> dispatched requests
  (all attempts, cancelled attempts included)."
  - N = wire dispatch rows of every attempt, including those of cancelled (host reboot) attempts.
  - t and s are counted as rules file §9 says: t = result rows (all attempts) whose `failure_code` is exactly
    `provider.timeout`; s = those whose `failure_code` is exactly `provider.stream_idle` (src/qt/llm.cpp:391-392 at
    3190b5597; the same lines at 8555d5e46 for T2). Never count by `failure_kind`: both codes have kind Timeout.
  - c = dispatch rows of cancelled (host reboot) attempts that have no result row, plus their result rows whose
    `failure_code` is `provider.cancelled` (llm.cpp:390), kept apart from t (rules file §9 and §2).
  - Whole numbers; no rate unless the governing report already has one.
- Feeds: class 1 for wall time; classes 2 and 6 for the cancel count.
- Check: second person recounts N and c for one line, and recomputes wall time for three cells from the `utc` values.

## 6. Phase P5: analyses (only from the named analysis files)

| Report | Analysis source | Inputs from P2-P4 | Output slots |
|---|---|---|---|
| RP-031 | registered §5 steps 5-16 of the report, run by the lead or offline on frozen binaries; trace cites the output file and sha256 | cell map, classes, per-cell values | T3, T3b, T4, T5, T6, T7, §7 |
| RP-031 T8 | none: T8 stays empty (stage 2 ruling 50ee0f937, as the skeleton says); its cells are not among the 324 (`rp-031/skeleton-v2-record.md` §3) and get no slot | none | none |
| Frozen ring RR, P3 | `agents-1210b/b95/rr-plan.md`, `b31/paired_analysis.py`, `b45/rr_samples.py` | closeout counts | L-3 pointer line only; no estimate in the closeout |
| T1b (L1-L6, incl. L2) | `agents-1210b/b95/t1b-plan.md`, `b31/paired_analysis.py` | same | pointer line only |
| O and P2 | `agents-1210b/b95/o-plan.md`, P2 rows apart from O | same | pointer line only |
| P5 | none; counts and USD only, read from its records | P2-P3 | its own table |
| T1 | plan §6.2 with the RP-208 function; method 10 at z = 1.644854, method 8 beside | T1.2 | T1.3, T1.4 |
| T1.6 | `t1-report.md` (the working note), opened only after T1.1-T1.5 are written and their check is signed, with its own "values first seen at" line (§8) | T1.1-T1.5 as written | T1.6 table as the shell has it: one row per figure that differs, with Item, Working note, This report and Reason; "none" if no figure differs (RT-10) |
| T2 | plan §6.1 `t2_boot.py` (930d8ca5...), seed 20261209, 10,000 resamples | T2.3 | T2.4, T2.5; k* for later optimised-build songs per protocol §4 ("8 if turns positive, else 4", as the shell has it) |

- L-3 line per closeout section: "Results of this lane's registered analysis: <path> at <commit>, git-blob sha256
  <value>." with the step 3 values. This is the shell's own wording; the value is the sha256 of the blob bytes.
- RP-031 rounding: adherence, differences, HL shift and bounds, SD 3 decimals; p values 4 decimals ("< 0.0001");
  achieved MDE 2 decimals; W as printed. Holm judged on unrounded adjusted p against 0.05, ITT rows only. No optional
  median interval (R-5). No method-10 number added (R-9).
- T1 and T2 rules judged on unrounded values (002-7); verdict sentences exactly as T1-R10 (with 210-2) and T2-R17.
- A value that rounds onto a threshold is shown with more decimals, up to 6 (§1.1 item 4).
- Feeds: class 1 values; ITT zeros for classes 3-7 in RP-031 (registered rule); T1/T2 per 002-3 and 003-1.
- Check: second person re-runs each analysis command on the same input file and compares every shown value; checks
  that the analysis file's hash equals its pin.

## 7. Phase P6: wording, labels and review

- Closeouts: caption "<lane or line id>, exploratory, not evidence" above every filled table; every allowed sentence
  starts "Exploratory, not evidence: "; build and key row (L-2) and attempts row (L-5) added without `{`; section 3
  line (L-8) added above section 4; wording check line filled. After filling, each filled section has 0 `{`.
- RP-031: recount empty cells: total 0; status line becomes "filled <date EST>, trace in
  docs/lab/research-review-audit/rp-031/fill-record.md"; `git diff` shows only table cells and the status line; method-8
  pins recompute equal; review sheet by a non-writer (every number in T3, T4 and §7, every third filled T7 cell from
  P001).
- T1/T2: lane label verbatim on the title and every caption; RT-1..RT-10.
- Second-person check: a non-writer runs these checks and signs the review sheet or wording line.

## 8. "Values first seen at" log line

One line per file, written before the first value is read from it, in the trace record of the report being filled
(closeouts: the Facts received log or `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`; RP-031: the fill
record trace table notes; T1/T2: the T1.1 or T2.1 table notes):

```
values first seen at <YYYY-MM-DD HH:MM> EST | filler <session or agent id> | <file path, relative to its repo> | <repo and commit holding it> | sha256 <full value> | re-hash <match or mismatch> | for slots <table.row.column list> | phase <P2, P3, P4 or P5> | ENDED or T6 reference <citation>
```

The second person checks that every trace row cites a file with such a line, and that the line's time is after the
ENDED or T6 reference and after the P1 pins were written.

## 9. Stop conditions

| # | Condition | Action |
|---|---|---|
| S1 | a path containing "holdout" is named or met | stop the fill; tell the lead; open nothing under it |
| S2 | a governing text, skeleton or method-8 pin hash differs | stop that report; for the skeleton, recount on the new blob before any slot (spec edge case); report to the lead |
| S3 | a released file differs from its release record or index.csv | that figure is not filled; handoff item to the lead; for RP-031 the analysis stops until resolved |
| S4 | wire and checkpoint dispatch counts differ in a bench folder | stop that folder's cell join; lead fact needed |
| S5 | a field needed for a column was not named in the field line | the column reads "unknown (field not named before the fill)" |
| S6 | a reboot, pause or spend-refusal attempt has no lead fact, or a case `rc1-operational-rules.md` does not cover, or an attempt 1 whose own output is on disk was still rerun | that cell reads "unknown (lead: ...)" until a §1.3 fact names the ruling |
| S7 | a realised song returns a null `share` | that slot stops; report to the lead (R-6) |
| S8 | a lead value has no §1.3 citation | "unknown (lead: no checkable citation)" |
| S9 | a balance or totals sum does not hold | write "unreconciled, under review", never 0; continue |
| S10 | the filler has seen a value before writing its first-seen line or before P1 | record the exposure in the trace; the second person re-derives that value |
| S11 | any fill would need a forbidden sentence, pooled figure or comparison | leave it out; note it on the wording line |

Nothing here permits a send, a build, a token or a change to a registered or frozen text.

## Consistency fixes round 2 (2026-12-11)

From `docs/lab/paper/v2/rc1-sections-consistency-check.md`, "Re-check"; outcome blind, wording only. The single
source of the operational rules is `docs/lab/paper/v2/rc1-operational-rules.md`.

- §3.4 rewritten to match `rc1-operational-rules.md` §1-§6 in the same words: pause line format and wall-clock-only
  reporting (§1); worst-case booking, done check, one whole rerun at the end of the lane on the lane's key under the
  lane's own funds rule, else "not run (funds)" (§2); spend-refusal reruns on the lane's next approved key (§3); never-sent
  cells as attempt 1 (§4); record attempt by the done check, attempt 2 the record even with partial model output (§5);
  segments (§6). No 2.00 USD floor and no class 6, 5 or 4 fallback for reboot reruns; the old conflict check and the
  long pause line are removed because §5 rules the record attempt.
- §3.2 record-attempt exception, class 6 "never resent", the §4 booked row, the §5 wall time and S6 now point to the rules
  file instead of stating a reboot rule.

## Check fixes (2026-12-11)

From `lanes/fill-runbook-check.md` (verdict FAIL: 5 major, 8 minor, 12 coverage gaps); outcome blind, wording and
procedure only. Each finding was checked against the text after consistency round 2 first. Line numbers are this
file's after the fixes. The operational rules are cited from `docs/lab/paper/v2/rc1-operational-rules.md` by item and
not restated.

- F-1 (major): line 258. Billed per rules file §8 (`usage_reported` true); rows with `usage_reported` false go to
  booked (line 259). Settled by §8, so no "lead to confirm" mark.
- F-2 (minor): line 182, with the §0.1 "Result.json fields" line (line 73).
- F-3 (major): partly fixed by round 2 (§3.4 rows and record-attempt bullet point to rules file §5; the old attempts
  table is gone). Remainder: line 158 (study-failure rule limited; operational stops by rules file §5) and line 172
  (class 2 for reboot or spend-refusal reruns).
- F-4 (major): partly fixed by round 2 (old conflict check removed; S6 points to the rules file). Remainder: line 216
  (§3.4 check) and line 353 (S6) stop a cell whose attempt 1 passed the done check but was still rerun.
- F-5 (major): lines 281-289. Timeouts by `failure_code` `provider.timeout` per rules file §9; `provider.stream_idle`
  counted apart; cancels apart (re-read at 3190b5597 and 8555d5e46: llm.cpp:390-392).
- F-6 (major): partly fixed by round 2 (cancelled attempts booked by rules file §2). Remainder: line 259 (booked per
  rules file §8, `refused` rows not added, dispatches matched by `id`) and line 260 (billed and booked totals apart).
- F-7 (minor): partly fixed by round 2 (§3.4 segments bullet). Remainder: line 135 (five settings, no split on
  protocol or unknown, difference from note 002 §1.5 and n-1 recorded), line 261 and line 268.
- F-8 (minor): line 174.
- F-9 (minor): line 22 (rounding once at the end from unrounded values) and line 258.
- F-10 (minor): lines 279-280.
- F-11 (minor): line 26 (definition), lines 102, 103, 105 and 309.
- F-12 (minor): line 148.
- F-13 (minor): line 6.
- U-1: line 106, with the §0.1 lane-text line (line 63).
- U-2: line 266 and §0.1 (lines 50-77); line 212 (every pause kind uses the §3.4 pause line).
- U-3: line 226.
- U-4: line 227.
- U-5: lines 224, 225 and 260.
- U-6: line 234 (top failure codes) and line 231 (T7 C and C2 truncated columns).
- U-7: line 299.
- U-8: line 235.
- U-9: line 305 (T1.6 step as the shell has it).
- U-10: line 107, with the §0.1 field-map line (line 71).
- U-11: line 236 (T2.2 and T2.3 columns, T2.6 stop reasons by class), lines 280 (wall time format) and 306 (k*).
- U-12: line 103, with the §0.1 header line (line 75).
- Lead facts needed before fill: §0.1 (line 44) and step 5 of §0 (line 41).
