# Draft: RC1 disclosure register, addendum items 7 onwards (2026-12-10)

Status: draft by a research agent, 2026-12-10 (written about 09:00 EST). Doc-only. Nothing in
`docs/lab/research-review-audit/rc1-disclosure-register.md` or any frozen file was edited. The research lead decides
what goes into the register, and in what words.

Scope: every event since the register's last item (item 6, R-3 P010 HTTP 503, commit 15394c207, 23:47 EST
2026-12-09), up to the last line of `rc1-supp/room.log` (08:22:19 EST, sentinel) and the R-5 D1 rank log (08:27:54
EST). Two short sections at the end cover the offline lane and the run-data backup, because they also ran in this
window.

Sources (all read-only; process fields only). `OS` = `C:/GIT/MidiGenesis-out/rc1-supp`.
- `OS/room.log` (401 lines), `OS/*-endcheck.txt` (110 files), `OS/operator-binary.log`, `OS/R5-D2-rank/rank-run.log`,
  `OS/R5-D2-rank/P0nn/rank.stderr.txt` (error text only), the spend-total JSON snapshots, `OS/runner/SHA256SUMS`.
- `wire.jsonl` of the R-3, R-4 and R-6 brief folders, read through a field filter (event, id, ok, http_status,
  failure_kind, failure_code, usage_reported, charged_usd, worst_usd, request_id, utc). No response text, plan, MGL,
  MIDI, rank.json, pool.json, metric or score was opened.
- `C:/GIT/MidiGenesis-out/midi/*-run.log` (searched for key events only) and `C:/GIT/MidiGenesis-out/rc1/offline/operator.log`.
- `tests/tools/real_validation.cpp:476-486` at 3190b5597 (charge rule).
- Committed research rulings: `docs/lab/research-review-audit/rulings-2026-12-10.md` (1f7e42698, 0f1d464ec,
  886e186f3).

Times are EST. Wire times are converted from UTC (EST = UTC - 5 h).

## Proposed text (paste after item 6)

### Addendum 2026-12-10: R-1 end, R-2 to R-6, D1 (items 7-17)

These are run-notes disclosures, not deviation rows, unless an item says otherwise. No protocol term changed.

7. **R-1 end (finalises items 1-5).**
   - **Fact:** segment 2 ran 22:45:40-22:53:02 on key-2, rc 0, 26 cells. End check clean at 22:54:05 (`OS/R1-endcheck.txt`; room.log 22:54:05).
   - **R-1 totals:** 64 cells in segment 1 (63 completed, P022 s2 refused) plus 26 in segment 2 = 90 of 90. Spend 5.947180 + 2.637196 = 8.584376 USD (allocation 21.55).
   - **Segment 1's charge:** room.log 22:37:14 logs segment 1 as 5.75858 USD. The end check's 5.947180 adds P022 s2's worst case of 0.188600 (item 3).
   - **Segment 2:** ring reserved stayed 0.130600, the gap grew 0.000000, and the lock was free at 22:54:05.
   - **Correction kept beside the original:** room.log 22:37:14 says the HTTP 400 came on key-2. The lead's 22:43 and 22:44:44 lines correct this to key-1, as item 1 already states.
   - **Rule:** items 1-3; standing rule on key switching (rc1-supplement-block-checks.md, owner 23:00 EST).
   - **ITT:** unchanged from item 3. P022 s2 is operational missingness, excluded from ITT, with a sensitivity row counting it as 0. The 63 loop_limit cells count as failures (item 4).

8. **Key switches since item 6: none.**
   - **Fact:** every R-2..R-6 end check reports "active key key-2". The spend-total snapshots at 06:23 (`OS/R6-C4-P015-spend-after.json`) and at 08:27 (`OS/R5-D2-rank/spend-before.json`) show `"active":"key-2"` and `"rollovers":1`. The one rollover is item 1's key-1 to key-2.
   - **Other logs:** no usage-limit 400, no `studio keys caps` line and no ks.sh switch appears in room.log or in the MIDI lane logs through M4 (08:49:46). The local cap on key-2 is still 200 USD (restored 22:44:44, item 2).
   - **Watch item:** the M4 gate line at 08:49:46 implies about 164.64 USD of ring spend since 22:45 (800 - 635.36). A pre-dispatch `key_cap_reached` rollover to key-3 is therefore likely soon. Under the standing rule this rollover is not a STOP, but it must be logged here with its time and run#.
   - **Rule:** standing rule on key switching, item 3 ("each switch is logged ... goes into the RC1 disclosure register addendum").
   - **ITT:** not applicable.

