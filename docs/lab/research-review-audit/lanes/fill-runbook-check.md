# Non-writer check of the fill runbook

Date: 2026-12-11 (EST), before 14:00. Doc-only research record, new file; no other file is edited.

- Subject: `lanes/fill-runbook.md` at commit af05469151616417ae60ab85d78fa3ef10da3471 (2026-12-11 10:02 EST), sha256 of
  the blob bytes c44e1dca1485b8b4e7d7df8af242aa7ba43357c8c163ad603856db0597b275fc. Line numbers below are that blob's.
- Checker: a reviewer who wrote neither the runbook nor any shell or note.
- Exposure statement: the checker did not open rulings-2026-12-10.md, anything under `steer13/`, any cells file,
  MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run folder or output, and asked git for no commit subject.
  No held-out path was opened, listed or searched. The rules R1-R4 below were given by the research lead in the brief.
  Files read: the runbook; `lanes/waiting-steps-2-5.md`; `lanes/waiting-steps-lead-confirmations.md`;
  `lanes/exploratory-closeouts.md` and its notes 001-003; `docs/lab/paper/v2/rp031-report-v2.md`;
  `lanes/t1-t2-reports.md` and its notes 001-002; `lanes/t1-t2-analysis-plan.md` §5 and deviations 001 (210-8), 002
  (002-6); `rp-031/fill-record-deviation-001.md` R-3. Source read only with `git show` at 3190b5597 and 8555d5e46:
  `tests/tools/real_validation.cpp`, `src/qt/llm.cpp`, `src/ai/budget.cpp`. Nothing built, run or sent; no token; 0 USD.
- Pins re-checked: the skeleton blob sha256 is 9f65d752...5eb7 and the closeouts shell blob is 20a18cc9...950d, as the
  runbook says (lines 54, 57); `real_validation.cpp` at 3190b5597 is dae6b9f5...f140 (line 59).

## Verdict: FAIL

5 major findings (two on R1, one each on R2, R3 and the billed-USD field reading), 8 minor ones (R4, n-3, rounding,
wording) and 12 coverage gaps in check 1. Every fix is a line edit; no rule, threshold or class is added beyond R1-R4.

## Check 1: coverage of every slot group

Covered: closeouts §1a planned/sent/reached, rc classes, provider-refused, billed/booked/mean/max, tail alarms,
truncated, not-run units (through the balance line), S/C/W, attempts row (L-5), balance (L-6), L-2 row, L-3 line, L-8
line, captions and wording lines; RP-031 §3, §4, T1, T2, T2b, T3-T7, §7; T1.1-T1.4, T2.1-T2.5, RT.

Not covered (the filler has no step, field or source for these):

