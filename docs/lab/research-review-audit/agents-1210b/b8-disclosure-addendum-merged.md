# Merged disclosure addendum for rc1-disclosure-register.md (draft, 2026-12-10)

Status: draft by a doc-only research agent, 2026-12-10 (written about 11:30 EST). Nothing in
`docs/lab/research-review-audit/rc1-disclosure-register.md`, the a3 draft or any frozen file was edited. The research
lead merges this text into the register in a later commit (rulings-2026-12-10.md §20.8).

Basis:
- `agents-1210/a3-disclosure-addendum-draft.md` items 7-19, adopted by rulings §20.8, with §20.4, §20.5 and §20.6
  applied.
- The later rulings in `rulings-2026-12-10.md` (§19, §20.1-§20.9, §22-§25, §27-§33 and their update and correction
  lines).
- `agents-1210/a2-xc04-05-reconciliation.md` §3.2, for the 6 stage-2 truncated answers that complete §20.5's 39.
- `midi-frozen-vs-optimised-draft.md` §5, amendments O4-O6.

Reading rules:
- Times are EST (US Eastern). Wire times were converted from UTC by a3.
- "Effect on evidence" is one of: **none** (no cell, input or result changed), **missing** (a cell, entry or record
  is absent), **changed run** (a run was repeated, re-analysed or run under a changed setting).
- No RC1 outcome, adherence value, rank, metric or score is stated here. Where a ruling records a result, this file
  names the ruling only.
- These are run-notes disclosures, not deviation rows, unless an item names a deviation item.

Numbering continues the register's last item (item 6, R-3 P010). RC1 items are 7-24. Post-RC1 exploratory items are
25-34.

---

## Proposed text (paste after item 6)

### Addendum 2026-12-10, part A: RC1 (evidence lane, supplement and offline entries; items 7-24)

7. **R-1 end (finalises items 1-5).**
   - **What happened:** segment 2 ran on key-2, rc 0, 26 cells. R-1 totals: 63 completed cells plus P022 s2 refused
     in segment 1, plus 26 in segment 2, so 90 of 90 cells were started. Spend 5.947180 + 2.637196 = 8.584376 USD
     (allocation 21.55). Segment 1's room.log line (22:37:14) shows 5.75858; the end check's 5.947180 adds P022 s2's
     worst case of 0.188600 (item 3). The room.log line at 22:37:14 says the HTTP 400 came on key-2; the lead's lines
     at 22:43 and 22:44:44 correct this to key-1, as item 1 states. Both lines are kept.
   - **When:** segment 2 22:45:40-22:53:02, 2026-12-09; end check clean 22:54:05; lock free 22:54:05.
   - **Effect on evidence:** missing, one cell (P022 s2, as item 3). Otherwise none.
   - **Ruling:** register items 1-3; standing key-switch rule (rc1-supplement-block-checks.md, owner 23:00 EST
     2026-12-09); rulings §20.1 (R-1 T3 PASS).
   - **Status:** closed. P022 s2 is operational missingness, excluded from the main analysis and counted 0 in a
     sensitivity row (item 3, confirmed by §20.6). The 63 loop_limit cells count as failures (item 4).