9. **Failed-after-send requests charged at worst case: none since item 6, apart from P010 itself.**
   - **Fact:** across the R-2..R-6 wire logs, only two results are refused after sending with no usage reported. The first is R-1 run#127, P022 s2: HTTP 400 spend_limit, request `req_011ChsM235NjRqw4gHuqDbnP`, charged 0.188600. The second is R-3 P010 run#10: HTTP 503, `req_011ChsSMHWeP1NfxBr7H7tcc`, charged 0.021040 = its dispatch worst case (item 6).
   - **Totals:** these are the only worst-case charges in the supplement, 0.209640 in all. The ring hold they left is 0.147432 (0.130600 + 0.016832). It is unchanged on every end check from P011 through R-6 P015, and at 08:27.
   - **Blocks with none:** R-2, R-5 and R-6 have none. R-4 has none.
   - **Rule:** real_validation.cpp:483-484 at 3190b5597 ("sent without reported usage: charged at the worst case"). K07 reading of item 6.
   - **ITT:** as items 3 and 6.

10. **Truncated role answers with no answer, charged at reported usage and counted as share-vs-ring gap (new class; 33 requests, 1.363840 USD).**
    - **Fact:** 33 aisong role requests came back HTTP 200 with `stop_reason` max_tokens and the following fields: `ok` false, `failure_kind` limit_exceeded, `failure_code` response.truncated ("the output limit was reached before any answer was produced"), and `usage_reported` true.
    - **Charges:** each was charged from its reported usage (real_validation.cpp:479-482 at 3190b5597), below its dispatch worst case. For example, R-3 P007 run#19 was charged 0.031000 against a worst case of 0.037755.
    - **End checks:** each request's charge appears in its brief's end-check line "gap growth ... = worst-case charges on refused results", listed by run#, and each line PASSed.
    - **Mislabel:** the label "worst-case" is wrong for this class. These requests were sent, answered and charged at usage. They were not failed-after-send requests. Standing GO item 1 permits gap growth only for "code-documented worst-case charges (real_validation.cpp:483-484)", so its wording does not literally cover them.
    - **Briefs:** every brief in the table below ended rc 0 with `plan.status` proposed, and none was resent. These requests are also counted in the brief's S2 tally.

    | Block / brief | run# | time (EST) | charged | dispatch worst | request id |
    |---|---|---|---|---|---|
    | R3-C3-P007 | 19 | 12-09 23:41:49 | 0.031000 | 0.037755 | req_011ChsRzgPUmenjUnxEcRh4i |
    | R3-C3-P011 | 21 | 12-09 23:53:21 | 0.034556 | 0.041900 | req_011ChsSsjiKbZUWJ2vL7tgtY |
    | R3-C3-P014 | 17 | 12-09 23:58:16 | 0.050044 | 0.059635 | req_011ChsTFT16usm3orZ655WXq |
    | R3-C3-P019 | 9 | 12-10 00:06:02 | 0.042876 | 0.051980 | req_011ChsTqmazpdxghL6CaiH4a |
    | R3-C3-P021 | 20 | 12-10 00:09:44 | 0.032140 | 0.038765 | req_011ChsU8ApSP4hHWXfDwpscb |
    | R4-Chigh-P002 | 5 | 12-10 02:48:48 | 0.010776 | 0.013110 | req_011ChsgFgYTJsLxnNteKKdqV |
    | R4-Chigh-P002 | 8 | 12-10 02:48:57 | 0.051620 | 0.062565 | req_011ChsgGLoL8vH6D6AbYx6t2 |
    | R4-Chigh-P002 | 23 | 12-10 02:49:43 | 0.036184 | 0.044275 | req_011ChsgKjXQKzDosCKXNziG8 |
    | R4-Chigh-P004 | 3 | 12-10 02:54:23 | 0.025656 | 0.031340 | req_011ChsggNo4Pq58aA4sJ7H9q |
    | R4-Chigh-P005 | 21 | 12-10 02:59:08 | 0.036376 | 0.043550 | req_011Chsh3PDgs64nCbegxTBa2 |
    | R4-Chigh-P006 | 17 | 12-10 03:00:39 | 0.049876 | 0.059290 | req_011ChshA5mu2rLvQ12i2SxQV |
    | R4-Chigh-P007 | 16 | 12-10 03:04:36 | 0.036332 | 0.044195 | req_011ChshTYopFNQFh9sLkpH5m |
    | R4-Chigh-P008 | 18 | 12-10 03:06:58 | 0.079892 | 0.099540 | req_011Chshe1JnrMFffuPR9m56D |
    | R4-Chigh-P009 | 17 | 12-10 03:11:57 | 0.033592 | 0.040960 | req_011Chsi26f7vxgq8icwGQqKB |
    | R4-Chigh-P009 | 20 | 12-10 03:12:08 | 0.032840 | 0.039675 | req_011Chsi2smG1gQR8vD62nAFg |
    | R4-Chigh-P010 | 21 | 12-10 03:14:36 | 0.034180 | 0.041475 | req_011ChsiDq84braLTpB25ZRJa |
    | R4-Chigh-P011 | 17 | 12-10 03:18:14 | 0.081704 | 0.101880 | req_011ChsiVroDnGyer8sC55yh9 |
    | R4-Chigh-P014 | 16 | 12-10 03:25:17 | 0.031160 | 0.039415 | req_011Chsj35QMm8W8wyGbRnvcq |
    | R4-Chigh-P015 | 17 | 12-10 03:28:58 | 0.049728 | 0.058965 | req_011ChsjKLTgGztuaXWqSAk9x |
    | R4-Chigh-P015 | 20 | 12-10 03:29:09 | 0.031628 | 0.038415 | req_011ChsjLAoXcLHVB8NufXV4z |
    | R4-Chigh-P016 | 17 | 12-10 03:30:42 | 0.083400 | 0.103860 | req_011ChsjT18JtXvwFwAB65oPK |
    | R4-Clow-P016 | 18 | 12-10 03:32:34 | 0.028016 | 0.034670 | req_011ChsjbH6xZ97GJ9jTXwLtw |
    | R4-Chigh-P017 | 24 | 12-10 03:36:16 | 0.039244 | 0.047195 | req_011ChsjsbYvCWmopu4STDrEB |
    | R4-Chigh-P018 | 16 | 12-10 03:37:34 | 0.032240 | 0.039545 | req_011ChsjyMahvZSfJMBGcWvHb |
    | R4-Chigh-P020 | 8 | 12-10 03:42:27 | 0.043400 | 0.052785 | req_011ChskLyTYfM4fbyj41BUef |
    | R4-Chigh-P021 | 3 | 12-10 03:46:47 | 0.029684 | 0.036375 | req_011ChskgBLTBkdDUQZFDJmqJ |
    | R4-Chigh-P022 | 18 | 12-10 03:49:24 | 0.049472 | 0.058990 | req_011Chsksj6Ty2FpGUYJNK4pa |
    | R4-Chigh-P022 | 21 | 12-10 03:49:36 | 0.032660 | 0.039555 | req_011ChsktZmf3f6bAbfQUNJ71 |
    | R4-Chigh-P023 | 17 | 12-10 03:52:36 | 0.082036 | 0.102030 | req_011Chsm7qwN5K35s8dnvhYRy |
    | R4-Chigh-P024 | 5 | 12-10 03:54:09 | 0.012912 | 0.015365 | req_011ChsmEkm1RhfoT8QjutUzf |
    | R4-Chigh-P028 | 20 | 12-10 04:07:33 | 0.034432 | 0.041630 | req_011ChsnG37uMLNyjUAwcyQgM |
    | R4-Chigh-P029 | 17 | 12-10 04:11:42 | 0.051676 | 0.061165 | req_011ChsnaLAaiPSzNvRECG6MD |
    | R6-C4-P008 | 23 | 12-10 06:11:28 | 0.032508 | 0.040095 | req_011Chswi47xLJhu5jinRzYB4 |

    - **Per block:** R-3 5 requests, 0.190616; R-4 C-high 26, 1.112700; R-4 C-low 1, 0.028016; R-6 1, 0.032508. Total 33, 1.363840.
    - **Rule:** S2 (fcb838c67): truncated answers are counted as a number only; they are not a stop and do not change the cell, and their cost counts. K06 holds: on every end check, the research delta equals the wire charge.
    - **Proposed reading for research to confirm:** the standing-GO gap clause covers charges, listed by run#, on results the frozen binary marks `ok` false after sending, at whichever charge real_validation.cpp:476-486 applies. Usage-based (:479-482) and worst-case (:483-484) charges are both covered. Any other gap growth is still a stop. The share-vs-ring gap these requests leave goes to XC-04/05 together with items 3 and 6.
    - **ITT:** none. The brief's outcome is whatever the run recorded (rc 0, plan proposed). The truncated role answer is part of that outcome, not missing data.

