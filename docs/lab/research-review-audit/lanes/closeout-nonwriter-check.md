# Closeouts: non-writer wording and second-person check (fill-runbook §7, §2.2, §8)

Checked 2026-12-11 (EST) by a research checker agent that did not write the closeouts. Text checked:
`lanes/exploratory-closeouts.md` at research/paper cf8770fee (blob sha256
e3342d10d96bf203c5da94721fa971d5229d6e4b1abb0427f41765a1abe51709) and
`specs/rp-207-exploratory-lane-closeout-reports/handoff.md` at the same commit. The writer is now applying
`s163-closeout-facts.md`; lines changed after cf8770fee are not covered here and get a range recheck.

Method: lead logs read at MidiGenesis-out 25b6248625f9d0e9ff1cd965a92186b25fce9f55 by exact path (root not listed, no
holdout path met). Each log's `git show` sha256 and working-tree sha256 were compared with the handoff first-seen lines
(the 11 lead logs: all equal). Numbers were traced to the cited path:line; sums, means and maxima were recomputed from
the room.log, O-run.log and P2/P5 index.csv rows where the log carries per-row amounts. Wire-only maxima (bench lines)
were not recomputed; they are marked "not traced" below. No wire, checkpoint, cells or result.json file was opened.
Nothing built, run or sent; no token; 0 USD. "CO" = exploratory-closeouts.md line; "HO" = handoff.md line.

Format: id | result | evidence | note

## Second-person checks

- S-01 | pass | HO:815-828 vs MidiGenesis-out 25b624862 | sha256 of room.log, RR-run.log, T1b-run.log, T1b-ext-run.log, O-run.log, P2-run.log, O-ext/index.csv, P5-run.log, P5-lead.log, P5/index.csv, addon-block.log equal at commit and in the working tree; first-seen time 14:45 is after the 14:40 P1 pins (HO:19).
- S-02 | pass | HO:28-38 | P1 pin table present; pins not re-run by this checker (closeout text and analysis-file pins are copied unchanged in CO:230-239, :322-324, :464-468, matching HO:34-38).

## Number traces (frozen ring, CO section 1)