| # | Shell and slot | Fix |
|---|---|---|
| U-1 | Closeouts §1a "Line / segment id; protocol sha; driver sha; wrapper sha"; O "Protocol, wrapper, driver, test and order-file shas"; P5 "protocol sha; p5-order.txt LF sha", "Brief list: dev-fixture paths and sha256"; P2 "Brief files per batch: path, sha256, line count; 5-brief re-read; no-overlap hash check"; L2 "Wrapper mw5.3 sha; t1bseg sha and test result; blocked-case fix sha", "run-script sha" | Add a row to the §2.1 table after line 60: "Closeout lane texts (protocol, driver, wrapper, test, order, brief and run-script files the shell names) | lead fact under §1.3, or the commit and blob sha256 where the file is in the repository | copied | git show at the named commit piped to sha256sum". |
| U-2 | Closeouts §1a "Start / end EST; pause and resume times (alarm, PAUSE marker, quiet window)"; §1a "Key used; key-switch events with times"; O "Start / end EST; ENDED mark; reconciliation line", "Contention: the other lane's line logged per row", "R, N_O, Cmax logs"; P5 "Start / end EST; O ENDED reference", "Deviation item; label"; P2 label, deviation items, owner words, "P5 ENDED reference", "Start / end EST per batch; pauses"; L2 "Segments P-ranges; boundaries", "Run-lock blocked events" | Add after line 198 a row: "Closeout process facts (start/end, pauses of every kind, key-switch events, ENDED references, deviation items, labels, owner words, R, N_O, Cmax, contention, run-lock events, segment boundaries) | lead facts under §1.3 | copied, not computed | times EST to the minute | none | matches the cited line". §3.4's pause line covers host reboots only; say in line 147 that alarm, PAUSE-marker and quiet-window pauses use this row. |
| U-3 | O "O-min rows skipped 'cap priority for O'" | Add to the §3.5 closeouts class row (line 159): "O-min rows skipped for cap priority are class 4, counted on their own field row". |
| U-4 | P5 per-row table: "retries and repairs; role outcomes; fallback counts; request and tool-call counts"; "MG-1101 probe" row | Add a P5 row to §3.5: tokens, billed, booked, wall time and calls per §3.6, §4 and §5; repairs per line 179-180; retries, role outcomes, fallback counts and the MG-1101 probe copied from lead facts (§1.3), never computed. |
| U-5 | P2 per-batch splits ("rows sent per batch", "rc per batch", "line 60.00 + batch 03 booked; C at batch 03 start") | Line 159 and line 160: add "for P2, per batch (01, 02, 03) as well as per arm". |
| U-6 | RP-031 T2 "top failure codes"; T7 "C / C2 truncated role answers" | Line 167: add "top failure codes = the three most frequent `failure_code` values of the record attempts of the arm's class 1 failed cells, with counts". Line 164: extend to "(all lanes; RP-031 T7 C and C2 columns, ruling fcb838c67)". |
| U-7 | RP-031 T8 Qwen stratum | Add after line 227: "T8 stays empty (ruling 50ee0f937); it is not counted in the 324 and gets no slot". If T8's empty cells are in the 324, say so instead. |
| U-8 | T1.5 "Provider calls per cell (mean)", "Repair turns per cell (mean)"; header "Halves completed; Cut" | Line 168: add "calls per cell mean = wire dispatch rows / cells run; repair turns mean = sum of `repairs` / cells run; halves and cut from the release record". |
| U-9 | T1.6 "Differences from the working note t1-report.md" | Add a row to §6 table (after line 232): "T1.6 | `t1-report.md`, opened only after T1.1-T1.5 are written and signed | one row per figure that differs, with the reason". Without this the filler has no permission or order for reading it. |
| U-10 | T2.1 "field map (lead, file:line), accepted on"; T2-R13 | Add a P1 row after line 60: "T2 field map at 8555d5e46 | lead's dated line, committed before any T2 result.json is opened | copied | its commit and blob sha256". Without it every T2 column is S5. |
| U-11 | T2.3 "wall time per song: mean; median (min to max)"; "mean f", "approved proposals per song", "loop_limit hits per song"; T2.2 "undefined f blocks"; T2.5 "k*"; T2.6 "songs stopped by cap, key refusal, reserve 100.00 or the 22:30 time stop" | Line 169: add these columns by name with "per the accepted field map; wall time shown 'mean; median (min to max)' (report note 001)"; line 233: add "k* per protocol §4"; map T2.6's stop reasons to classes 3, 4, 5 and 6 by name. |
| U-12 | T1/T2 header "T6 release record", "Rulings referenced", "Filled on ... RT reviewer" | Line 58: add "plus the T6 release record (path, commit), the rulings line (research lead), filled-on time EST and the RT reviewer name". |

## Check 2: field names against waiting-steps-2-5.md and the code at 3190b5597

All field names the runbook uses for wire, dispatch and refused rows match `waiting-steps-2-5.md` §2a-§2c, and the cited
lines hold at 3190b5597 (re-read with `git show`): dispatch `model` :460, `tools_offered` :463, `worst_usd` :466, `utc`
:467; refused `worst_usd` :419 and :441; result `response_model` :500, `input_tokens` :503, `output_tokens` :504,
`cache_creation_tokens` :505, `cache_read_tokens` :506, `tool_calls` :508, `charged_usd` :518, `failure_code` :520,
`failure_kind` :521, `http_status` :523, `failed_before_sending` :524, `utc` :526. The checkpoint `key` form, `plan.attempt`,
bench `repairs` and the first-dispatch-to-last-result wall time match the lead's confirmations.

| # | Severity | Finding | Fix |
|---|---|---|---|
| F-1 | major | `charged_usd` is not always money billed. At :483-484 a result row whose usage was not reported and whose failure did not happen before sending is written at the request's worst case. A provider spend refusal arrives with an HTTP status, so `failedBeforeSending` (src/ai/budget.cpp:334-348 at 3190b5597) returns false and the row's `charged_usd` equals its `worst_usd`. A timeout row is the same. Line 191 ("Billed per cell = sum of `charged_usd`") therefore puts zero-token refusals and timeouts into billed, against plan §5 ("a 0-token refusal billed 0") and the closeouts rule "zero-token refusals ... their bookings corrected". | Line 191: "Billed per cell = sum of `charged_usd` over result rows whose `usage_reported` (:502) is true. A result row with `usage_reported` false and `charged_usd` above 0 is booked, not billed (R3), and is listed." Mark this reading "lead to confirm" in the trace if the lead has not ruled it. |
| F-2 | minor | Lines 125-127 and 165 use result.json fields (`replayed`, `refused`, `real.uncertain`, fallback, exit code, role results with `ok` false or `stop_reason` max_tokens) that the step 2 field line does not name. | Add after line 127: "Fields outside the step 2 line (result.json `replayed`, `refused`, fallback, exit code, role results) are named with file and line in one more dated line before the first result.json is opened; a field not so named is S5." |