11. **R-3 ran in three segments (P001-P010, P011-P018, P019-P030).**
    - **Fact:** after item 6's stop (23:46:30), R-3 resumed at P011 at 23:51:33 with a re-hash of 46/46.
    - **False stop after P018:** at 00:04:35 the chain stopped after P018 with "process still running" (room.log 00:04:35 STOP; CHAIN2 r3 rc=9). The lead's correction at 00:05:03 says the name-only process check matched slot-8's Round 8 test binary (`.claude/worktrees/slot-8/build/.../mg_qt_tests.exe`, PID 3824), not a paid-lane process.
    - **Fix and resume:** P018's end check had passed with fails 0. The check became path-based (frozen bin-root or reserve build only). R-3 resumed at P019 at 00:05:14, after a re-hash of 46/46.
    - **Close:** R-3 END CLEAN at 00:24:46; lock free at 00:24:44; 30/30 briefs.
    - **Disclosure line:** "A Round 8 build slot was running product tests on the same machine during R-3. This is allowed: Round 8 runs in parallel with the paid lanes. A lead-script process check mistook its test binary for a paid process and stopped the chain for 39 s. No request was in flight and nothing was resent."
    - **Rule:** K12 (no resend); K02.
    - **ITT:** none. No brief was affected.

12. **MIDI-lane songs inside the R-3 pause; block order.**
    - **During the pause:** between R-3 P010's end (23:46:30) and R-3's restart (23:51:33), M1 ran two songs, house-1 s1 and s2, on the engineering share (`midi/M1-run.log` 23:47:11-23:51:29, label "MIDI lane, engineering share; not evidence"). The lead paused M1 at the song boundary for R-3, citing research ruling 15394c207.
    - **One stream held:** no two paid processes overlapped. P010 ended 23:46:30, M1 started 23:47:11, M1's second song ended 23:51:29, and R-3 restarted at 23:51:33.
    - **Later order:** M1's rest (M1c-1..10, 00:27-01:24) and the T1 MIDI-lane study (T1-s2 to 02:04:56, T1-s3 to 02:44:48) ran between R-3 and R-4. R-4, R-5 and R-6 then ran back to back (02:44:51-06:23:07), and M2 began at 06:26.
    - **Rule:** K08 as amended by the standing GO's interleave item 4 (322862a25; one MIDI batch between R blocks, subject to the credit rule). M1 starting inside an R block's stop, rather than between blocks, is a departure from that order, made under ruling 15394c207. Disclose it; it touches no RC1 cell.
    - **ITT:** none. MIDI songs are not RC1 entries.