- N-01 | pass | room.log:405-418; RR-run.log:2-4 | RR-1 times 12:44-13:23 / 13:23-14:02, W 202.612990, C 369.371478, S 219.371478 / 232.635402, key 3, rc 0, attempt-1 rc 97 at 12:40, driver shas, re-hash 46/46.
- N-02 | pass | HO:113-114; arithmetic | RR-1 billed 13.263924 + 13.942572 = 27.206496 (27.21); mean 0.2267, segment means 0.2211 / 0.2324. Max 0.6095 / 0.5509: not traced (wire only).
- N-03 | pass | room.log:419-424; HO:120 | RR-2 19:43-19:57, W 67.385080, S 246.577974, C 313.963054, rc 0, billed 5.523324, mean 0.0921. Max 0.1835 not traced.
- N-04 | pass | room.log:425-519 (per-brief lines) | RR-3: 30 briefs, 28 rc 0 / 2 rc 3 (P001, P011), W range 46.700690-46.700900, C range 298.802188-315.316412, S 252.101298; charged sum 17.056192, max 0.731652 (P025) = 0.7317.
- N-05 | pass | room.log:520-529; HO:122 | RR-4 20:45-22:32, W 56.092850, C 325.250340, S 269.157490, key 3, rc 0, billed 20.707780, mean 0.0690. Max 0.1815 not traced.
- N-06 | pass | room.log:530-625 | RR-5: 27 rc 0 / 3 rc 3 (P013, P025, P027), W and C ranges as written, S 289.865270; charged sum 16.687636, max 0.738164 (P017) = 0.7382.
- N-07 | minor fail | room.log:428 vs :429, :460 | RR-3 rc 3 citations point to the "failed brief, counted" lines (:429, :460); the rc lines are :428 and :459 (RR-5: :569, :606, :613 vs cited :570, :607, :614). Values right; line refs are the follow-on lines. Note only.
- N-08 | pass | T1b-run.log:1-10 | L1 09:47-10:13, W 189.551220, S 104.100844, C 224.100844, mw5 fa944a6c, effort medium, rc 0, usd 11.492732 (key 2 from HO:170-173).
- N-09 | pass | T1b-run.log:53-139 | L3, L4, L5: times, per-segment W, S, C (L4 215.763376 / 218.909660 / 222.759092), rc 0 each, effort medium / medium / high, mw5.3 c14bdabc, chain 8b17ad4f; billed and means match HO:116-118.
- N-10 | pass | T1b-run.log:141-178 | L6 19:06-19:41, S 176.544640, C 224.100844, key room 84.382244 (:170), PAUSE marker 19:18 (:158), chain stop 19:30 (:164), seg3 start 19:30 (:171), log-only alarm 1.000372 (:151-152).
- N-11 | FAIL (major) | T1b-run.log:165; rc1-operational-rules.md:18 | L6 seg3 ran under a changed driver (t1bseg.sh 0266fca5 / t1b-l3-l6.sh 8b17ad4f -> t1bseg580.sh 2006ccd7 / t1b-chain580.sh 5b3b9bfe). Rules file §6 splits a line when the driver changes, but CO:155-157 states the segments "share every recorded setting" and reports L6 as one line. L6 needs a seg1-2 / seg3 split, or a recorded ruling that this driver change does not count.
- N-12 | pass | room.log:636-727; HO:126-127, :143-148 | P3 segments: times, W/S/C, keys (3, then 5 from 09:29), rc, re-hash cites, rrx4/rrx5/rrx6, rvx5/rvx6, p3b-chain dbd3e178, reboot pause 00:30-09:09 (:655), cancelled reboot 09:48-09:58 (:674).
- N-13 | pass | arithmetic on HO lead table | P3 billed by segment 10.613120 + 3.584276 + 7.412400 + 6.799156 + 0.241624 + 14.825568 + 13.826404 = 57.302548; booked 0.246245 + 0.193080 = 0.439325; transfers 0.247196 and 0.091264 move cells between segments with no change to the totals; means 0.2358 / 0.2390 / 0.2316 / 0.2518 / 0.2416 / 0.2471 / 0.2304; cells 45+15+32+27+1+60+60 = 240. Maxima not traced.
- N-14 | minor fail | room.log:652 vs :661 | P3-34 seg1 "key 3 (room.log:652)": line 652 is the dry-run line and names no key; key 3 is on SUMMARY :661.
- N-15 | minor fail | CO:185-187 vs CO:193-194; addon-block.log:4, :6; dl:250 | P3:37 / P3:38 are "not run (funds: research share)" in CO:186 but "not run (cap)" in the balance line CO:193-194. The lead's words are "funds"; the balance line contradicts them.
- N-16 | pass | room.log:723-727; addon-block.log:25-26; dl:252 | RR-6B 13:02-13:13, W 67.385080, C 368.460555, key room 4.165776, S 364.294779, key 5, rc 3 at cap, billed 4.035544; RR-7C/8D/9C not run (funds) per dl:252.
- N-17 | pass | T1b-ext-run.log:1-93; addon-block.log:18, :21-24; dl:251 | T1b-ext times, W, S (192.260048 / 202.643608 / 212.845308), C (222.260048, 220.305168), mw5.4 9dfb3752, rc (P42@6 seg3 rc 3 :88), not-run T1B:43-46; billed 10.383560 + 10.201700 + 7.294084 = 27.879344; means 0.3461 / 0.3401. The rc 3 vs rc 5 conflict (addon-block.log:18) is stated as open (CO:227-228), not resolved: correct.

## Number traces (O, P5, P2, L2)