## Check 3: rules R1-R4

| # | Severity | Rule | Finding | Fix |
|---|---|---|---|---|
| F-3 | major | R1 | Line 107 applies "the first attempt that produced model output is the record" to every cell, and line 108 keeps "a class 6 first attempt stays the record". R1 limits that rule to study failures. After an operational stop (host reboot cancel or spend refusal), R1 makes attempt 1 the record only when its own output is on disk; otherwise attempt 2 is the record even if attempt 1 holds partial model output. Line 141 makes attempt 2 the record unconditionally, and line 118 limits class 2 to attempts that "dispatched nothing or got only a zero-token spend refusal", so a spend refusal after partial output that was rerun has no class. | Replace lines 107-109 with: "Record attempt. (a) Study failures: the first attempt that produced model output; if none did, the last attempt (§1.2; R-3; 210-8; 002-6). (b) Operational stops (host reboot cancel, spend refusal), research lead rule R1, cited by its ruling reference as a lead fact: if attempt 1's own output is on disk (a result row in its own `wire.jsonl` for the cell's last request plus its output files: result.json for an aisong folder, the cell's record for a bench folder), attempt 1 is the record and the cell has no rerun; otherwise the rerun attempt 2 is the record, even if attempt 1 holds partial model output. Under (b) attempt 1 is never scored; its tokens and USD go into the cell's cost totals and the reruns row." Line 118 class 2: add "or, under R1 (b), was stopped by a host reboot or spend refusal without its own output on disk and was rerun". Line 140, class column: "attempt class 2 when R1 (b) makes attempt 2 the record; class of this attempt when R1 (b) makes attempt 1 the record; otherwise (no rerun) the §3.3 class". Line 141: "the record attempt unless R1 (b) makes attempt 1 the record; then attempt 2 is listed and never used". |
| F-4 | major | R1 / S6 | Lines 144-146 and S6 (line 280) stop any cancelled attempt that has model output. R1 rules that case. | Replace lines 144-146 with: "Conflict check: R1 (b) decides every cell with a cancelled (host reboot) or spend-refused attempt 1. Stop the cell (S6) only when (i) attempt 1's output is on disk and an attempt 2 was also run (R1 says there is no rerun), so which attempt the lead released is unclear, or (ii) the reboot or refusal has no lead fact under §1.3." Line 280: "S6 | an attempt 1 whose own output is on disk was still rerun, or a reboot or spend-refusal attempt has no §1.3 lead fact | that cell reads 'unknown (lead: ...)' until a §1.3 fact names the record attempt". |
| F-5 | major | R2 | Lines 215-217 leave the timeout count "unknown" unless a later dated line names the value. R2 names it. Verified: `git show 3190b5597:src/qt/llm.cpp` line 392 writes `"provider.timeout"` (kind Timeout). Line 391 writes `"provider.stream_idle"`, also kind Timeout, so `failure_kind` would over-count. Line 392 is the same at 8555d5e46. | Replace lines 215-217 with: "t = result rows (all attempts) whose `failure_code` (:520) is exactly `provider.timeout` (src/qt/llm.cpp:392 at 3190b5597; the same line at 8555d5e46 for T2). Do not count by `failure_kind`: `provider.stream_idle` (:391) is also kind Timeout and is not a timeout here." Line 218: "c = cancelled (host reboot) count, kept apart from t: dispatch rows of cancelled (host reboot) attempts with no result row, plus their result rows with `failure_code` `provider.cancelled` (llm.cpp:390)." Keep line 214 (both are in N). |
| F-6 | major | R3 | Line 192 builds booked from dispatch and `refused` rows "for zero-token refusals and cancelled attempts with no result". R3: booked worst case = `charged_usd` of result rows + `worst_usd` of each dispatch with no result. A `refused` row (:416-424, :438-446) is written when nothing was sent and is not a dispatch, so it is not in R3. Line 140's USD cell also leaves the result rows' `charged_usd` out of booked. | Line 192: "Booked worst case (R3) = sum of `charged_usd` over all result rows + sum of `worst_usd` over each dispatch row with no result row of the same `id` (:457, :496), all attempts; labelled 'booked, not billed'. `refused` rows are not added (nothing was dispatched); they are listed as cap refusals." Line 140 USD cell: "booked per R3 (its result rows' `charged_usd` plus `worst_usd` of each dispatch with no result); billed per line 191". Check column: "each dispatch is matched to a result row by `id`, or counted once in the worst-case part". |
| F-7 | minor | R4 | Line 88 and line 194 split on "protocol or driver version" and on "unknown". R4 splits segments only on a change of binary, model, effort, driver or key. A protocol change alone or an unknown value is not a change under R4. (Notes 002 §1.5 and 003 n-1 say otherwise; R4 is the research lead's later rule.) | Line 88: "(binary sha256, model id, effort, driver version, key)"; add: "Segments split only on a change of one of these five (R4). A setting with no citable source is written 'unknown' on the settings line and does not by itself split the line; record the difference from note 002 §1.5 and n-1 in the trace row." Line 194: "per segment when any of the five settings changes (R4)". Line 200: "equal on all five settings (R4)". |
| F-8 | minor | n-3 | Line 120 makes a same-key rerun without a dated fix note class 4. Closeouts note 003 n-3 says plan §5 row 1 governs same-key reruns for T1/T2 and §1.7 only adds disclosure there. | Line 120: add "(for T1 and T2, plan §5 row 1 governs; §1.7 adds disclosure only, note 003 n-3)". |

## Check 4: rounding and "decide on unrounded values"

Correct: lines 199, 201, 202, 239-241 judge on unrounded values; per-cell USD 4 decimals, totals 2, S/C/W copied at 6,
hashes in full, share 3 decimals, p 4 decimals, MDE 2.

| # | Severity | Finding | Fix |
|---|---|---|---|
| F-9 | minor | Line 191 rounds per-cell billed to 4 decimals before line 193 sums cells and line 194 takes a mean, so a total could be built from rounded parts. Line 210 rounds wall time per cell before the median. | Add after line 46: "All sums, means, medians and ratios are computed from unrounded per-cell values (wall time in milliseconds from the `utc` values); each shown value is rounded once, at the end, by shared §1.1 (half away from zero; a tool's own rounding is not used). Every threshold and verdict is judged on the unrounded value (§1.1 item 1)." |
| F-10 | minor | Line 210 ("Rounded to whole seconds; medians by §1.1 item 5") conflicts with §1.1 (whole seconds) when an even-count median ends in .5. | Line 210: "the median is computed unrounded and then shown in whole seconds". |

## Check 5: can a second person follow it without regex knowledge

Mostly yes: no step needs a pattern; counts are by hand or by plain character count, joins are by order. Three wording
fixes:

| # | Severity | Finding | Fix |
|---|---|---|---|
| F-11 | minor | Lines 57, 58 and 60 say "git blob hash". A second person may run `git hash-object` (a 40-character SHA-1). The values are sha256 of the blob bytes. | Lines 57, 58, 60: "sha256 of the blob bytes: `git show <commit>:<path>` piped to `sha256sum`". |
| F-12 | minor | Line 99 matches "the k-th wire dispatch row to the k-th checkpoint dispatch row" but does not say how to tell a dispatch row in each file. | Add: "a wire dispatch row is a line whose `event` is `dispatch`; a checkpoint dispatch row is a line that has a `key` and a `request_hash`; number each list from 1 in file order". |
| F-13 | minor | Line 3 "governing note wins" does not say where R1-R4 sit in that order. | Line 5: add "Rules R1-R4 of the research lead (cited by their ruling reference as a lead fact under §1.3) govern over notes 001-003, R-3, 210-8 and 002-6 where they differ." |

## Counts

13 findings: 5 major (F-1, F-3, F-4, F-5, F-6), 8 minor; plus 12 coverage gaps (U-1..U-12). Verdict FAIL until F-1 and
F-3..F-6 are fixed and U-1, U-2, U-9 and U-10 have a step. The other items can be fixed in the same edit.

## Re-check (2026-12-11, before 14:00 EST)

- Subject: `lanes/fill-runbook.md` at commit 88f8a140a0107a79209218e35826681dffb18288 (2026-12-11 10:21 EST), sha256 of
  the blob bytes 5844b535eff7ec42604240dd1b6e204a5ca200d8837c78803ffb8da5b5899755. Line numbers below are that blob's.
  The new authority is `docs/lab/paper/v2/rc1-operational-rules.md` at 42861248a1ce49100b12fa20a234cade16c4ee3e, sha256 of
  the blob bytes 3ccca64143c24a2949fcfdde5afe977dbca013b561e16a80f41955d591775a56, §1-§9 read in full.
- Exposure: as above. The checker also read the rules file. It did not open rulings-2026-12-10.md, even though the rules
  file cites it. No held-out path. Nothing built, run or sent; 0 USD.
- Code re-read with `git show`: llm.cpp:390 (`provider.cancelled`), :391 (`provider.stream_idle`) and :392
  (`provider.timeout`) are the same at 3190b5597 and at 8555d5e46. `usage_reported` is real_validation.cpp:502.

### Verdict: PASS

0 major findings remain. Every earlier item is closed. Three new minor wording items (F-14..F-16) can go in the next edit.
None of them blocks the fill.

| Item | Status | Where (line) |
|---|---|---|
| F-1 billed only where `usage_reported` is true | closed | 258 (rules file §8) |
| F-2 result.json fields outside the field line | closed | 182-184, §0.1 line 73 |
| F-3 record attempt after operational stops; class 2 | closed | 158-163, 172, 199-209 (rules file §5) |
| F-4 S6 narrowed | closed | 214-218, 353: only a missing lead fact, an uncovered case, or a done-check pass that was still rerun |
| F-5 timeouts by `provider.timeout` only; stream idle and cancels apart | closed | 281-289 (rules file §9) |
| F-6 booked; `refused` rows left out; `id` match | closed | 259-260 (rules file §8) |
| F-7 segments on binary, model, effort, driver or key only | closed | 134-138, 210, 261, 268 (rules file §6) |
| F-8 same-key reruns, n-3 | closed | 174 |
| F-9 round once, at the end, from unrounded values | closed | 22-25, 258 |
| F-10 wall-time median | closed | 278-280 |
| F-11 hash wording | closed | 26-27, 102, 103, 105, 308-309 |
| F-12 how to tell dispatch rows apart | closed | 148-150 |
| F-13 rule precedence | closed | 5-7 |
| U-1..U-12 coverage | closed | 106 and 63; 266 and 50-77; 226; 227; 224, 225, 260; 231, 234; 299 (checked: T8 has no table, and the 324 count leaves it out, as skeleton-v2-record.md lines 20 and 61-63 show); 235 and 76; 305; 107 and 71; 236, 280, 306; 103 and 75 |
| Rounding and unrounded decisions (check 4) | pass | 22-25, 199-201 and 267-270 judge on unrounded values; 310-314 |
| No regex knowledge needed (check 5) | pass | the §0.1 formats use `<...>` blanks only; every count is by hand, plain character count or file order |

New minor items:

| # | Finding | Fix |
|---|---|---|
| F-14 | The booking wording differs between line 199 and line 259. Line 199 (cancelled attempt, quoting rules file §2) books "`charged_usd` of its result rows" at worst case. Line 259 (rules file §8) bills a cancelled attempt's rows where `usage_reported` is true. A filler following line 199 could book those rows and also bill them under line 258. The two rules-file items differ in wording; the runbook copies both. | Line 199, USD cell: "booked and billed per §4 lines 258-259 (rules file §8): rows with `usage_reported` true are billed, all other rows and each dispatch with no result are booked, not billed; each row is counted once". Send the §2 and §8 wording difference to the research lead for a one-line clarification in the rules file. |
| F-15 | Line 233 maps RP-031 §4 class strings by R-3, but the skeleton's §4 class list has no string for a cancelled (host reboot) or other non-record operational attempt, and no ITT value for one. | Line 233: add "a cancelled (host reboot) or other non-record operational attempt is written with its §3.4 label, ITT 'no' (never scored, rules file §5); where R-3 and the rules file differ, the rules file governs (line 6)". |
| F-16 | Lines 5-7 name notes 001-003, R-3, 210-8 and 002-6 as overridden. They leave out the common rule the closeouts shell copied from b134 (exploratory-closeouts.md line 45: a refusal after answered calls "is never resent"), which differs from rules file §3. | Line 6: add "and the shell's copied b134 common rules (exploratory-closeouts.md lines 42-52)". |

Counts in this re-check: 13 earlier findings and 12 coverage gaps, all closed; 3 new minor; 0 major. Verdict PASS.