13. **rc 3 cells under the 1386e257b rule (failed briefs, counted).**

    | Block | Brief | End (EST) | plan.status | charged | room.log line |
    |---|---|---|---|---|---|
    | R-3 (medium) | P017 | 12-10 00:02:51 | refused | 0.155300 | "rc 3 under K02 ... failed brief, counted" |
    | R-4 C-low | P002 | 02:50:22 | refused | 0.113004 | same |
    | R-4 C-low | P004 | 02:56:06 | refused | 0.119920 | same |
    | R-4 C-low | P007 | 03:03:19 | refused | 0.129380 | same |
    | R-4 C-low | P011 | 03:16:49 | refused | 0.097804 | same |
    | R-4 C-low | P012 | 03:20:54 | refused | 0.104632 | same |
    | R-4 C-low | P013 | 03:21:35 | refused | 0.124912 | same |
    | R-4 C-low | P015 | 03:27:43 | refused | 0.112628 | same |
    | R-4 C-low | P019 | 03:39:57 | refused | 0.125112 | same |
    | R-4 C-low | P022 | 03:50:25 | refused | 0.100840 | same |
    | R-4 C-low | P023 | 03:51:03 | refused | 0.125964 | same |
    | R-4 C-low | P024 | 03:55:53 | refused | 0.131620 | same |
    | R-6 (medium) | P001 | 05:59:50 | refused | 0.130880 | same |

    - **Fact:** each of the 13 end checks (`OS/<block>-endcheck.txt`) shows the following: replay refused 0; dispatched without result 0; wire replay refused 0; uncertain_not_resent 0 (allowed 0); model claude-opus-5-5; no offline fallback; research delta = wire charge; ring reserved unchanged; gap growth 0.
    - **Charges:** R-4 C-low's 11 charges sum to 1.285816. They count toward the S1 thresholds and the block spend.
    - **Rule:** K02 with 1386e257b, confirmed for R-4 C-low in rulings-2026-12-10.md item 4 and for R-6 P001 in item 2b. R-3 P017 is under the same rule (the room.log 00:02:51 line). No separate research audit line for R-3 P017 was found; see "Records not found".
    - **ITT:** each is a failed brief under ITT and is not re-run. Rulings item 4 already records the per-effort count for R-4 C-low as descriptive only, not a test. This draft adds no outcome reading.