- N-18 | pass | O-run.log:1, :4-6, :11-12, :24, :1022, :1024 | O build label, binary 128b46a9, wrapper 56c45c59, order be395fc4, key 5, share cap 300.00, R 4.500000, N_O 39 to 1, first C 48.647145, 12:37-15:51, ENDED :1024 "rc 3 stops 15".
- N-19 | pass | O-run.log (counted) | 80 send-end lines; O 33 rc 0 / 7 rc 3, O-min 32 rc 0 / 8 rc 3; 40 cap-priority checks, all "O-min row runs"; 162 contention lines; 80 "a1 key key-5"; S-delta sum 48.677600, max 1.357576 p22_reggae-1_s5_O (1.3576); mean 0.6085.
- N-20 | minor fail | O-run.log:19-20 | "80 send-end lines, O-run.log:20 to :1022": the first send-end line is :19 (:20 is a BINARY-START line).
- N-21 | pass | P5-run.log:1-27; P5-lead.log:1-2; P5/index.csv | P5: both driver shas, order f2b3e1f1, briefs sha256, binary, arm order T N N T T N, per-row tokens, requests (sum 118), tool calls, repairs 0, S chain 48.677600 -> 52.479228, per-row billed (S deltas), C 53.667600, ENDED 18:48, MG-1101 not run, attempt 1 stopped 18:20 before any send. Wall seconds agree with the logged whole minutes; seconds not traced (wire only).
- N-22 | pass | P2-run.log:1-9, :173-174, :341, :343, :516-517; O-ext/index.csv | P2: brief-file shas, no-overlap 75 vs 375 / 0 / 0, driver c63e14ec, line 90.00, batch times, C at batch 03 142.479228, per batch and arm rc counts all as written, batch billed 25.592428 / 26.665928 / 23.894744 (25.59 / 26.67 / 23.89), total 76.153100, max 1.530236 p48 O, 150 rows key 5 attempt 1, no effort and no pause in the log.
- N-23 | pass | T1b-run.log:12-52 | L2: segment ranges and segments-file sha 980e6c1b (:21), fixed 14:08:34 before 14:08:36 (:21, :25), mw5.3, t1bseg fc929de1 17/17 (:14), fix 0266fca5 (:17), W and C per segment, study spend 25.091624 / 28.967480 / 33.491004 (= S - 104.100844), segment spends and S chain, tail alarms 0, GOs :20/:32/:43, run lock 12:50:32 (:15-16), effort medium; billed 12.194636 (log :50), mean 0.4065, max 0.708464 (:43) = 0.7085.

## Wording checks (FR-010 wording line, one per section)

- W-01 | pass | CO:264-279 | Section 1: every allowed sentence starts "Exploratory, not evidence: "; no confirmatory, significance, p-value, "better/improved/caused/reduced" or study-result wording; no verdict sentence (RR "replicated", t1b §6) used; no cross-lane comparison. Each table caption carries "exploratory, not evidence".
- W-02 | pass | CO:290-321 | Section 2 (O): two sentences, both prefixed; O + P2 pooled row stated as "not computed" with reason; rc 3 shown as counts only, not read as a model property.
- W-03 | pass | CO:341-389 | Section 4 (P5): no sentence beyond field values; caveat "costs from the optimised build, not frozen-build costs" present (CO:358); arms shown side by side without comparison.
- W-04 | pass | CO:399-430 | Section 5 (P2): field values only; "added after O started" label present; no "F vs O" wording; no pooled figure.
- W-05 | pass | CO:439-473 | Section 6 (L2): two prefixed sentences; no per-segment rate or segment comparison; pair results deferred to the T1b analysis.
- W-06 | note | CO:283, :332, :391, :432, :475 | The five wording-check lines still read "checker: owed". This file is the non-writer check; the writer (not this checker, who edits no closeout) should point those lines here.

## Unknown and unreconciled slots