8. **No key switch during the R-blocks after item 6.**
   - **What happened:** every R-2..R-6 end check reports "active key key-2". The spend-total snapshots at 06:23 and
     08:27 show `"active":"key-2"` and `"rollovers":1`; the one rollover is item 1's key-1 to key-2. No usage-limit
     400, no `studio keys caps` line and no ks.sh switch appears in room.log through the end of R-6. Key-2's local cap
     stayed 200 USD (restored 22:44:44, item 2).
   - **When:** 22:45, 2026-12-09, to 06:23:07, 2026-12-10 (end of R-6).
   - **Effect on evidence:** none.
   - **Ruling:** standing key-switch rule ("each switch is logged ... goes into the RC1 disclosure register
     addendum"); rulings §20.2 ("Key-1 rolled to key-2 once ... no other switch").
   - **Status:** closed. a3 expected the next switch to be a `key_cap_reached` rollover. It came instead as a credit
     refusal on key-2 in the post-RC1 T2 lane (items 28-30). No RC1 cell was affected.

9. **Failed-after-send requests charged at worst case: two in the supplement.**
   - **What happened:** only two supplement results were refused after sending with no usage reported. R-1 run#127,
     P022 s2: HTTP 400 spend_limit, request `req_011ChsM235NjRqw4gHuqDbnP`, charged 0.188600. R-3 P010 run#10:
     HTTP 503, request `req_011ChsSMHWeP1NfxBr7H7tcc`, charged 0.021040, its dispatch worst case. Together 0.209640.
     R-2, R-4, R-5 and R-6 have none. The ring's reserved amount rose only once, by +0.016832, tied to P010 (item 6).
     It then stayed 0.147432 on every end check from P011 to R-6 P015, and at 08:27.
   - **When:** 22:36:33, 2026-12-09 (P022 s2); 23:46, 2026-12-09 (P010).
   - **Effect on evidence:** missing, one cell (P022 s2). P010: none (see item 14).
   - **Ruling:** real_validation.cpp:483-484 at 3190b5597 ("sent without reported usage: charged at the worst
     case"); amended K07 (15394c207); rulings §20.4.
   - **Status:** closed. Correction applied from §20.4: the 0.130600 in the ring's 0.147432 is not "left by" P022 s2
     or any supplement request. It was present before stage 1 (item 11). The ring and real_validation use different
     worst-case estimators, which is why P010's ring hold (0.016832) differs from its charge (0.021040).

10. **Share-vs-ring gap: 41 listed failed results, 39 of them truncated answers charged at reported usage.**
    - **What happened:** over the evidence lane the gap between research-share spent and ring spent grew by 1.752356
      USD. All of it is tied to 41 listed failed results (`ok` false):
      - 2 failed-after-send requests charged at worst case (item 9), 0.209640;
      - 39 truncated role answers: HTTP 200, `stop_reason` max_tokens, `failure_kind` limit_exceeded,
        `failure_code` response.truncated, `usage_reported` true. They were charged at reported usage
        (real_validation.cpp:479-482) and booked as unbilled by the ring (key_ring.cpp:406, :646 at 3190b5597), in
        all 1.542716.
    - The 39 are: stage 2, 6 (0.178876); R-3, 5 (0.190616); R-4, 27 (26 C-high 1.112700, 1 C-low 0.028016); R-6, 1
      (0.032508). Every brief listed ended rc 0 with `plan.status` proposed, and none was resent. Each request is also
      counted in its brief's S2 tally. The 33 supplement requests are listed below with run# and request id. The 6
      stage-2 requests are in folders `c-P014`, `c-P022`, `c-P024`, `c2-P005`, `c2-P014` and `c2-P018` (a2 §3.2);
      their run# and request ids are to be copied from the stage-2 wire logs.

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

    - **Label correction:** the end checks passed these under the label "gap growth = worst-case charges on refused
      results". The amounts and request lists are right; the label is not. The class is now labelled "failed results
      charged to the share, not booked by the ring".
    - **Clause widened:** the standing GO's gap clause covers every failed result charged to the share and not booked
      by the ring, under either charging rule (:479-482 or :483-484), if it is listed with request id and amount. Any
      other gap growth is still a stop.
    - **Credit consequence:** ring spent understates provider billing. The key-credit gate therefore uses share spent
      (or ring spent plus the gap), not ring spent alone. The MIDI-lane drivers carry this as `ring-gap.txt` = 10.00
      (sha256 13cfff71…0c0b), logged with each check (§23).
    - **When:** stage 2 (12-09, 18:14-22:18) to R-6 (06:11:28, 2026-12-10).
    - **Effect on evidence:** none. A truncated role answer is part of its brief's recorded outcome, not missing data.
      K06 held: on every end check the research delta equals the wire charge.
    - **Ruling:** S2 (fcb838c67): truncated answers are counted only, are not a stop, and their cost counts. Rulings
      §20.5 (supersedes a3 item 10's count and wording) and §23 (credit gate).
    - **Status:** closed for RC1. The engineering-share part of the gap (MIDI lane) is outside this register.

11. **Two holds from before stage 1 (corrects item 6).**
    - **What happened:** the ring's reserved 0.130600 and the research share's reserved 0.137250 both appear in the
      first stage-1 spend-total (rp031/stage1/00-spend-total.txt, 16:27:57 EST 2026-12-09). Both were unchanged at
      22:42 and through R-6 ("pending unchanged" on every end check). Item 6's phrase "the 0.130600 held since key-1's
      400 on P022 s2" is wrong and is superseded. Wording for the record: "held reservations from uncertain
      pre-stage-1 requests, kept by the no-resend rule; request not identifiable from the per-key ledger". They are
      kept by design (key_ring.cpp:576-585, `settle(..., keepReserved)`). They differ because the share and the ring
      book worst cases at different points. Research's earlier figures 0.331444 (ring reserved) and 0.191055
      (engineering reserved) were read while a MIDI-lane request was in flight. They are not end-of-block values.
    - **When:** present at 16:27:57, 2026-12-09; unchanged through 06:23:07, 2026-12-10.
    - **Effect on evidence:** none. They change no block check. Room is computed with them subtracted.
    - **Ruling:** rulings §20.4, §24; amended K07 (15394c207) holds as written.
    - **Status:** accepted. A per-request reservation journal is in the Round 8 backlog (lead). Whether the two holds
      are the same request is unknown and stays so.

12. **R-3 ran in three segments; one 39 s false stop.**
    - **What happened:** segments were P001-P010, P011-P018 and P019-P030. After item 6's stop, R-3 resumed at P011
      after a re-hash of 46/46. After P018 the chain stopped with "process still running" (room.log 00:04:35 STOP;
      CHAIN2 r3 rc=9). The lead's correction at 00:05:03 says the lead script's name-only process check had matched
      slot-8's Round 8 test binary (`mg_qt_tests.exe`, PID 3824), not a paid-lane process. P018's end check had passed
      with fails 0. The check became path-based (frozen bin-root or reserve build only). R-3 resumed at P019 after a
      re-hash of 46/46.
    - **Disclosure line:** "A Round 8 build slot was running product tests on the same machine during R-3. This is
      allowed: Round 8 runs in parallel with the paid lanes. A lead-script process check mistook its test binary for a
      paid process and stopped the chain for 39 s. No request was in flight and nothing was resent."
    - **When:** stop 23:46:30, resume 23:51:33 (2026-12-09); false stop 00:04:35, resume 00:05:14; END CLEAN 00:24:46,
      lock free 00:24:44 (2026-12-10). 30/30 briefs.
    - **Effect on evidence:** none.
    - **Ruling:** K12 (no resend), K02; rulings §20.8.
    - **Status:** closed.

13. **Two M1 MIDI songs inside R-3's pause; block order.**
    - **What happened:** between P010's end and R-3's restart, M1 ran two songs (house-1 s1 and s2) on the engineering
      share, labelled "MIDI lane, engineering share; not evidence". The lead paused M1 at the song boundary for R-3,
      citing research ruling 15394c207. No two paid processes overlapped: P010 ended 23:46:30, M1 started 23:47:11,
      its second song ended 23:51:29, and R-3 restarted at 23:51:33. Later, M1's rest (M1c-1..10, 00:27-01:24) and
      the T1 MIDI study (to 02:44:48) ran between R-3 and R-4. R-4, R-5 and R-6 then ran back to back
      (02:44:51-06:23:07), and M2 began at 06:26.
    - **When:** 23:47:11-23:51:29, 2026-12-09.
    - **Effect on evidence:** none. MIDI songs are not RC1 entries.
    - **Ruling:** K08 as amended by the standing GO's interleave item 4 (322862a25: one MIDI batch between R blocks).
      M1 starting inside an R block's stop, not between blocks, departs from that order. Rulings §20.8 names this for
      disclosure.
    - **Status:** disclosed; no further action.

14. **rc 3 cells classified by plan status (supersedes item 6's ITT line for P010).**
    - **What happened:** the lead read `plan.status` from result.json only (09:12 EST). 18 rc 3 cells: 1 proposed
      (R3-C3-P010) and 17 refused: R-3 P017; R-4 C-low P002, P004, P007, P011, P012, P013, P015, P019, P022, P023,
      P024; R-6 P001; stage-2 c2 P001, P009, P021, P025. For the 13 supplement refusals each end check shows replay
      refused 0, dispatched without result 0, uncertain_not_resent 0, model claude-opus-5-5, no offline fallback,
      research delta equal to the wire charge, ring reserved unchanged and gap growth 0. R-4 C-low's 11 charges sum to
      1.285816 and count toward S1 and the block spend.
    - **Rule applied:** a cell is 0 under ITT only when no usable plan exists. The 17 refused cells are 0 under ITT and
      are not re-run. R3-C3-P010 has a proposed plan and a committed song; its route then failed (call 10, HTTP 503).
      Its plan is realised offline at engine seeds 1-5 in the main analysis. The route failure counts in the
      route-completion rate and in a sensitivity row as 0. Item 6's "failed under ITT, as for P022 s2" is superseded.
      P022 s2 stays operational missingness (item 7).
    - **When:** cell end times 12-09 23:46 (P010) to 12-10 05:59:50 (R-6 P001); classification 09:12, 2026-12-10.
    - **Effect on evidence:** none. Classification is fixed before any adherence value exists.
    - **Ruling:** K02 with 1386e257b; rulings §4, §2b, §20.6, §23; arm C rule 15883d90a.
    - **Status:** closed.

15. **E2 re-size lines: no block was cut.**
    - **What happened:** R-2 A-high m6 = 0.173660, so n = min(30, floor(19.77 / 0.347320)) = 30. R-4 C-low m6 =
      0.484328 and C-high m6 = 0.731684, so n = 30 for both. Every planned cell and brief was started (R-2 30 + 30; R-4
      C-low 30/30 and C-high 30/30).
    - **When:** R-2 at 23:07:05, 2026-12-09, before cell 7; R-4 at 03:02:38, 2026-12-10, before brief 7.
    - **Effect on evidence:** none.
    - **Ruling:** E2; ruling 5 of the block-check file.
    - **Status:** closed.

16. **S1 room checks and time stops: none fired.**
    - **What happened:** each R-3, R-4 and R-6 brief has an S1 line reading "-> run". The thresholds followed the rule
      (5.00 before the first medium or low brief, 10.00 before the first high brief, then 2 x the largest charged brief
      so far). For R-4 the block-wide maximum was used, the larger of the two the rule allows. Failed briefs count
      toward the maxima; none raised them. Every line ended by 06:23:07, far before the K13 stops (22:00 / 22:30 /
      23:59 EST on 2026-12-12).
    - **When:** from R-3 P001 (evening of 2026-12-09) to 06:23:07, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** S1; K13; rulings §2b.
    - **Status:** closed.

17. **R-5 D1 offline rank: earlier script attempts, outputs overwritten by the final run.**
    - **What happened:** the lead's script r5-d1-rank.sh (59345eea…5670) made five runs that reached the frozen
      midigenesis_ws.exe (sha256 5d935f57…ef77, equal to the cddd8b152 manifest), all writing the same
      `R5-D2-rank/Pnnn` folders. The earlier runs logged rc 1 per brief (brief names read with CR line endings; one
      attempt also hit a Python syntax error in the lead script). The final run (08:27:51-08:27:54) ranked 20 briefs
      rc 0; 10 briefs (P001, P011, P016, P018, P019, P021, P022, P023, P024, P025) gave rc 5 with
      `studio.validation.lab.pool_file` (empty candidates array), because they have no plan. The earlier runs' outputs
      were overwritten by the final run. Research and reserve shares were unchanged across all runs; M3 was running on
      the engineering share at the time.
    - **Disclosure line:** "D1 was run by a lead script after earlier attempts that sent nothing and whose outputs the
      final run overwrote. Pools were built per brief from the R-5 plans that exist. An rc 5 brief is recorded as 'no
      candidate'."
    - **When:** 08:26:59-08:27:54, 2026-12-10, after R-6 and after the sentinel (08:22:19).
    - **Effect on evidence:** none. lab rank is offline and deterministic and spends nothing; the §3b audit of the
      final outputs stands.
    - **Ruling:** D1; rulings §3, §3b (D1 PASS), §23 (traces). Rule for later rank runs: each attempt writes to its
      own folder.
    - **Status:** closed. The exact command line per run is still owed by the lead (§20.9 (c)).

18. **Block status, block spend and the research sentinel.**
    - **What happened:** block status from endcheck-summary.txt at MidiGenesis-out 358c4f95 (sha256
      54529eef…3b23): stage 2, R-1, R-2, R-3, R-4, R-5 and R-6 all PASS (T3). R-3's one FAIL line (R3-C3-P010, "ring
      reserved unchanged 0.130600 -> 0.147432") is allowed under amended K07. Block spend, all inside allocation: R-1
      8.584376 (21.55); R-2 6.619792 (29.66); R-3 16.867320 (46.17); R-4 28.353344 (138.51); R-5 20.195320 (49.23);
      R-6 8.354504 (23.09). Total 88.974656 (130.396822 -> 219.371478), against 308.20 + 50. Stage 2 61.840040. For
      every block and run folder the share's rise equals the wire charged_usd sum (difference 0.000000). The lead wrote
      the sentinel (content 499.00, the cap) when R-6's end check was clean. T4 room = 499.00 - 219.371478 - 0.137250
      = 279.491272 USD (replaces 279.628522).
    - **When:** sentinel 08:22:19, 2026-12-10; spend read at 06:23 and 08:27.
    - **Effect on evidence:** none.
    - **Ruling:** K06, F4; standing GO amendment item 3; T4; rulings §2, §2b, §20.1, §20.2, §20.3.
    - **Status:** closed. The K06 per-cell check uses the wire sum or result.json `wire_log_totals.charged_usd`, never
      cells.jsonl usd, which is cumulative across resumed bench lines.

19. **E15-r3 timed out under load; attempt 4 in the quiet window.**
    - **What happened:** E15-r3 ended rc 3, outcome selfcheck_failed, reason "runner timeout" after 3 h 16 min, with
      the paid lanes running. A timeout under load is an environment failure, not a result. Attempts 1-2 were refused
      before execution (wrong_build, then dirty_tree; earlier addenda). Suggested addition to the offline-root
      disclosure line 5: "E15-r3 then timed out under load (rc 3, runner timeout); attempt 4 runs in the quiet
      window."
    - **When:** 21:44:23, 2026-12-09, to 01:00:26, 2026-12-10.
    - **Effect on evidence:** missing until attempt 4 runs.
    - **Ruling:** rulings §5 (option (a)).
    - **Status:** open. Attempt 4 runs in Sunday's quiet window with nothing else on the machine, after the five quiet
      entries. The attempt count goes into E15's status line.

20. **E04 held, then released; its hold reason.**
    - **What happened:** the operator log gave two reasons for holding E04: "research condition d: corpus sources"
      (01:00:27) and "quiet window" (08:51:34). Condition (d) held E04 until the corpus question was decided. Deviation
      item 42 (owner "Run as frozen (Recommended)", PM session 21:44 EST 2026-12-09; main 74acb434b) decided it and
      also released the nine corpus entries held at 21:43:42. Source c needs the MG-286 corpus, which is absent, so it
      reports `not_estimable` ("MG-286 evidence absent from this checkout", e04.cpp:231-236, :694-697). The primary
      recall and sources a and b run.
    - **When:** held 01:00:27, 2026-12-10; ruled in §19 on 2026-12-10.
    - **Effect on evidence:** missing for source c only (not_estimable as the code reports it).
    - **Ruling:** deviation item 42; rulings §5, §19.
    - **Status:** condition (d) lifted. E04 runs of record as frozen. If load is the reason for "HELD (quiet window)",
      E04 runs after the five quiet entries and E15's attempt 4; if not, it returns to the normal driver queue. The lead
      logs the reason, and adds one operator-log line citing item 42.

21. **E32: frozen run not_run (analysis_error); corrected-build re-analysis (deviation item 46).**
    - **What happened:** E32-r2 ended run_failed, result not_run, reason `analysis_error: RuntimeError`, with no message
      or input line. Engineering's diagnosis (f1f4240ab on round8/e32-nonfinite) found that fold A's cross-fit
      threshold was k = +inf, a registered candidate meaning "flag nothing" (e32.cpp:506-521 at 3190b5597). The analysis
      wrote it raw to /result/primary/thresholds/A, and the canonical writer refuses a non-finite number. A Round 8 fix
      (round8/e32-nonfinite c268946b9) writes non-finite values as null with `k_status` "infinite" or "not_a_number"
      and changes nothing else. Byte-identity against a frozen-equivalent build was shown on five finite planted cases
      (report.json bfaf89b7…55cf). The analysis step alone was re-run on E32-r2's recorded results, hash-checked, with
      mg_evidence copied out of the Round 8 build (sha256 57769b49…aa65), with no studio call and no spend, into
      E32-r3-analysis. E32-r2 was not written. The re-analysis first ran rc 5 (fixtures missing under --root); the two
      fixture folders were then extracted from `git archive 3190b5597`, and the rerun ended rc 0. The route envelope
      a29cef8b… equals the one the frozen run recorded, so the inputs are the same bytes.
    - **When:** E32-r2 01:00:27-01:07:50, 2026-12-10; recorded not_run 08:51:34; owner "for e32 go with whats
      receommneded" (PM session, 09:22 EST); deviation item 46 appended before the run (main ca639d7ac; owner "Yes,
      append and run (Recommended)", 10:28 EST, lead session; "Yes, approve it", 10:28 EST, research session).
    - **Effect on evidence:** changed run. The RC1 record stays not_run on the frozen build. The corrected-build
      re-analysis is reported beside it, never as a frozen-build result. The primary is graded under the registered
      rule with k = +inf, not marked not_estimable.
    - **Ruling:** rulings §5, §22.2, §25, §28, §29 (and its correction line); deviation item 46.
    - **Status:** re-analysis done and verified by research (§29). Its result is recorded in §29 and is not restated
      here. E39 shares the E32 oracle path; E39's frozen run is not affected and is not re-analysed. The exploratory
      rerun is item 25.

22. **Rule B: offline operator lines named the paid line at entry start only.**
    - **What happened:** the operator lines for E15-r3 and E32-r2 record "concurrent paid line: room.log:21:29:37 var-a
      start", which is the paid line at or before each entry's start. E15-r3 overlapped stage 2, R-1, R-2, R-3, M0
      and M1; E32-r2 overlapped the M1c MIDI lines. Rule B is met for the start time only. From the E04 pass on,
      offline-run3.sh (sha256 b5d44dce…f1a) adds "Exx end: paid-lane last line at entry end".
    - **Disclosure line:** "For offline entries run before the E04 pass, the operator line names the paid line running
      at the entry's start only. Other paid lines that ran during the entry are listed from room.log and the MIDI run
      logs. Later entries also name the paid line at their end."
    - **When:** 2026-12-09 21:44 onward; fix from the E04 pass.
    - **Effect on evidence:** none.
    - **Ruling:** Rule B (register, "Superseded start condition"); rulings §20.9 (b), §24.
    - **Status:** closed for new entries; the per-entry overlap list for earlier entries is owed.

23. **Run-data backups were not pushed for about 7.7 h; E32-r2's bundle is not in the run repository.**
    - **What happened:** MidiGenesis-out commit 235d633f says that 55 automatic backups did not push.
      `rc1/offline/E32-r2/bundle.zip` (358 MB) is over GitHub's 100 MB file limit and blocked every push. The backups
      were re-made as one commit without that file. The file stays on disk and is excluded locally.
    - **When:** blocked from 01:07; backups 01:22-08:38; fixed 08:48, 2026-12-10.
    - **Effect on evidence:** none on any result. It bears on the "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index).
    - **Ruling:** none yet. The final secret sweep (§19) scans this bundle inside the zip.
    - **Status:** open. E32-r2's bundle needs a recorded sha256 and a stated storage place outside the repository, or
      an exclusion note.

24. **Fill-ins for the runner binary provenance addendum (line 2).**
    - **What happened:** rv2.sh sha256 `a7d15e0ca236026af05d42313564fc11dfdf98470e88cdc21f9b50656977f600`; me2.sh
      sha256 `ba8af076b4a1e26db346b4072938fba858fc19bfddf0e949ed1ee4ef8e672cbd` (`OS/runner/SHA256SUMS`, re-hashed:
      equal). Last MidiGenesis-out commit touching them: dcb10585 ("hard-coded operator log paths"). operator-binary.log
      has 118 lines (107 aisong, 8 bench, 2 spend-total, 1 preflight); every binary_sha256 equals 379ee276...1741 at
      manifest cddd8b152 (0 mismatches). The D1 binary hash is in item 17.
    - **When:** commit dcb10585, 21:07, 2026-12-09.
    - **Effect on evidence:** none.
    - **Ruling:** runner binary provenance addendum (2026-12-09).
    - **Status:** placeholders filled.

### Addendum 2026-12-10, part B: post-RC1 exploratory studies (items 25-35)

None of these lines is an RC1 entry or evidence of record. Each is labelled exploratory and never pooled with RC1.

25. **E32 exploratory rerun after the Round 8 album-route fix (planned).**
    - **What happened:** the album-route fix is a Round 8 feature under its own id (MG-1111, on round8/integ), with its
      own spec, tests and gate. A rerun after it is outcome-informed and is labelled "E32 rerun on Round 8 build <sha>
      after the album-route fix; exploratory, not RC1, not confirmatory". Before the rerun, research records in a dated
      note the build sha, the one changed step with its diff, and that every other input, registered constant
      (REUSE_RATE 0.05, MU 0.8, AUC limit, seeds, folds, fixtures) and analysis rule is unchanged. It runs offline on a
      copied-out binary, with no spend, outside quiet windows, into a new folder. Part 2 stays not run (deviations
      29/30) unless the owner decides otherwise. The §29 note first said this rerun was "not planned"; research
      corrected that note.
    - **When:** not yet run.
    - **Effect on evidence:** none on RC1. When it exists, E32 is reported in three lines (frozen not_run,
      corrected-build re-analysis, exploratory rerun); none replaces another.
    - **Ruling:** rulings §25 (ii), §29 correction line; owner, PM session, 09:22 EST.
    - **Status:** planned.

26. **MIDI lane plan16k: pair rule, a driver fault caught before running, the M5a dry-run refusal, the 75.00 bound.**
    - **What happened:**
      - Plan16k raises the plan output limit to 16000. It runs only with both `--max-tokens 16000 --plan-max-tokens
        16000`, because the budget layer would refuse a 16000 plan request under an 8192 session limit. This also
        raises the song's cumulative output limit, so it is a song configuration. Wrapper mw6 accepts only 8192/8192
        or 16000/16000.
      - The first mrun6.sh had a fallback check whose grep pattern was invalid, so the fallback could never fire.
        Research held GO until a structured check on result.json replaced it (mrun6.sh 80194a18…7f75; no-send test
        e95007f3…2773).
      - M5a's first song (lofi-1 s8) was refused at dry run: worst case 71.413790 against the per-song bound S +
        47.00. Nothing was sent. At 16000/16000 every plan16k song's worst case is about 71, so plan16k could not run
        under the 47.00 bound.
      - For plan16k only, the bound became min(S + 75.00, share cap) + 1e-6; a song with W > 75.00 is not run. The
        6.00 USD tail alarm, the credit gate with ring-gap.txt, the plan16k label, ks.sh, and no start after Sat 22:30
        EST are unchanged. New copies mw7.sh (5af71ffb…18ee8) and mrun7.sh (328b78ed…89eb) change only 47.00 to
        75.00 and their log text; research diffed both. New batches M6a and M6b; M5a stays a stopped folder.
    - **When:** §1 ~08:30; §1b, §1c later that morning; M5a refusal and §27 ~10:20 EST, 2026-12-10.
    - **Effect on evidence:** none (not evidence). M5a: nothing sent.
    - **Ruling:** rulings §1, §1b, §1c, §27 (research's own bound, reversible).
    - **Status:** plan16k songs are labelled with the setting, reported apart from the M1-M3 songs at 8192 and never
      pooled with them.

27. **T2 driver change and queue wait-check fault.**
    - **What happened:** t2run.sh pinned in protocol A8 (068667a9, cited by deviation item 43) was replaced by
      d4c04da9…c964. Two lines changed: `st()` reads spend-total with the reserve build (8555d5e46 mg_qt_tests.exe,
      re-hashed 44d35cd1…), because the frozen binary has no reserve spent field; an empty S now stops the driver
      instead of ending the study. The 10:40 false stop (0 songs, nothing sent) is kept in T2-run.log with the lead's
      explanation. Separately, three queue wait checks (t2-after-plan16k bc470f23, after-t2-chain a246b6bc,
      m6-after-chain 24cbc7c7) counted PowerShell processes in their command-line count and waited without cause. They
      now leave them out. A stale duplicate after-t2-chain was stopped by the lead (its own PID).
    - **Disclosure line:** "T2 ran with driver d4c04da9 instead of the pinned 068667a9. Only the spend read and the
      empty-spend stop changed; sends, caps, seeds, cells, block order and the 100.00 bound did not."
    - **When:** lane time lost 10:13-10:38; false stop 10:40, 2026-12-10.
    - **Effect on evidence:** none (not evidence). About 25 minutes of T2 lane time lost; no spend affected.
    - **Ruling:** rulings §30 (read-only correction; no new deviation entry needed).
    - **Status:** closed.

28. **Key-2 credit refusals on T2 rows 3-24.**
    - **What happened:** T2 rows 3-24 got HTTP 400 "credit balance is too low" on key-2, with 0 tokens, about 0.4 s
      each. ks.sh (f5c34f3d) matched only "reached your specified API usage limits", so no key switch ran and t2run.sh
      continued row by row. Rows 1-2 are valid (rc 0, committed). The ledger booked 0.191 USD for each refused row,
      4.20 USD in all, booked but not billed (reserve S 5.69 against about 1.48 true). The lane was paused and the
      chains stopped. This is the reverse of item 10's gap: it understates the reserve's room, so it only makes the
      100.00 bound more conservative.
    - **When:** before ~10:52 EST, 2026-12-10 (row times in T2-run.log).
    - **Effect on evidence:** changed run (rows rerun, item 30). Attempt 1 of each row stays in T2-run.log. No model
      output was produced, so no outcome was seen.
    - **Ruling:** rulings §31 (a)-(c). The ledger is not edited. The analysis reports true spend from the wire logs
      beside the booked figure, labelled "booked at worst case, refused before any token, not billed".
    - **Status:** closed. Driver lesson for the post-run sweep: a run of consecutive 0-token rc 3 results should stop
      the driver.

29. **ks.sh match change and cap-at-spent fix; T2 restart files.**
    - **What happened:** ks.sh 3893f7aa adds the match "credit balance is too low" to `usage_limit_hit`, the same event
      class as the owner's automatic key-switch rule. `keys caps --cap-usd 0.01` is refused once a key has spent more
      (keyring.cap_below_spent), so a refused key is now capped at ceil(spent + reserved, 0.01). Key-2 was capped at
      192.42 (spent 192.399724 + reserved 0.016832). t2run.sh 611ed183 adds FROW (rows before it logged as skipped, no
      send) and SUF (attempt suffix on every row folder, so attempt 1 stays untouched). The mwt2 state was set from 24
      to 2 by hand (logged; backup t2-state.txt.bak-row24; mwt2.sh 759b4d30 unchanged). Matcher test on ks.sh 3893f7aa
      (credit 400, usage-limit 400, ok, no file, T2 row-3 attempt-1 refusal) gave the expected results.
    - **When:** before the T2 restart, ~10:55, 2026-12-10.
    - **Effect on evidence:** none (driver and key-ring settings; nothing sent).
    - **Ruling:** rulings §31 (a), §32, §32 update 3. The disclosure wording "the refused request is not resent" is
      superseded for billing refusals with 0 tokens (item 30).
    - **Status:** accepted. A driver-level mocked-400 test goes to the post-run sweep.

30. **Reruns of cells refused before any token; keys 3-5.**
    - **What happened:** under protocol A6 the row in flight at a key refusal is logged and not rerun. Owner, research
      session, ~10:52 EST, verbatim: "restart the runs with the next key, dont lose any work". Row 3's refusal was
      certain (HTTP 400 before any token, nothing billed), so rerunning it resends nothing uncertain. T2 rows 3-24 were
      rerun as the same cells (same row, brief, seed, configuration and order), attempt 2, on the next key. Key-3
      accepted T2 row 3 (dispatched 10:56:34), so key-3 is funded separately from key-2. The owner had answered "Not
      sure" about funding and chose "try key-3 once"; with key-3 working, ks.sh continues through keys 4-5
      automatically under the standing rule and stops when all refuse. Owner, PM session, ~11:10 EST, verbatim: "next
      time we run into our spending limit for key 3, automatically switch to key 4 and repeat the runs to not lose any
      work" (added to CLAUDE.md on main d411c809d). Reading: in every lane a cell refused by a spend or credit HTTP 400
      before any token is rerun as the same cell after the switch. A cell that failed after tokens were produced is
      still not resent. rr.sh, t1brun.sh and mrun7.sh already resume the same cell after a key switch; only t2run.sh
      needed FROW/SUF.
    - **Reported as:** 2 valid first attempts and 22 billing refusals rerun, disclosed.
    - **When:** owner 10:52; restart and key-3 dispatch 10:56:34; owner rule ~11:10, 2026-12-10.
    - **Effect on evidence:** changed run (22 T2 cells rerun as attempt 2).
    - **Ruling:** rulings §31 (b) and §31 update, §32 and §32 updates 1-3. This replaces the protocols' "logged, not
      rerun" for spend or credit refusals before any token.
    - **Status:** in force for all lanes.

31. **Key split for lane O.**
    - **What happened:** owner, lead session, 11:07 EST: "as recommended". O runs on key-5 only, fenced from the old
      binaries; the frozen lanes use key-3, then key-4. If key-5 runs dry, O stops, and resumes on what is left on keys
      3-4 only after the frozen lines end, rerunning the same cell. If keys 3 and 4 run dry first, the frozen lines take
      key-5, and O yields at its next song boundary with missing reason "credit: yielded to registered lines".
    - **When:** 11:07 EST, 2026-12-10 (rulings §33 time corrected from 11:13).
    - **Effect on evidence:** missing, possibly: O pairs missing for these reasons are listed with the reason and are
      not failures.
    - **Ruling:** rulings §33.
    - **Status:** research checks both rules in the O driver and in itemO before GO.

32. **Protocol O amendment O4: owner-only blind listening as limited evidence.**
    - **What happened:** owner, research session, 11:01 EST: "Yes, limited evidence"; owner, PM session, ~10:59 EST,
      verbatim: "for listening, i dont wanna spend more than 1 hour listening to songs". O3 item 1 is replaced by
      `listening-plan-owner-60min-draft.md`: one session of at most 60 minutes, the owner as the only listener (not a
      human-participant study), blind and randomised with a recorded seed, answer key outside the folder. Part A: 20
      complete F/O pairs of 45 s excerpts, at most one per brief. Part B: a 10-excerpt garbage screen, cut first if
      time runs short. Counts only, one listener's preferences; the O3 sign test is dropped; never pooled with metrics;
      never a primary outcome; no general listener claim.
    - **When:** 2026-12-10, before any O send (commit 63de26bfd).
    - **Effect on evidence:** none (design fixed before any O send or listening).
    - **Ruling:** protocol O §5 amendment O4.
    - **Status:** fixed.

33. **Protocol O amendment O5: O-min arm, an exploratory tool-turn pilot.**
    - **What happened:** owner, PM session, 11:04 EST, verbatim: "Fold into O, ~$30-100 (Recommended)". O-min uses the
      same v2 binary, preset and options as O, except fewer role tool turns, on the same 20 M3 briefs x seeds 4 and 5
      (40 O vs O-min pairs). O and O-min run back to back within each pair, alternating which goes first. The F vs O
      primary is unchanged. O vs O-min is a separate contrast labelled "exploratory tool-turn pilot on development
      briefs; not RC1, not confirmatory". It is paid inside O's 300.00 cap; production batches are cut first, and
      complete O pairs take priority over O-min pairs. The 400 USD study uses fresh briefs and seeds. O4 listening
      stays F vs O.
    - **When:** 2026-12-10, before any O send (commit 053bbbb6b).
    - **Effect on evidence:** none (before any O send). Missing O-min pairs, if the cap binds, are listed with their
      reason.
    - **Ruling:** protocol O §5 amendment O5; design in `tool-use-pilot-feasibility.md` (2cd94b5e6).
    - **Status:** fixed; item 1 amended by O6.

34. **Protocol O amendment O6: O-min variant rule (tools off if ready, else 2 turns).**
    - **What happened:** owner, PM session, 11:08 EST, verbatim: "Tools off if ready, else 2". Variant T0 is
      `--role-tools off`. Variant T2 (fallback) is `--role-tool-turns 2`. O-min is T0 only if, before the first O send,
      the option is in the copied-out, identity-checked v2 binary with defaults unchanged, its no-send refusal tests
      pass, and research has given GO. Otherwise O-min is T2. Research records the choice in a dated rulings line
      before the first O send. The variant never switches once O has started. Labels: T0 "exploratory tools-off pilot
      on development briefs"; T2 keeps "exploratory tool-turn pilot".
    - **When:** 2026-12-10, before any O send (commit fe7489d06).
    - **Effect on evidence:** none (before any O send).
    - **Ruling:** protocol O §5 amendment O6 (amends O5 item 1 only).
    - **Status:** open until research records the T0/T2 choice.

35. **Paired Newcombe interval: method 8 computed, labelled method 10; T1 re-reported.**
    - **What happened:** the package function `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its
      C++ port `pairedRiskDifference` (src/analysis/experiment_stats_proportion.cpp:220-242) at the frozen build
      3190b5597 compute Newcombe's (1998, Stat Med 17:2635-2650) method 8, the hybrid score interval with a plain phi.
      The code and its README call it method 10, which uses a continuity-corrected phi. No registered RC1 analysis
      uses this function: the package marks it not validated and refuses any entry that names it, and the
      paired-binary entries (E10, E29, E32, E50, E52) use exact McNemar. No RP-031 stage or R-1..R-6 block calls it.
      The MIDI lane study T1 (exploratory, not evidence) registered method 10, but research's own script computed
      it with the plain phi. T1's first report gave (0.208, 0.420); that was method 8 (0.207473 to 0.419933).
    - **When:** T1 reported 2026-12-10 08:29 EST (2d3384181); mislabel found and settled 2026-12-10 (rulings §36,
      agents-1210b/b11 and b18).
    - **Effect on evidence:** none on RC1. T1 is re-reported with method 10 at 90%: (0.203, 0.423) (phi 0.225374,
      0.203371 to 0.422641), method 8 beside it. T1's verdicts do not change: the lower limit stays above 0 and
      above -0.10. Paper v1's post hoc Newcombe intervals (posthoc_genre.py) are true method 10 and are not affected.
    - **Ruling:** rulings §36 rulings 1-4 and the §36 update. The frozen function and its pinned outputs are left
      unchanged. After the runs it is relabelled method 8 and a separate method-10 function with the §36 goldens is
      added (MG-1129). Every post-RC1 analysis (T1b, RR, O and the 400 USD study) uses method 10 with method 8 as a
      sensitivity row. The Round 8 stats oracle had the same mislabel and is corrected before it is used as a check.
    - **Status:** T1 re-report owed (b26 P1-P3); MG-1129 open.

---

## Changes to a3 made by later rulings

| a3 item | What changed | Ruling |
|---|---|---|
| 8 (watch item) | The expected `key_cap_reached` rollover did not happen. Key-2's end came as a credit 400 in the post-RC1 T2 lane (items 28-30). | §31, §32 |
| 9 | "The ring hold they left is 0.147432 (0.130600 + 0.016832)" is wrong: the 0.130600 predates stage 1. Only +0.016832 is tied to P010. | §20.4, §24 |
| 9 ("ITT as items 3 and 6") | P010 is no longer failed under ITT; its plan is realised offline (item 14). | §20.6, §23 |
| 10 | 39 truncated answers, not 33: stage 2's 6 added. Gap total 1.752356 over 41 results. Label changed to "failed results charged to the share, not booked by the ring". The gap clause covers both charging rules. The credit gate uses share spent (ring-gap.txt 10.00). | §20.5, §23 |
| 11-12 | Adopted as written (R-3 segments, 39 s false stop, M1 in R-3's pause). | §20.8 |
| 13 | Classification is now by `plan.status` from result.json, for all 18 rc 3 cells, including stage-2 c2. R-3 P017 is covered by the same rule. The per-effort count line is dropped here. | §20.6, §23 |
| 16 | Not "four attempts failed before any rank ran". Five runs reached the frozen binary; the earlier runs' outputs were overwritten by the final run. Binary hash and script sha now recorded. | §23 |
| 17 | T4 room 279.491272 confirmed; T3 PASS now recorded for every block. | §2b, §20.1, §20.2 |
| 18 (E15) | Attempt 4 in Sunday's quiet window, after the five quiet entries. | §5 |
| 18 (E32) | Cause found (k = +inf in fold A); corrected-build re-analysis under deviation item 46; exploratory rerun planned. | §22, §25, §28, §29 |
| 18 (E04) | Condition (d) lifted by deviation item 42; source c not_estimable; placement depends on the logged reason. | §19 |
| 18 (Rule B) | End-of-entry paid line logged from the E04 pass on (offline-run3.sh). | §24 |
| "Records not found" 1 | T3 status for R-1..R-5 now recorded (block-status table). | §20.1 |
| "Records not found" 2-3 | D1 binary hash and script sha recorded; leftovers overwritten. Exact command line still owed. | §23, §20.9 (c) |
| "Records not found" 4-6 | 0.331444 / 0.191055 were mid-run readings; gap reconciled (a2); the P010 hold difference is the two estimators. | §20.4, §20.5 |
| "Records not found" 7 | E04 reason: condition (d) lifted; the lead logs the placement reason. | §19 |
| "Records not found" 8 | Still open (item 23). | none yet |

## Still open (owed before the merge is final)

1. Run# and request ids of the 6 stage-2 truncated answers (item 10), from the stage-2 wire logs.
2. D1 exact command line per run (item 17; §20.9 (c)).
3. Per-entry overlap list of paid lines for offline entries run before the E04 pass (item 22).
4. E32-r2 bundle.zip sha256 and storage place (item 23).
5. E04 placement reason (item 20) and E15 attempt 4 (item 19).
6. O-min variant choice line (item 34).
7. Request times of the T2 rows 3-24 refusals, from T2-run.log (item 28).

## Not done here

- No register text, rulings line, protocol, deviation log or frozen file was edited.
- No outcome, adherence value, rank, metric or score was read, written or predicted.
- §20.7 (per-protocol C vs B) is a pre-analysis reporting rule, not a run event, and is left to the analysis record.