14. **E2 re-size lines: no block was cut.**
    - R-2 A-high: m6 = 0.173660, so n = min(30, floor(19.77 / 0.347320)) = 30. Logged at 23:07:05, before cell 7; the second line started at 23:07:10.
    - R-4 C-low: m6 = 0.484328, so n = 30. R-4 C-high: m6 = 0.731684, so n = 30. Both were logged at 03:02:38, before brief 7 (R4-Clow-P007 started after 03:02:38).
    - **Rule:** E2; ruling 5 of the block-check file.
    - **ITT:** not applicable. Every planned cell and brief was started (R-2 30 + 30; R-4 C-low 30/30 and C-high 30/30, room.log 04:15:12).

15. **S1 room checks: no room stop. Time stops: none.**
    - **S1:** each R-3, R-4 and R-6 brief has an S1 line reading "-> run". The room fell from 353.261760 (R-3 P001) to 280.079040 (R-6 P015, per rulings item 2b).
    - **Thresholds:** 5.00 before the first medium or low brief, 10.00 before the first high brief, then 2 x the largest charged brief so far.
      - R-3: 5.00, 1.16, 1.20, then 1.50 for the other 27 briefs.
      - R-4: the block-wide maximum after the first brief of each effort: 1.06, 1.17, 1.46 from C-high P004, and 1.63 from C-low P008 onwards. This is the larger of the two maxima the rule allows.
      - The failed briefs (R-3 P010 and P017, and the R-4 C-low rc 3 briefs) count toward the maxima, but none raised them.
    - **Times:** every line ended by 06:23:07 on 2026-12-10, far before the K13 stops (22:00 / 22:30 / 23:59 EST on 2026-12-12).
    - **Rule:** S1; K13.
    - **ITT:** not applicable.

16. **R-5 D1 offline rank: four script attempts failed before any rank ran; 10 briefs had no candidate.**
    - **Failed attempts** (`OS/R5-D2-rank/rank-run.log`):
      - 08:26:59, 08:27:14 and 08:27:23: the lead's loop read brief names with CR line endings. Each logged 30 lines of rc=1 and ranked nothing (lead lines 08:27:13, 08:27:22, 08:27:40).
      - 08:27:41: the loop never started, because of a Python syntax error in the lead script (lead line 08:27:51).
    - **Fifth attempt:** 08:27:51-08:27:54. It ran `studio lab rank` once per brief: 20 briefs rc 0 and 10 briefs rc 5. The 10 are P001, P011, P016, P018, P019, P021, P022, P023, P024 and P025. Their stderr reads `studio.validation.lab.pool_file: pool.json: key 'candidates' must be a non-empty array`, because those briefs have no plan.
    - **Spend:** research and reserve shares were unchanged across all five attempts (`spend-before.json` and `spend-after.json` are byte-identical). M3 was running on the engineering share at the same time.
    - **Timing:** D1 ran after R-6 and after the sentinel (08:22:19). This fits D1's rule ("after the paid line"). The room.log 05:59:06 line had deferred it until the exact rank line was fixed (rulings item 3).
    - **Rule:** D1; rulings items 3 and 3b (rc 5 is "that brief's result, not a stop"; D1 PASS).
    - **ITT:** an rc 5 brief has no ranked plan. Its D1 result is recorded as "no candidate", not as missing, consistent with the ITT failures of its 10 cells in R-5.
    - **Disclosure line:** "D1 was run by a lead script, after four failed script attempts that sent nothing and ranked nothing. Pools were built per brief from the R-5 plans that exist."

