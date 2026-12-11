# XC-04/05 spend reconciliation, RC1 paid lane (research draft, 2026-12-10)

Status: draft for the research lead. Read-only work: spend-total snapshots, wire logs, result.json process fields,
room logs and end checks in `C:/GIT/MidiGenesis-out` (rp031/, rc1-supp/, midi/), plus committed docs and the frozen
source at 3190b5597 read with `git show`. No binary ran. No MGL, song or metric value was read. Times are EST, taken
from file mtimes or from the log line that records them. Abbreviations: `OUT` = `C:/GIT/MidiGenesis-out`; R = research
share; E = engineering share; ring = key ring; "gap" = shares' spent minus ring spent.

Snapshot cut-off: the newest spend-total file read is `OUT/midi/M4/before-funk-1-s7.json` (12-10 08:48:28). Later
spending is not covered.

## 0. Bottom line

- Every evidence block reconciles exactly. For stage 2 and R-1..R-6, the change in research-share spent equals the sum
  of `charged_usd` over the block's wire results, with a difference of 0.000000. This holds per run folder and per
  block (section 3).
- Research share final figures confirmed: spent **219.371478**, reserved **0.137250**, room
  499.00 - 219.371478 - 0.137250 = **279.491272** (section 4).
- The research-share vs ring gap grew in five blocks, by 1.752356 in total. All of it is tied to 41 listed failed
  results. Only 2 of those 41 are worst-case charges under real_validation.cpp:483-484. The other 39 are truncated
  answers (`limit_exceeded`, HTTP 200, usage reported). They are charged to the share at reported usage, and the ring
  books 0 for them. The citation the end checks and the standing GO use for the gap is therefore incomplete
  (section 5, open question Q1).
- The ring's 0.130600 reserved was already held at 12-09 16:27:57, before RC1 stage 1. It is not a hold left by key-1's
  400 on P022 s2, as the disclosure-register addendum item 6 says. That item needs a correction (Q2).
- I found no record of engineering reserved 0.191055 or ring reserved 0.331444 in any snapshot up to 08:48:28. There,
  engineering reserved is 0.000000 and the ring holds 0.147432 (Q3).

## 1. Sources read

- Protocol and checks: `docs/lab/research-review-audit/rc1-supplement-block-checks.md` (K06 line 83, K07 line 84, K08
  line 85, T2 item 3 lines 379-380, standing GO lines 388-432);
  `docs/lab/research-review-audit/rc1-supplement-spend-plan.md` (section 1 money facts, section 3 allocations, section 4
  cap-stop rule); `docs/lab/research-review-audit/rc1-disclosure-register.md` (lines 326-340 spending outside RC1; lines
  469-508 R-1 and R-3 addendum); `docs/lab/research-review-audit/rulings-2026-12-10.md` lines 21-22 and 117-121 (T4 and
  its restatement); `docs/lab/research-review-audit/x06-research-closeout-checklist.md` lines 125-126 (XC-04, XC-05).
- Deviations: `docs/lab/paper/deviations.md` items 37-41 on this branch (lines 242-255). Items 42 and 44 are read from
  `main` (`git show main:docs/lab/paper/deviations.md`, lines 257 and 260). Item 43 is reserved for T2 (item 44 text).
  None of items 37-44 changes a share, a cap or the charge rule. Item 37 sends the leftover research room and the 100
  reserve to the MIDI lane only. Item 44 (T1b) is charged to the engineering share.
- Code at 3190b5597: `tests/tools/real_validation.cpp:409-411` (the guard's worst case), `:479-482` (charge from
  reported usage), `:483-484` (worst-case charge when a request was sent without reported usage);
  `src/ai/key_ring.cpp:402-406` (uncertain and unbilled failure kinds), `:576-585` (settle), `:624` (the ring's own
  worst case), `:638-647` (settle branches).
- Run records: 576 `mg.real.spend_total/1` JSON snapshots under `OUT/rc1-supp`, `OUT/midi` (first 12-09 22:42:49, last
  12-10 08:48:28); text spend-totals under `OUT/rp031/stage1` and `OUT/rp031/stage2`; every `wire.jsonl` and
  `result.json` (wire, wire_log_totals and checkpoint fields only) in the evidence run folders; `cells.jsonl` field
  `usd` for bench lines; `OUT/rc1-supp/room.log`; `OUT/rp031/stage1/04-c-room.log`; `OUT/rp031/stage2/room.log`; the
  `*-endcheck.txt` files in `OUT/rc1-supp`; `OUT/midi/M4-run.log`.