- U-01 | pass | CO:89-143, :173, :205, :345-347, :361-366, :403-405, :449, :452 | Every slot without a lead fact reads "unknown (lead: no checkable citation)" or "unknown (field not named before the fill)" (S5/S8); none carries an estimated value. Wire response.truncated counts are labelled as plain wire counts, not as the S5 field.
- U-02 | pass | CO:209, :212-213, :221-228 | RR-6B and T1b-ext P42@6 cell counts, means and maxima stay "S4" and their balance is "unreconciled, under review"; no 0 is written.
- U-03 | pass | CO:303; CO:491-492; HO:64-66 | Key-5 optimised gap 4.608128 and key-3 gap 1.793488 are written "unreconciled, under review" as the lead gave them.
- U-04 | pass | CO:106, :109-113, :377-380 | Open items R-A and P5-A are stated as open with both outcomes, not settled by the writer.
- U-05 | minor fail | CO:35-36 vs CO:294, :345 | The Protocols table still reads "lead to confirm" for O and P5 while sections 2 and 4 cite febea772 / 6b5b274e from handoff H3. Not a filled estimate, but the two places disagree; update the table or cite H3 there.

## Totals

36 checks: 29 pass, 1 note (W-06), 6 fail: N-11 (major: L6 driver change not split, rules file §6), N-15 (minor: P3:37/38 "funds" vs "cap"), and minor citation or consistency fails N-07, N-14, N-20, U-05. No wording failure. Rechecks owed: the writer's changed ranges after cf8770fee.

## Range recheck of the fill at bd38525d0 (2026-12-11, after 15:58 EST)

Text: `lanes/exploratory-closeouts.md` and the appended end of `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`
(lines 884-953) at research/paper bd38525d0. Only the ranges the coordinator named were rechecked. Lead facts file
`C:/GIT/MidiGenesis-tmp/s163-closeout-facts.md` re-hashed: c8f39c83...c789, 140 lines, equal to CO:507 and the handoff.
Wire and checkpoint files were opened only to count `stop_reason` and dispatch rows (MidiGenesis-out 25b624862 by exact
path). No holdout path was met. Nothing was sent or built, and no token was used.

Earlier findings:

- R-01 | pass | CO:159-162, :143-156, :165-169, :283 | N-11 fixed: L6 is now two lines (seg1-2, seg3) with the driver change cited (T1b-run.log:165). Seg1-2 billed 5.191132 + 5.795056 = 10.986188 (:149, :160), mean 0.5493; seg3 4.729220 (:173), mean 0.4729; requests 117 + 52 = 169; balances 20 and 10. The new maxima (seg3 0.7656) were not traced.
- R-02 | minor fail | CO:143-156 L6 seg1-2 "Start / end" cell | "chain stopped at the seg2/seg3 boundary 19:30 (:158, :163)": :163 is "seg2 END; next: seg3"; the chain-stop line is :164.
- R-03 | pass | CO:198-200 | N-15 fixed: P3:37 and P3:38 now read "not run (funds: research share)", matching addon-block.log:4, :6 and dl:250.
- R-04 | pass | CO:128, :179-180, :304 | N-07, N-14 and N-20 fixed: rc lines room.log:428, :459, :569, :606, :613; P3-34 seg1 key at :661; O send-end lines :19 to :1022.
- R-05 | pass | CO:35-36; handoff 921-923 | U-05 fixed: protocol shas febea772db7773e2 (2ae08d24d) and 6b5b274e0d5ef5f8 (beedadd2d), by the method the handoff names. I did not re-hash them.
- R-06 | pass | CO:291, :340, :405, :446, :489 | W-06 fixed: all five wording lines point to this file at ef9484e8c and say rechecks are owed for ranges changed after cf8770fee. Both points now hold.

Owner ruling (R-A, P5-A):

- R-07 | pass | CO:103, :109, :112-116, :362, :385-394, :508; handoff 938-940 | The quoted words are exactly "yes, count it as the same run", in all five places, with "relayed verbatim by the PM (asked about 15:50 EST 2026-12-11)". R-A (60 RR-1a cells) and P5-A (6 P5 rows) are closed as the same run and keep the class finished. The checker can match only the wording the coordinator gave; no committed owner or PM line holding the ruling was cited or checked.
- R-08 | note | handoff 887-888 vs 938-940 | The handoff first records the instruction "the class-4 question (R-A, P5-A) stays open for the research lead", then closes both items on the owner ruling. The order makes sense, but no research-lead line is cited. Research lead to confirm that the owner ruling replaces that step.