17. **Block spend and the research sentinel.**

    | Block | Research spend (USD) | Allocation |
    |---|---|---|
    | R-1 | 8.584376 | 21.55 |
    | R-2 | 6.619792 (A-low 2.529672, A-high first 6 0.709100, A-high rest 3.381020) | 29.66 |
    | R-3 | 16.867320 | 46.17 |
    | R-4 | 28.353344 | 138.51 |
    | R-5 | 20.195320 | 49.23 |
    | R-6 | 8.354504 | 23.09 |
    | **Total** | **88.974656** (130.396822 before R-1 to 219.371478 after R-6) | |

    - **Totals:** every block is inside its allocation.
    - **Research share at 06:23 and 08:27:** spent 219.371478, reserved 0.137250. The reserved amount is the legacy 2026-12-08 stage-1 entries, "pending unchanged" on every end check.
    - **Sentinel:** the lead wrote it at 08:22:19 (room.log). Its content is 499.00, the cap, not the room.
    - **T4 room:** restated in rulings item 2b as 499.00 - 219.371478 - 0.137250 = 279.491272 USD.
    - **Rule:** K06, F4; standing GO amendment item 3; T4.
    - **ITT:** not applicable.

### Offline lane in the same window (for the operator record; item 18)

18. **E15-r3 timed out; E32-r2 analysis error; E04 held.** (`C:/GIT/MidiGenesis-out/rc1/offline/operator.log`)
    - **E15-r3:**
      - It ran 21:44:23 to 01:00:26 and ended rc 3, outcome selfcheck_failed, reason "runner timeout" (3 h 16 min under load).
      - Ruling (rulings item 5): attempt 4 runs in Sunday's quiet window. Attempts 1-3 and their causes are disclosed, and the attempt count goes into the entry's status line.
      - This supersedes the end of the register's "offline root" disclosure line 5, "... and ran as E15-r3". Suggested addition: "E15-r3 then timed out under load (rc 3, runner timeout); attempt 4 runs in the quiet window."
    - **E32-r2:**
      - It ran 01:00:27-01:07:50: run_failed, result not_run, reason `analysis_error: RuntimeError`.
      - It was recorded not_run at 08:51:34 under rulings item 5. The lead filed a Round 8 defect item because the error carries no message and no input line.
    - **E04:** held. The two log lines give different reasons: "research condition d: corpus sources" at 01:00:27, and "quiet window" at 08:51:34. The register should state one reason; see "Records not found".
    - **Rule B gap:** both lines record "concurrent paid line: room.log:21:29:37 var-a start". That is the paid line at each entry's start time, or earlier. E15-r3 overlapped stage 2, R-1, R-2, R-3, M0 and M1; E32-r2 overlapped the M1c MIDI lines. Rule B ("each operator line records the concurrent paid line by name") is met only for the start time.
      - Suggested disclosure: "For long offline entries the operator line names the paid line running at the entry's start only. Other paid lines that ran during the entry are listed from room.log and the MIDI run logs."
    - **ITT:** not applicable (offline entries; E32 not_run with reason; E15 pending).

### Run-data backup (item 19)

19. **Backups were not pushed between 01:07 and 08:48; E32-r2's bundle is not in the run repository.**
    - **Fact:** MidiGenesis-out commit 235d633f (08:48) says that 55 automatic backups from 01:22-08:38 did not push. The cause was `rc1/offline/E32-r2/bundle.zip` (358 MB), which is over GitHub's 100 MB file limit and blocked every push from 01:07 onwards.
    - **Fix:** the backups were re-made as one commit without that file. The file stays on disk and is excluded locally.
    - **Effect:** this bears on the "experiments done" item 2 (every record saved to MidiGenesis-out with its sha256 index). E32-r2's bundle needs a recorded sha256 and a stated storage place other than the repository, or an exclusion note.
    - **ITT:** not applicable.

## Fill-ins for earlier register text