Note on the text snapshots (rp031/): they print share spent, ring spent and ring reserved, but **not** share reserved.
The share-reserved figure exists only in the JSON snapshots (rc1-supp/ and midi/ from 12-09 22:42:49).

## 2. Timeline (block boundaries and key changes)

| Time (EST) | Event | Source | R spent | R reserved | E spent | ring spent | ring reserved | active key | gap R+E-ring |
|---|---|---|---|---|---|---|---|---|---|
| 12-09 16:27:57 | before stage 1 (12-09) | `OUT/rp031/stage1/00-spend-total.txt` | 59.320934 | n/p | 0 | 59.097536 | 0.130600 | key-1 | 0.223398 |
| 12-09 18:14:51 | stage 1 end, stage 2 start | `OUT/rp031/stage1/04-c-P006-spend-after.txt` | 68.556782 | n/p | 0 | 68.333384 | 0.130600 | key-1 | 0.223398 |
| 12-09 22:18:26 | stage 2 closed | `OUT/rp031/stage2/close-spend-total.txt` | 130.396822 | n/p | 0 | 129.994548 | 0.130600 | key-1 | 0.402274 |
| 12-09 22:36:33 | R-1 seg 1 ends: run#127 (P022 s2) refused with HTTP 400 spend_limit on key-1; ring rolls key-1 -> key-2 (credit_exhausted, key-1 at 135.753128), not resent | `OUT/rc1-supp/R1-B2B4/wire.jsonl` (key_ring event 03:36:33Z); `OUT/rc1-supp/room.log:2-3` | | | | | | | |
| 12-09 22:41:44-22:44:44 | key-2 local cap 200 -> 0.01 -> 200 (lead misread, corrected; no dispatch in between) | `OUT/rc1-supp/room.log:4-6` | | | | | | | |
| 12-09 22:42:49 | after R-1 seg 1 | `OUT/rc1-supp/keytest/spend-total-2242.json` | 136.344002 | 0.137250 | 0 | 135.753128 | 0.130600 | key-2 | 0.590874 |
| 12-09 22:53:03 | R-1 end (seg 2 on key-2) | `OUT/rc1-supp/R1-B2B4-spend-after.json` | 138.981198 | 0.137250 | 0 | 138.390324 | 0.130600 | key-2 | 0.590874 |
| 12-09 23:23:54 | R-2 end | `OUT/rc1-supp/R2-A-high-spend-after.json` | 145.600990 | 0.137250 | 0 | 145.010116 | 0.130600 | key-2 | 0.590874 |
| 12-09 23:29:35 | M0 end (MIDI, engineering) | `OUT/midi/M0/end.json` | 145.600990 | 0.137250 | 1.416072 | 146.294636 | 0.130600 | key-2 | 0.722426 |
| 12-09 23:46:29 | R-3 P010: HTTP 503 after send; ring reserved +0.016832 | `OUT/rc1-supp/R3-C3-P010-spend-after.json` | 151.278106 | 0.137250 | 1.416072 | 151.919712 | 0.147432 | key-2 | 0.774466 |
| 12-10 00:24:43 | R-3 end (M1 ran inside the P010 stop) | `OUT/rc1-supp/R3-C3-P030-spend-after.json` | 162.468310 | 0.137250 | 2.802844 | 164.284876 | 0.147432 | key-2 | 0.986278 |
| 12-10 02:44:51 | R-4 start (after M1c-1..10 and T1) | `OUT/rc1-supp/R4-Clow-P001-spend-before.json`; `room.log:142` | 162.468310 | 0.137250 | 46.676852 | 206.476844 | 0.147432 | key-2 | 2.668318 |
| 12-10 04:15:10 | R-4 end (last brief's after snapshot), lock free | `OUT/rc1-supp/R4-Clow-P030-spend-after.json`; `room.log:340` | 190.821654 | 0.137250 | 46.676852 | 233.689472 | 0.147432 | key-2 | 3.809034 |
| 12-10 05:59:04 | R-5 end | `OUT/rc1-supp/R5-D2-spend-after.json` | 211.016974 | 0.137250 | 46.676852 | 253.884792 | 0.147432 | key-2 | 3.809034 |
| 12-10 06:23:03 | R-6 end (lock free 06:23:04, END CLEAN 06:23:07) | `OUT/rc1-supp/R6-C4-P015-spend-after.json`; `room.log` | 219.371478 | 0.137250 | 46.676852 | 262.206788 | 0.147432 | key-2 | 3.841542 |
| 12-10 08:22:19 | research sentinel 499.00 written | `OUT/rc1-supp/room.log:401` | | | | | | | |
| 12-10 08:48:28 | last snapshot read (M4) | `OUT/midi/M4/before-funk-1-s7.json` | 219.371478 | 0.137250 | 87.882344 | 300.389960 | 0.147432 | key-2 | 6.863862 |

n/p = not printed (text snapshot). The R-3-end gap cell: the gap there is 0.986278 in total, of which research
accounts for 0.802530 and the MIDI lane for the rest. The gap column mixes both shares. Section 3 splits it by
attaching each run's own before/after delta.

Keys: every snapshot from 12-09 22:42:49 to 12-10 08:48:28 shows `active key-2`, `rollovers 1`. Key-1 carried stage
1, stage 2 and R-1 segment 1. Key-2 carried R-1 segment 2 to R-6 and every MIDI line read. No other rollover or key
switch appears in any evidence wire log (one key_ring event in total, in `OUT/rc1-supp/R1-B2B4/wire.jsonl`). The
reserve share appears in the frozen snapshots only as `cap 100, selectable false`. They carry no spent or reserved
field for it.

Continuity check: in time order, every research `*-spend-before` snapshot in rp031/stage1, rp031/stage2 and rc1-supp
equals the preceding `*-spend-after` value. There is one exception, R-1 segment 1, which has no before snapshot: from
130.396822 at stage 2 close to 136.344002 at 22:42:49, a delta of 5.947180, which equals segment 1's wire charge. No
research-share spend happened outside the evidence lines in this window. The MIDI lines M0, M1, M1c-1..10, T1, M2, M3
and M4 moved only the engineering share.

## 3. Per-block reconciliation

Measures: Delta R = research spent after the block minus before. Wire = sum of `charged_usd` over the `result`
events in the block's `wire.jsonl` files. This equals `result.json` `wire_log_totals.charged_usd` in every folder,
and also `wire.charged_usd_this_run`, except for R-1, whose result.json covers segment 2 only. Delta ring = the sum
of ring-spent deltas over the block's own runs (MIDI excluded).

| Block | Folders | Before -> after (R spent) | Delta R | Wire charged | Delta R - wire | Delta ring | Gap growth | Ring reserved change | Allocation (plan §3) |
|---|---|---|---|---|---|---|---|---|---|
| Stage 2 | 63 (`OUT/rp031/stage2/b2..b5-ab`, `b2..b5-d`, `c-P007..P030`, `c2-P001..P030`, `var-a`) | 68.556782 -> 130.396822 | 61.840040 | 61.840040 | 0.000000 | 61.661164 | 0.178876 | 0 | (registered stage) |
| R-1 | `OUT/rc1-supp/R1-B2B4` | 130.396822 -> 138.981198 | 8.584376 | 8.584376 | 0.000000 | 8.395776 | 0.188600 | 0 | 21.55 |
| R-2 | `R2-A-low`, `R2-A-high-n6`, `R2-A-high` | 138.981198 -> 145.600990 | 6.619792 | 6.619792 | 0.000000 | 6.619792 | 0 | 0 | 29.66 |
| R-3 | `R3-C3-P001..P030` | 145.600990 -> 162.468310 | 16.867320 | 16.867320 | 0.000000 | 16.655664 | 0.211656 | +0.016832 | 46.17 |
| R-4 | `R4-Clow-P001..P030`, `R4-Chigh-P001..P030` | 162.468310 -> 190.821654 | 28.353344 | 28.353344 | 0.000000 | 27.212628 | 1.140716 | 0 | 138.51 |
| R-5 | `R5-D2` | 190.821654 -> 211.016974 | 20.195320 | 20.195320 | 0.000000 | 20.195320 | 0 | 0 | 49.23 |
| R-6 | `R6-C4-P001..P015` | 211.016974 -> 219.371478 | 8.354504 | 8.354504 | 0.000000 | 8.321996 | 0.032508 | 0 | 23.09 |
| **R-1..R-6** | | 130.396822 -> 219.371478 | **88.974656** | 88.974656 | 0.000000 | 87.401176 | 1.573480 | +0.016832 | 308.20 + 50 |

Per run folder: Delta R - wire is 0.000000 in every folder that has before and after snapshots (all R-2..R-6 folders,
all stage 2 c/c2 folders). The stage 2 b-lines and var-a have only after snapshots. They chain exactly from the
stage 1 end value.

Lead's own figures agree: R-1 total "5.947180+2.637196=8.584376" (`OUT/rc1-supp/room.log:10`); the R-2, R-5 and R-6
SUMMARY lines (`room.log:21,25,30,346` and the R-6 lines); R-6 8.354504 (`rulings-2026-12-10.md:117`).

### 3.1 Cell-level figures (cells.jsonl) do not equal charged spend, for known reasons

`cells.jsonl` `usd` is not a valid source for K06 on checkpoint-continued bench lines:

- Stage 2 bench lines: each line's `cells.jsonl` is cumulative, holding replayed earlier cells as well. Examples:
  `b5-ab` cells 6.602932 = the b2..b5-ab wires (5.268584) + stage 1 `02-ab` (1.334348); `b5-d` cells 20.593260 =
  the b2..b5-d wires (16.439380) + stage 1 `03-d` (4.153880). The block's cells sum (86.618484) therefore
  double-counts.
- R-2 `R2-A-high`: cells 4.090120 vs wire 3.381020. The 0.709100 difference is the n6 cells replayed from the
  shared checkpoint (`replayed_this_process` 9).
- R-1: cells 8.395776 vs wire 8.584376. The 0.188600 difference is the refused P022 s2 request. Its worst case is in
  the wire and the share, not in the cell.
- aisong lines (stage 2 C, R-3, R-4, R-6) have no cells.jsonl. Their charge is `result.json` wire.

Use the wire sum (or `wire_log_totals.charged_usd`) for K06 and for the T2 item 3 line.

### 3.2 Every gap increment, with its cause

The gap grew only on failed results (`ok` false). Each failed result's `charged_usd` matches its folder's gap growth
exactly:

| Block | Failed results | Kind | Usage reported | Charge basis (3190b5597) | Ring treatment (key_ring.cpp) | Sum |
|---|---|---|---|---|---|---|
| Stage 2 | 6 (`c-P014`, `c-P022`, `c-P024`, `c2-P005`, `c2-P014`, `c2-P018`) | `limit_exceeded`, HTTP 200 | yes | reported usage, real_validation.cpp:479-482 | unbilled: reservation released, spent += 0 (`:646`, `:406`) | 0.178876 |
| R-1 | 1 (run#127, P022 s2, req_011ChsM235NjRqw4gHuqDbnP) | `spend_limit`, HTTP 400 | no | **worst case**, real_validation.cpp:483-484 | released, spent += 0, creditExhausted (`:640-642`) | 0.188600 |
| R-3 | 5 (`P007`, `P011`, `P014`, `P019`, `P021`) | `limit_exceeded`, HTTP 200 | yes | reported usage, :479-482 | unbilled (`:646`) | 0.190616 |
| R-3 | 1 (`P010` call 10, req_011ChsSMHWeP1NfxBr7H7tcc) | `server_error`, HTTP 503, not failed before sending | no | **worst case**, :483-484 (dispatch worst 0.02104) | uncertain: the ring's own worst case **stays reserved**, spent += 0 (`:643-644`, `:402-404`) | 0.021040 |
| R-4 | 27 (all in `R4-Chigh-*` except one in `R4-Clow-P016`) | `limit_exceeded`, HTTP 200 | yes | reported usage, :479-482 | unbilled (`:646`) | 1.140716 |
| R-6 | 1 (`P008`) | `limit_exceeded`, HTTP 200 | yes | reported usage, :479-482 | unbilled (`:646`) | 0.032508 |
| **Total** | 41 | | | 2 worst-case (0.209640), 39 usage-priced (1.542716) | | **1.752356** |

Research gap path: 0.223398 (before stage 1, 12-09 16:27:57) -> 0.402274 (stage 2) -> 0.590874 (R-1) -> 0.802530
(R-3) -> 1.943246 (R-4) -> 1.975754 (R-6). The addendum's "0.402274 to 0.590874" for R-1
(`rc1-disclosure-register.md`, item 3 of the R-1 addendum) checks out.

The lead's end checks pass these under the label "gap growth = worst-case charges on refused results" (for example
`OUT/rc1-supp/R4-Chigh-P002-endcheck.txt`, `R6-C4-P008-endcheck.txt`). The amounts and request lists are correct.
The label is not: 39 of the 41 charges are priced from reported usage, not at the worst case.

### 3.3 Ring reserved

- 0.130600 is held from the first record read (`OUT/rp031/stage1/00-spend-total.txt`, 12-09 16:27:57) to R-3 P010.
  It predates RC1 stage 1 on 12-09 and so cannot come from the R-1 400. The code agrees: a `spend_limit` failure
  releases its reservation (key_ring.cpp:640-641). The R-1 end check shows "ring reserved unchanged 0.130600 ->
  0.130600" (`OUT/rc1-supp/R1-endcheck.txt`).
- +0.016832 at R-3 P010 (`R3-C3-P010-spend-after.json`, 23:46:29), the 503's hold, giving 0.147432. The ring holds
  its own worst case (key_ring.cpp:624, from `preflightEstimate`). The share is charged real_validation's worst case
  0.02104 (wire dispatch `worst_usd`, real_validation.cpp:409-411). The two estimators differ, and that explains
  0.016832 vs 0.02104. I did not derive the exact difference term.
- Constant at 0.147432 from 23:46:29 through 08:48:28 (all snapshots).

### 3.4 Research share reserved

- 0.137250 in every JSON snapshot from 12-09 22:42:49 to 12-10 08:48:28. It never moved during R-1..R-6. The end
  checks record it as "research pending unchanged (0.137250 -> 0.137250; legacy 12-08 entries)".
- Before 22:42:49 no record prints the share's reserved amount. The stage 1 room decisions used the ring's 0.130600 as
  "reserved" (`OUT/rp031/stage1/04-c-room.log:1-5`). So did the pre-stage-2 room in `rp031-stage1-commands.md:151`
  (500 - 68.556782 - 0.130600 = 431.312618). If the share held 0.137250 then too, that room was overstated by 0.006650.
  This is immaterial to any cut, since R0 was clamped by 499.00 and not by 370, but it is a labelling error.
- K07 ("reserved 0 for the research share") was never literally met. The lead applied "pending unchanged" in its
  place. Disclosure-register R-3 item 6 reads K07 for the ring as "growth only by listed failed-after-send holds". That
  reading is met: the only growth is the 0.016832 tied to the 503.

## 4. Research share final figures

| Figure | Value | Check |
|---|---|---|
| Spent | 219.371478 | `OUT/rc1-supp/R6-C4-P015-spend-after.json` (06:23:03), unchanged in every later snapshot to 08:48:28 (`OUT/midi/M2/*`, `M3/*`, `M4/*`). Confirmed. |
| Reserved | 0.137250 | Same files, `shares.research.reserved_usd`. Confirmed. |
| Room | 499.00 - 219.371478 - 0.137250 = 279.491272 | Arithmetic confirmed. Matches `rulings-2026-12-10.md:120`. The earlier 279.628522 (`:22`) assumed reserved 0, and every JSON snapshot contradicts that; the restatement supersedes it. |
| CAPS | 499.00 | Every R-line command in `OUT/rc1-supp/room.log` carries `--cap 499.00`. With S0 = 130.396822 + reserved (0.137250, or the ring's 0.130600 under block-checks line 310), 499.00 - S0 is 368.47 at most, below 370, so CAPS = S0 + R0 = 499.00 either way. |
| Supplement spend (R-1..R-6) | 88.974656 | Section 3. Inside the 308.20 allocation plus the 50 reserve. Each block is inside its own allocation. |
| Evidence spend from stage 2 on | 61.840040 + 88.974656 = 150.814696 | Section 3. |

T2 item 3, wire-log sums per evidence line (ready to copy): stage 2 61.840040; R-1 8.584376; R-2 6.619792; R-3
16.867320; R-4 28.353344; R-5 20.195320; R-6 8.354504; each equal to its spend-total delta: yes. I did not compute
RP-031 stage 1 or the 12-08 records.

## 5. Open questions for the lead

1. **Gap citation (affects the standing GO item 1, the end-check label and the disclosure text).** 39 of the 41
   gap-growth charges (1.542716 of 1.752356) are truncated answers priced from reported usage
   (real_validation.cpp:479-482). The ring books them as unbilled (key_ring.cpp:406, :646). They are not worst-case
   charges under :483-484. Should the RC1 disclosure cite key_ring.cpp:638-647 as well and describe the gap as
   "failed results charged to the share and not booked by the ring"? A related point: the provider does bill
   truncated answers, so the ring's spent understates billed usage. The MIDI gate "800 - ring spent since 22:45"
   (`OUT/midi/M4-run.log`) therefore overstates the remaining key credit. Since 22:45 that is by 1.363840 of
   research-share truncations, plus the engineering-share gap, about 4.888 by 08:48:28. The 503's 0.02104 may not
   have been billed at all.
2. **Correct disclosure-register R-3 item 6.** It says the 0.130600 ring hold has been held "since key-1's 400 on P022
   s2". The records show 0.130600 at 12-09 16:27:57, before stage 1, unchanged across R-1. The code releases a
   spend_limit reservation. What is its true origin? Is it a 12-08 legacy uncertain request, and is it the same
   request as the share's 0.137250, valued by a different estimator? Only the lead's spend file or ring ledger can
   say.
3. **Engineering reserved 0.191055 and ring reserved 0.331444** (`rulings-2026-12-10.md:121`). They appear in no
   snapshot read: at 08:48:28 engineering reserved is 0.000000 and the ring holds 0.147432. Which read gave them (time,
   file)? Was something in flight then, for example during M4? If they come from a later held state, which requests
   hold them? Note that 0.331444 - 0.147432 = 0.184012, close to but not equal to the 0.184320 M4 funk-1 single-call
   failures (`OUT/midi/M4-run.log`).
4. **The 0.137250 "legacy 12-08 stage-1 entries".** No record in MidiGenesis-out prints the share's reserved amount
   before 12-09 22:42:49. Which spend-file entries make it up (request ids, dates)? Will they ever be resolved, or do
   they stay held and disclosed as such?
5. **The F1-F4 fit log (S0, R0, reserve, included ranks).** It is not in `OUT/rc1-supp/room.log`,
   `OUT/rp031/stage2/room.log` or the committed `rp031-stage1-commands.md`. Where was it logged before R-1? Did S0 use
   the share's 0.137250 or the ring's 0.130600? CAPS is 499.00 either way.
6. **Which XC row owns this reconciliation?** In `x06-research-closeout-checklist.md:125-126`, XC-04 is the merge of main
   into research/paper and XC-05 is the governance/docs ctest. The "XC-04/05" label in the rulings and the disclosure
   register reuses those ids for spend. Should this go under XC-03 or the T2 verdict item 3, or should a new row be
   added?
7. **Text-snapshot labelling.** Stage 1 and stage 2 room lines call the ring's reserved "reserved" for the research
   share. Add one line to the run notes so no reader takes 0.130600 for the share's figure.
8. **Items 37-44.** Only items 37-41 are on research/paper. 42 and 44 are on main (43 reserved). XC-04's merge will
   bring them in. None changes this reconciliation.

## 6. Summary

The RC1 evidence lane reconciles to the cent. Research-share spent rose 61.840040 in stage 2 and 88.974656 in R-1..R-6.
Each block's rise equals its wire-log charges exactly, and each block stayed inside its allocation. The final research
figures (spent 219.371478, reserved 0.137250, room 279.491272) are confirmed. Key-1 carried everything up to R-1 run
#127, and key-2 carried everything after it. There was one rollover and no other switch. The ring's 0.130600 hold
predates RC1 stage 1, and the 503 added 0.016832. Two disclosure fixes are needed. First, the share-vs-ring gap
(1.752356 over the evidence lane) is mostly truncated answers that the ring does not book, not worst-case charges.
Second, the ring's 0.130600 is not from the R-1 400. The engineering 0.191055 and ring 0.331444 figures could not be
found in the records.