Truncation counts (stop_reason definition):

- R-09 | pass | wire.jsonl counts | Wire result rows with `"stop_reason":"max_tokens"`, with the rows that also carry `response.truncated` in brackets: RR-3 89 (2), RR-5 84 (4), O 15 (7) over 80 row folders, P2 59 (18) over 150 row folders. Every count matches CO:131, :313, :426. The rest also match: RR-4 1 (1), RR-1a/1b/RR-2 0, T1b L1-L4 0, L5 2 (1), L6 1 (1, utc 00:17:36Z = 19:17:36 EST, inside seg1), L2 0, P3 segments 0, RR-6B 0, P41@6 0, P41@12 0, P42@6 1 (0), P5 0.
- R-10 | pass | CO:83-86, :313, :426 | The definition is stated: CO:83-86 defines truncated role answers as wire rows with `stop_reason` `max_tokens` and gives the `response.truncated` subset beside it. The O and P2 rows repeat it in words. The ring table cells give the bare numbers under that section note.

Joins and rc layers (lead facts §1-§2):

- R-11 | pass | RR-6B checkpoint.jsonl:169-170; wire.jsonl | 85 checkpoint and 84 wire dispatches. The extra row, claude-tools\|P022\|57#1, is followed by `before_sending` true, `budget.cost`. 43 cells dispatched, 42 sent. Planned 60 = 30 prompts x seeds 57,58 (rrx2.sh:95). Balance 42 + 18 not run (cap); mean 4.035544 / 42 = 0.0961. Max 0.2091 not traced.
- R-12 | pass | P42at6 checkpoint.jsonl:96, :207-210; wire.jsonl | 105 checkpoint and 103 wire dispatches. Two `before_sending` `budget.cost` refusals (P022#4, P023#1); P010#2 response.tool_input (sent). 22 cells sent, balance 21 + 8 not run (cap) + 1 stopped mid-cell = 30; mean 7.294084 / 22 = 0.3315. Max 0.5652 not traced.
- R-13 | pass | CO:215-216, :233-236; s163 facts §1-§2; room.log:725, :727; T1b-ext-run.log:88-89; addon-block.log:18, :26 | The rc layers match the lead facts: RR-6B binary 3, driver 9 (rlib.sh:12), block exit 6 (addon-block5.sh:110); P42@6 seg3 binary 3, driver and block 5 (t1bext-seg2.sh:33, addon-block4.sh:104). I did not open the TMP script lines (rlib.sh, addon-block*.sh, t1bext-seg2.sh); those come from the lead facts.

Frozen-sha citations (3190b5597, `tests/tools/real_validation.cpp`):

- R-14 | pass | git show 3190b5597:tests/tools/real_validation.cpp | :501 `o["stop_reason"]`; :518 `if (!r.ok)` with :519 failure_code, :520 failure_kind, :521 failure_message (so ":519-521 only when not ok" holds); :555-561 results array (pushed at :560-561); :2988-2989 plan failure_kind and failure_code; :3144 `g["tool_loop_failures"]`.
- R-15 | pass | rc1-supp/operator-binary.log (sha256 f20dde40...), midi/operator-binary.log (42b1ca81...) | Hashes equal the handoff first-seen lines. Every `binary_sha256=` entry is 379ee27670b0...eb741 (267 in rc1-supp; 381 in midi), apart from the one preflight entry 47486310... T2 entries do not use this field form; CO:79-86 names that exception.

Recheck totals: 15 checks: 13 pass, 1 note (R-08), 1 minor fail (R-02, a citation one line off). Not traced: the new per-cell maxima (wire only), the P5 result.json fields (CO:369-374, :385-389) and the TMP script lines.