- "Runner binary provenance" line 2 has two placeholders:
  - rv2.sh sha256 is `a7d15e0ca236026af05d42313564fc11dfdf98470e88cdc21f9b50656977f600` (`OS/runner/SHA256SUMS`, re-hashed now: equal).
  - me2.sh is `ba8af076b4a1e26db346b4072938fba858fc19bfddf0e949ed1ee4ef8e672cbd`.
  - Last MidiGenesis-out commit touching them: dcb10585 (2026-12-09 21:07, "hard-coded operator log paths").
- operator-binary.log has 118 lines (107 aisong, 8 bench, 2 spend-total, 1 preflight). Every line's binary_sha256 equals the expected value 379ee276...1741 at manifest cddd8b152. There are 0 mismatches.

## Records not found (the register should carry these once found)

1. **Research T3 status lines for R-1 to R-5.** Only R-6 T3 (rulings item 2b) and the D1 audit (item 3b) are committed. None was found for R-1..R-5, nor for R-3 P017 under 1386e257b. The research K09-K11 hash results per block, the songs/index.csv re-check (K10) and the "lock free" acknowledgements are missing for the same blocks.
2. **Binary provenance of D1.** operator-binary.log covers mg_qt_tests.exe only. No per-invocation sha256 of the frozen `midigenesis_ws` used for `studio lab rank` was found, and rank-run.log does not record the exact command line. Ruling 3 names the binary and the line, but the run record does not show them.
3. **Leftovers of the failed D1 attempts.** It is not recorded whether the attempts at 08:26:59, 08:27:14 and 08:27:23 wrote or overwrote files in `OS/R5-D2-rank/P0nn/`. Only the first attempt's note says "no rank.json". All files now date from 08:27.
4. **Ring reserved 0.331444 and engineering reserved 0.191055** (rulings item 2b). The last rc1-supp reading is 0.147432 at 08:27 (`OS/R5-D2-rank/spend-before.json`). The growth after that is not in rc1-supp and presumably comes from the MIDI lane. The record of each hold (run#, request id, amount) was not found.
5. **Share-vs-ring gap reconciliation.** In spend-total, shares_spent - ring_spent is 0.590874 before R-1 segment 2, 3.841542 at 06:23 and 6.271922 at 08:27. The R-block items above account for 0.209640 (worst case) plus 1.363840 (item 10) of research-lane growth. The rest sits on the engineering share (MIDI lane), outside this register, and goes to XC-04/05. No combined per-run# list was found.
6. **P010 ring hold.** Why the ring hold (0.016832) differs from the run's charge (0.021040) is still open (item 6, XC-04/05).
7. **E04's hold reason.** Two different reasons are logged (item 18). No ruling picks one.
8. **E32-r2 bundle.zip sha256.** No recorded sha256 or storage location was found outside the local disk (item 19).

## Summary

- **Key switches:** none since item 6. Key-2 has been active throughout. The ring shows 1 rollover (key-1 to key-2, item 1). A `key_cap_reached` rollover to key-3 is near and must be logged when it happens.
- **Failed-after-send requests at worst case:** only P022 s2 (0.188600) and P010 (0.021040). Ring hold 0.147432.
- **New class (item 10):** 33 truncated role answers with no answer (ok=false, usage reported) charged 1.363840 USD at usage. The end checks label them "worst-case", which they are not, and the standing GO's gap clause needs a reading that covers them.
- **rc 3 cells:** 13 briefs (R-3 P017; R-4 C-low P002, P004, P007, P011, P012, P013, P015, P019, P022, P023, P024; R-6 P001), all under 1386e257b, failed under ITT.
- **E2, S1 and time stops:** E2 kept n = 30 everywhere; there were no room stops and no time stops. All R blocks are inside their allocations (total 88.974656).
- **Other non-routine events:**
  - R-3 ran in three segments, including a 39 s false stop caused by a Round 8 slot test binary.
  - Two M1 songs ran in R-3's pause.
  - D1 needed four failed script attempts, and 10 briefs had no candidate (rc 5).
  - Offline: E15-r3 timed out, E32-r2 failed with an analysis_error, and E04's hold reason differs between log lines.
  - Run-data pushes were blocked for about 7.7 h by a 358 MB bundle.
- **Records not found:** 8, most importantly research T3 lines for R-1..R-5 and the D1 binary hash.
