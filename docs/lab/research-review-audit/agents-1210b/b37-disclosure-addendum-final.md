# Final disclosure addendum for rc1-disclosure-register.md (append-ready, 2026-12-10)

Status: final merge by a doc-only research agent, 2026-12-10 (written about 12:00 EST). Nothing in
`rc1-disclosure-register.md`, b8, b32, the rulings file or any frozen file was edited. The research lead appends the
text between the two rules below after the register's item 6 (R-3 P010), in one commit.

Sources merged:
- `agents-1210b/b8-disclosure-addendum-merged.md` items 7-34, and its item 35 as committed at 6530ad21b (read last).
- `agents-1210b/b32-disclosure-items-35plus.md` items 35-48 and its change table for b8 items.
- `rulings-2026-12-10.md` §40 (fed116b43, 11:40 EST), §41 (d64ed86e0, 11:41 EST), §42 (f018dd0a5, 11:42 EST), and
  §43-§49 (c85a22b65 to 813109f3c, 11:42-11:47 EST), which landed while this merge was written.
- Protocol O amendments O7 and O8 (`midi-frozen-vs-optimised-draft.md`, fed116b43) and the T1 re-report (t1-report.md,
  6530ad21b, b26 P1-P3).

Reading rules (as b8): times are EST. "Effect on evidence" is **none**, **missing** or **changed run**. No RC1
outcome, adherence value, rank, metric, score or interval value is stated. T1's limits, E52's cluster count and T2's
commit counts stay in their source rulings. These are run-notes disclosures, not deviation rows, unless an item names a
deviation item.

## Merge notes (not for appending)

Numbering clash resolved, one item per fact:
- b8 item 35 (committed at 6530ad21b, from b26 P12) and b32 item 35 both used number 35. b8's 35 held two facts: the
  code mislabel (an RC1-scope fact) and the T1 re-report (a post-RC1 fact). The code mislabel is item 35 here (Part A,
  b32's text with b8's extra facts). The T1 re-report is item 43 (Part B). b8's 35 interval values are dropped, as the
  reading rules require; they stay in rulings §36 ruling 3 and t1-report.md.
- b8's Part B heading "(items 25-35)" goes back to "(items 25-34)".

Number map (draft -> final):

| Source | Final | Part |
|---|---|---|
| b8 7-24 | 7-24 | A |
| b8 25-34 | 25-34 | B |
| b8 35 (code part) + b32 35 | 35 | A |
| b32 36-41 | 36-41 | A |
| new (rulings §42, §46, §49: E31 notes, exits, paper use) | 42 | A |
| b8 35 (T1 part) + b32 42 + rulings §40 | 43 | B |
| new (protocol O amendment O7) | 44 | B |
| b32 43 + rulings §45 | 45 | B |
| b32 44 + rulings §41 | 46 | B |
| b32 45 + rulings §44 seed scope | 47 | B |
| new (protocol O amendment O8, rulings §44 loudness check) | 48 | B |
| b32 46 | 49 | B |
| b32 47 | 50 | B |
| b32 48 + rulings §42 label line + §47 | 51 | B |
| new (rulings §43) | 52 | B |

Rulings §42 cites "b8/b32 item 40"; that number is unchanged.

Changes applied to b8 items (b32's table, then §40-§43):

| Item | Change | Source |
|---|---|---|
| 10 | Stage 1 had no gap growth; pointer to item 38 added to Status. | b28, b32 |
| 18 | Stage 1 block spend added (9.235848, share 59.320934 -> 68.556782, = wire sum). | b28, b32 |
| 19 | Quiet window holds 6 entries, E15 attempt 4 last; no-rerun failure rule added. | §37 |
| 20 | Status replaced: hold was the corpus condition (operator log 08:54:41), not load; E04 runs in the normal queue. | §37 |
| 21 | §28 read as citing deviation item 46 at ca639d7ac. | §48 |
| 22 | Owed overlap list widened to E08-E52 (item 41). | b20, b32 |
| 23 | Pointer to item 40 (E52-r2 bundle, exec2 songs; closed by §42). E32-r2's own gap stays open. | b20, §42 |
| 28 | "Rows 1-2 are valid (rc 0, committed)" becomes "Rows 1-2 ended rc 0 on attempt 1", so no T2 secondary is stated. Analysis pointer to item 45. | reading rules, §34 |
| 30 | Analysis of the rerun rows fixed (G2, T2-7, G5); pointer to item 45. | §34 |
| 31 | Status: §43 ruling 3 adds the key-5-only ring and the ring-contents log line; pointer to item 52. | §43 |
| 32 | Fixed seeds 20261210 (draw) and 20261211 (A/B order); packet defaults item 47; O8 additions item 48. | §34 O-h, O8 |
| 33 | O-min is T0 (item 51); its label is the O6 T0 label; pair order fixed by O-f (item 45); 80-row order file (item 52). | §39, §42, §43 |
| 34 | Closed: T0 recorded (item 51). The T0 label stands as O6 wrote it; §39's "tool-turn pilot" wording is superseded (§42). b32's proposed label change is not applied. | §39, §42 |

---

## Append text (paste after register item 6)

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
    - **Status:** closed for RC1. Stage 1 had no gap growth (0.223398 unchanged, 228/228 ok; item 38), so the growth
      starts at stage 2. The engineering-share part of the gap (MIDI lane) is outside this register.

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
      R-6 8.354504 (23.09). Total 88.974656 (130.396822 -> 219.371478), against 308.20 + 50. Stage 1 9.235848 (share
      59.320934 -> 68.556782, equal to the wire sum; item 38). Stage 2 61.840040. For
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
    - **Status:** open. Attempt 4 runs in Sunday's quiet window with nothing else on the machine, last of its six
      entries, after E06, E29, E41, E46 and E49 (item 37). If attempt 4 fails, it is recorded not_run with its reason
      and log, counts as recorded for T6, and is not rerun in the window. The attempt count goes into E15's status
      line.

20. **E04 held, then released; its hold reason.**
    - **What happened:** the operator log gave two reasons for holding E04: "research condition d: corpus sources"
      (01:00:27) and "quiet window" (08:51:34). Condition (d) held E04 until the corpus question was decided. Deviation
      item 42 (owner "Run as frozen (Recommended)", PM session 21:44 EST 2026-12-09; main 74acb434b) decided it and
      also released the nine corpus entries held at 21:43:42. Source c needs the MG-286 corpus, which is absent, so it
      reports `not_estimable` ("MG-286 evidence absent from this checkout", e04.cpp:231-236, :694-697). The primary
      recall and sources a and b run.
    - **When:** held 01:00:27, 2026-12-10; ruled in §19 on 2026-12-10.
    - **Effect on evidence:** missing for source c only (not_estimable as the code reports it).
    - **Ruling:** deviation item 42; rulings §5, §19, §37.
    - **Status:** closed. Condition (d) lifted; E04 runs of record as frozen. The "HELD (quiet window)" line was not a
      load hold: the operator log at 08:54:41 shows the hold was the corpus condition (d). E04 runs in the normal driver
      queue, not in the quiet window (item 37). The lead adds one operator-log line citing deviation item 42.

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
    - **Ruling:** rulings §5, §22.2, §25, §28 (read as citing deviation item 46 at ca639d7ac, §48), §29 (and its
      correction line); deviation item 46.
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
    - **Status:** closed for new entries; the per-entry overlap list for earlier entries is owed. It now also covers
      E08-E52, whose concurrency field repeats the 21:29:37 start value (item 41).

23. **Run-data backups were not pushed for about 7.7 h; E32-r2's bundle is not in the run repository.**
    - **What happened:** MidiGenesis-out commit 235d633f says that 55 automatic backups did not push.
      `rc1/offline/E32-r2/bundle.zip` (358 MB) is over GitHub's 100 MB file limit and blocked every push. The backups
      were re-made as one commit without that file. The file stays on disk and is excluded locally.
    - **When:** blocked from 01:07; backups 01:22-08:38; fixed 08:48, 2026-12-10.
    - **Effect on evidence:** none on any result. It bears on the "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index).
    - **Ruling:** none yet. The final secret sweep (§19) scans this bundle inside the zip.
    - **Status:** open. E32-r2's bundle needs a recorded sha256 and a stated storage place outside the repository, or
      an exclusion note. The same storage problem arose for E52-r2's bundle and the E03/E31 songs; those are closed
      (item 40).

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

### Addendum 2026-12-10, part B: post-RC1 exploratory studies (items 25-34)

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
      continued row by row. Rows 1-2 ended rc 0 on attempt 1. The ledger booked 0.191 USD for each refused row,
      4.20 USD in all, booked but not billed (reserve S 5.69 against about 1.48 true). The lane was paused and the
      chains stopped. This is the reverse of item 10's gap: it understates the reserve's room, so it only makes the
      100.00 bound more conservative.
    - **When:** before ~10:52 EST, 2026-12-10 (row times in T2-run.log).
    - **Effect on evidence:** changed run (rows rerun, item 30). Attempt 1 of each row stays in T2-run.log. No model
      output was produced, so no outcome was seen.
    - **Ruling:** rulings §31 (a)-(c). The ledger is not edited. The analysis reports true spend from the wire logs
      beside the booked figure, labelled "booked at worst case, refused before any token, not billed".
    - **Status:** closed. How the rows are analysed is fixed in item 45 (G2, T2-7, G5). Driver lesson for the post-run
      sweep: a run of consecutive 0-token rc 3 results should stop the driver.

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
    - **Status:** in force for all lanes. Analysis of the rerun rows is fixed before any T2 row is read: a cell's
      outcome is its last attempt that reached the model (G2); rows 3-24 are read from their "-a2" folders (T2-7); cost
      is billed wire-log USD with booked-not-billed beside it (G5) (item 45).

31. **Key split for lane O.**
    - **What happened:** owner, lead session, 11:07 EST: "as recommended". O runs on key-5 only, fenced from the old
      binaries; the frozen lanes use key-3, then key-4. If key-5 runs dry, O stops, and resumes on what is left on keys
      3-4 only after the frozen lines end, rerunning the same cell. If keys 3 and 4 run dry first, the frozen lines take
      key-5, and O yields at its next song boundary with missing reason "credit: yielded to registered lines".
    - **When:** 11:07 EST, 2026-12-10 (rulings §33 time corrected from 11:13).
    - **Effect on evidence:** missing, possibly: O pairs missing for these reasons are listed with the reason and are
      not failures.
    - **Ruling:** rulings §33; §43 ruling 3.
    - **Status:** open until GO. §43 adds that the v2 binary's own key ring holds key-5 only and that the lead logs the
      ring contents before the first send (item 52). Research checks both rules in the O driver and in itemO before
      GO.

32. **Protocol O amendment O4: owner-only blind listening as limited evidence.**
    - **What happened:** owner, research session, 11:01 EST: "Yes, limited evidence"; owner, PM session, ~10:59 EST,
      verbatim: "for listening, i dont wanna spend more than 1 hour listening to songs". O3 item 1 is replaced by
      `listening-plan-owner-60min-draft.md`: one session of at most 60 minutes, the owner as the only listener (not a
      human-participant study), blind and randomised with a recorded seed, answer key outside the folder. Part A: 20
      complete F/O pairs of 45 s excerpts, at most one per brief. Part B: a 10-excerpt garbage screen, cut first if
      time runs short. Counts only, one listener's preferences; the O3 sign test is dropped; never pooled with metrics;
      never a primary outcome; no general listener claim. The recorded seeds are now fixed: 20261210 (draw) and
      20261211 (A/B order), with the packet defaults in item 47 and the O8 additions in item 48.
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
    - **Status:** fixed; item 1 amended by O6. O-min is T0 (item 51), so its line carries the O6 T0 label
      "exploratory tools-off pilot on development briefs" (rulings §42). The O vs O-min pair order is fixed by O-f
      (item 45), and the order file has 80 rows (item 52).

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
    - **Status:** closed. Research recorded T0 on binary 65bcd68d7 at 11:38 EST (rulings §39; item 51). The T0 label
      stands as written here; §39's "tool-turn pilot" wording is superseded (rulings §42).


### Addendum 2026-12-10, part A continued: RC1 (items 35-42)

35. **Paired Newcombe interval: the stats code computes method 8 under the label "method 10"; no RC1 registered
    entry uses it.**
    - **What happened:** research checked Newcombe 1998 (Statistics in Medicine 17:2635-2650, p. 2639). Method 10 is
      method 8 with a continuity-corrected numerator of phi. The package function `paired_risk_difference`
      (scripts/experiments/stats.py:558-578) and its C++ port `pairedRiskDifference`
      (src/analysis/experiment_stats_proportion.cpp:220-242) at the frozen build 3190b5597 compute method 8 (plain
      phi) under the label "method 10". Their test (tests/r6/stats/test_effects.py:122-133) uses the same plain
      formula, so it could not catch this. The corrected numerator reproduces 17 of 18 method-10 rows of Newcombe's
      Table III; plain phi reproduces 7. `tost_paired_proportions` (stats.py:784-790) and `studio stats proportion`
      paired (studio_stats.cpp:344) inherit the label. The Round 8 stats oracle (round8/integ-next,
      tests/oracles/stats_methods/proportion.cpp:145-176, goldens newcombe_paired_score.json) repeats the plain
      formula under the method-10 label.
    - **RC1 scope (b18):** no RC1 registered analysis calls the function. The package lists it as not validated and
      refuses any entry that names it (validated_methods.json:332-334; stats.py:1931-1936). The paired-binary entries
      (E10, E29, E32, E50, E52) use exact McNemar. No RP-031 stage or R-1..R-6 block calls it. Paper v1's post hoc
      Newcombe intervals (docs/lab/paper/exp/posthoc_genre.py:22-40) are true method 10 and need no change.
    - **Disclosure line:** "The stats library's paired risk-difference interval computes Newcombe method 8 but is
      labelled method 10. No RC1 registered entry uses it. The one reported interval it affected is the post-RC1 T1
      MIDI study, re-reported under method 10 (item 43)."
    - **When:** found and ruled 11:30-11:35 EST, 2026-12-10 (rulings §36, agents-1210b/b11 and b18).
    - **Effect on evidence:** none for RC1.
    - **Ruling:** rulings §36 rulings 1 and 4; §36 update (under §38); §40. Fix is MG-1129 (post-run sweep): keep the
      existing function's numbers (frozen parity), relabel it method 8, add a separate method-10 function in Python and
      C++ with the §36 goldens, and replace the Round 8 oracle goldens. No frozen binary or registered script is
      touched.
    - **Status:** closed for RC1. The research text corrections are done (rev-redteam-fix-log-b.md and
      r8-oracle-protocol-review-2.md, dated notes at 6530ad21b). scripts/experiments/README.md:153 is a product path
      and goes with MG-1129. The 400 USD study's oracle row stays blocked until the oracle is fixed.

36. **E52-r2: not_run by the registered validity guard; no rerun, no re-analysis.**
    - **What happened:** E52-r2 exited 7 at 11:29 EST after 46 minutes. summary.json gives result_outcome not_run,
      reason "method_not_validated": the cluster bootstrap interval had fewer clusters than its validated minimum.
      Selfcheck and preflight passed; the manifest's extra `cluster_count` check is `fail`. The lead reviewed it as a
      registered method guard, not an infrastructure fault (operator log lines 38-39). Outputs are kept in
      MidiGenesis-out/rc1/offline/E52-r2 (manifest 74c70124…, plan 52f271e7…, registry b70ad7ab…).
    - **Why it is not treated like E32 (item 21):** E32 failed on a code fault in a registered method, so a corrected
      build could compute the registered analysis. E52 was stopped by the registered guard working as designed: the
      data have fewer clusters than the method's validated minimum. Any re-analysis would be a new, unregistered
      analysis.
    - **Disclosure line:** "E52 is not_run: its registered validity guard refused the cluster bootstrap because the
      data have fewer clusters than the method's validated minimum. This is a design finding (the entry was
      under-clustered for its registered method). No estimate is reported."
    - **When:** run 09:52:58 to 11:29:54 EST, 2026-12-10 (the bundle stage took about 51 min after the run ended at
      10:38:55); ruled 11:32 EST.
    - **Effect on evidence:** missing (E52 estimate, by registered rule).
    - **Ruling:** rulings §38.
    - **Status:** closed. Reported with its reason and cluster count only (the count is in §38 and the run record). A
      redesigned entry with enough clusters is listed in the post-run backlog as a candidate for a later study.

37. **Quiet window: six entries, a no-rerun failure rule; E04 moved to the normal queue.**
    - **What happened:**
      - The quiet window holds 6 entries: E06, E29, E41, E46, E49, then E15 attempt 4.
      - E04's "HELD (quiet window)" line was not a load hold. The operator log at 08:54:41 shows the hold was the
        corpus condition (d), lifted by deviation item 42 (item 20). E04 therefore runs in the normal driver queue,
        not in the quiet window.
      - A quiet-window entry that fails is recorded not_run with its failure reason and log. It counts as recorded for
        T6 and is not rerun inside the window. A later exploratory rerun needs its own deviation entry.
      - The 15-minute MidiGenesis-out backup pauses for the quiet window and resumes after T5.
    - **When:** ruled 11:31 EST, 2026-12-10, before the window opens.
    - **Effect on evidence:** none (rule fixed before any quiet-window entry runs). A quiet-window failure, if any,
      would be missing under this rule.
    - **Ruling:** rulings §37; deviation item 42; rulings §5, §19.
    - **Status:** rule fixed. E04's placement is settled. E15 attempt 4 is still to run (item 19).

38. **RP-031 stage 1: share rise equals the wire sum, 9.235848 USD; no gap growth.**
    - **What happened:** the stage 1 wire-log sum over its eight run folders (02-ab, 03-d, 04-c-P001..P006) is
      9.235848 USD. The research share rose 59.320934 -> 68.556782, delta 9.235848, difference 0.000000 in every
      folder. The ring rose 59.097536 -> 68.333384 by the same amount, so the share-vs-ring gap stayed 0.223398
      through stage 1. 228 dispatched, 228 results, 228 ok; 0 without result, 0 uncertain not resent, 0 refused by
      cap. No truncated answer of the item 10 class and no failed-after-send request occurred. 17 results stopped at
      max_tokens but were ok with usage reported, charged at reported usage and booked by the ring, so they are not in
      item 10's class. Two runs sent no paid request: 01-connect (rc 3, keyfile.path_empty; its one transport attempt
      was the loopback LM Studio probe) and 04-c-P001 attempt 1 (rc 2 before dispatch). Both left share spent
      unchanged. Ring reserved stayed 0.130600 (the pre-stage-1 hold, item 11). Key-1 was active throughout; no switch.
    - **When:** wire span 17:34:37-18:14:50 EST, 2026-12-09; reconciled 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** K06; rulings §20.4, §20.5, §24; agents-1210b/b28.
    - **Status:** closed. It confirms that item 10's gap growth starts at stage 2. The XC-08 stage 1 line is filled;
      T6 item 3 no longer names stage 1 as open.

39. **Offline entries E08, E03, E31 and E52: process integrity pass.**
    - **What happened:** a read-only check (hashes and file reads, no binary run) covered the four entries' records.
      All four ran on the frozen bin-root (46 of 46 files match the cddd8b152 manifest by sha256 and size), from the
      clean run root 3b30d4a9b, with the frozen entry text, fixture set (manifest b9cc8ccd…, set e274c2e7), evidence
      registry (b70ad7ab), multiplicity registry (7b3c1117) and claim-table rules (4c3d727d). The driver binary hash
      equals the frozen value on every operator-binary line. Selfcheck build identity reads sourceCommit 3190b5597,
      Release. The outbound probe shows no endpoints and no violations; manifests carry `mock: false`, `mode:
      registered`, `of_record: true`. In each folder the journal is complete (8 records, every checksum recomputes),
      every journal output hash matches disk, the bundle agrees with disk (the one difference is the journal itself,
      whose bundled copy is a verified prefix), and the recorded-inputs index matches the manifest. The E03 and E31
      song indexes match disk with no unindexed file. E08, E03 and E31 ended rc 0, process outcome complete. E52 is a
      consistent record of a refused run (item 36).
    - **Notes, not failures:** the run-root diff against 3190b5597 is 3 provenance files only
      (evidence-build.json, freeze-env.json, qt-listing.txt). E08's 595 call timeouts are the entry's designed kill
      moments, not exclusions. E31's `deviations.md` holds 4 notes written by the frozen analyzer; they are ruled in
      item 42. Two path corrections: the frozen entry text is docs/lab/round6/experiments-r6.md and the entry hashes
      are in scripts/experiments/frozen.json.
    - **When:** entries ran 08:51:35-11:29:54 EST, 2026-12-10; checked about 11:45 EST.
    - **Effect on evidence:** none.
    - **Ruling:** none needed (check only); agents-1210b/b20.
    - **Status:** closed. E31's notes are ruled (item 42); the storage gaps are closed (item 40).

40. **E52 bundle, and E03/E31 song files, not stored in the run repository at first; now stored.**
    - **What happened:** the 11:25 MidiGenesis-out backup (78434d178) ran before E52 ended. E52-r2's bundle.zip
      (147.6 MB, sha256 473bea03…) and bundle-manifest.json were untracked; E52-r2.txt and journal.jsonl were
      modified. The bundle is over GitHub's 100 MB file limit and had no split parts or sha256 sidecar, unlike E08 and
      E03, whose bundles are split with tracked parts. Separately, the E03 and E31 song files (9,216 and 1,296 indexed
      files) existed only under the worktree rc1-exec2/out/experiments/; only their index hash was in the summary and
      in the repository.
    - **Fix (lead):** the E52-r2 bundle was split at 11:40 EST into two parts with sha256 files and pushed to
      MidiGenesis-out at b641bbc85. The exec2 entry songs were copied to MidiGenesis-out/rc1/offline/exec2-experiments
      with SHA256SUMS.txt (12,407 files).
    - **When:** found about 11:45 EST; fix reported by the lead the same day, 2026-12-10.
    - **Effect on evidence:** none on any result. It bore on "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index), as item 23 does for E32-r2.
    - **Ruling:** rulings §42 (backups line).
    - **Status:** closed. E32-r2's own bundle gap (item 23) is a separate fact and stays open.

41. **Operator-log concurrency field repeated; operator log carries result values.**
    - **What happened:** every operator-log line since attempt 2 (21:37, 2026-12-09) reads "concurrent paid line:
      room.log:21:29:37 var-a start | Round 8 agents active: 6". The E08-E52 lines (31-37) repeat it unchanged, so it
      likely does not show the load at run time. The same lines also print each entry's result field next to the
      process fields.
    - **Disclosure line:** "The operator log's concurrency field repeats one start-time value for entries run on
      2026-12-10. The paid lines that ran during each entry are taken from room.log and the MIDI run logs, not from that
      field."
    - **When:** 2026-12-09 21:37 onward.
    - **Effect on evidence:** none. No integrity check uses the field.
    - **Ruling:** Rule B (register); rulings §24 (item 22).
    - **Status:** open, joined to item 22's owed per-entry overlap list, which now also covers E08-E52. Reader rule:
      outcome-blind readers use the `Exx.txt` process fields, not operator-log lines 31-37.

42. **E31: analyzer notes and exits ruled (two minor deviations, one material deviation); C18 not evaluated in RC1.**
    - **What happened:** E31's 4 notes in `deviations.md` are written by the frozen analyzer
      (tools/evidence/entries/e31.cpp:42-52 at 3190b5597), so they were fixed before the run. Research ruled them
      outcome-blind (agents-1210b/b33):
      1. Briefs built from the 24 songs: **minor deviation, disclosed.** Neighbouring briefs share 5 of 6 songs, so
         the 24 units are not independent albums; the entry's power text does not say this.
      2. How arms A, B and C are realised: **accepted as registered.** Disclosed: A's conformance and duplicate
         secondaries come from the loop's own checks; B and C use the album commands.
      3. B equals C by construction: **material deviation, disclosed.** The run cannot produce the registered B vs C
         ("shared bible vs independent songs") number, and arm C also has a bible. The paper must not report it as
         "no shared-bible effect". It was declared before the run (readiness matrix line 35).
      4. Exports for listening only: **accepted as registered**; they feed no metric.
    - **Exit 2 (216 calls):** these are `studio album links` (`studio.usage.unknown_command`), expected by design (the
      analyzer's BLOCKER constant; readiness matrix "Primary not_estimable"). The primary and the link-based
      secondaries have no source on this build.
    - **Exit 5 (72 calls), second minor deviation:** these are arm A's `studio auto log` (`orch.auto.run_unknown`).
      The cause is the entry script, not the product: scripts/experiments/e31/analysis.py:75 passes `auto album`'s
      `log_run` (a decision-log index) to `auto log --run`, which looks up branch `auto/run-N`, while `auto album`
      creates only `auto-album/run-N`. The product has no way to read an album run's log. It was on record before the
      freeze (fixture tests/evidence/entries/e31/real/auto_log.json, b0e55ed88, 12-07; round7/equivalence/e31.md:64)
      but was not carried into the entry text, the readiness matrix or the deviation log. E31 is the only entry that
      calls `auto log` after `auto album`; E29's use is correct. Arm A's order-percentile secondary has no source in
      any cell. No exclusion follows and no rerun is made.
    - **Other design facts disclosed (rulings §46):** the frozen analyzer writes the within-album diversity check (A
      vs C) as `not_estimable` by design (e31.cpp:495-496). B's bible holds only the key set and tempo band
      (e31.cpp:48-49). The E31 summary writes A's order percentile and A's `relations_pass` through `meanOr0`, which
      gives 0 when an arm has no values (e31.cpp:326-329, 461, 488-490); these are reported as "no source", never as 0,
      citing the per-cell `orders.json` nulls. E31 is the only member of C18-R2's Holm family, so p = 1 there and last
      at round level (m stays 17); no other entry's adjusted p changes. experiments-r6.md:565 says Holm for
      secondaries where the registry says BH; the registry governs (frozen text not edited).
    - **Disclosure line:** "E31's primary and its link-based secondaries have no source on the frozen build (the
      album links command does not exist there), as declared before the run; E31 keeps p = 1 in its Holm family.
      Arm A's order-percentile secondary has no source in any cell, because the entry script passed the wrong run
      reference to `auto log`, a fault on record before the freeze (minor deviation). Neighbouring briefs share 5 of 6
      songs (minor deviation). Arms B and C are equal by construction, so the registered B vs C contrast cannot be
      computed (material deviation). Claim C18 is not evaluated in RC1."
    - **When:** E31 ran on 2026-12-10 within 08:51:35-11:29:54 EST (item 39); notes ruled 11:42 EST (f018dd0a5); paper
      use 11:46 EST (9cc1ed6d4); exit 5 ruled 11:47 EST (a6462227f).
    - **Effect on evidence:** missing (E31 primary, its link-based secondaries, arm A's order-percentile secondary,
      the within-album diversity check, and the registered B vs C contrast; C18 has no RC1 test). Exclusions 0 is
      correct: the registered rule excludes only crashes and timeouts.
    - **Ruling:** rulings §42, §46, §48 (meanOr0 backlog), §49; agents-1210b/b33, b38.
    - **Status:** closed. Round 8 follow-ups: a product id so `auto log` can address an album run (own test), a
      separate entry id for a new E31 version that uses it, and the `meanOr0` fix (lead's backlog). C18 wording
      changes go with the post-run manuscript pass (b7).


### Addendum 2026-12-10, part B continued: post-RC1 exploratory studies (items 43-52)

None of these lines is an RC1 entry or evidence of record. Each is labelled exploratory and never pooled with RC1.

43. **T1 MIDI study interval re-reported under true Newcombe method 10.**
    - **What happened:** T1 (exploratory, not evidence) registered method 10 (midi-lane-studies-protocol.md:39-40;
      t1-report.md:28), but research's own script computed it with plain phi, which is method 8 (item 35). The first
      report's lower limit also carried a double rounding. Research recomputed T1 under method 10 at 90%, with method
      8 beside it. The cited protocols are read the same way (rulings §40): N1, the MIDI-lane protocol's "method 10"
      is true method 10; N2, the T1b protocol's interval uses the corrected phi, its script is checked first against
      the §36 goldens, and decision rule (b) is read on the method-10 interval; N3, the RR protocol's quoted T1
      interval (line 26) is method 8, and the RR-1 criterion and the pooled T1 + RR-1 estimate are read on method 10;
      N4, older dated working notes that say "method 10" are read as true method 10 and are not rewritten. No cited
      protocol file was edited.
    - **Disclosure line:** "T1's interval was first reported under method 8 labelled method 10. It is re-reported under
      method 10 (rulings §36 ruling 3). The T1 verdicts are unchanged."
    - **When:** T1 first reported 08:29 EST (2d3384181); ruled 11:30 EST; protocol notes 11:40 EST (fed116b43);
      t1-report.md corrected with a dated note 11:42 EST (6530ad21b), 2026-12-10.
    - **Effect on evidence:** changed run (re-analysis of the same T1 data; nothing re-sent). Not RC1.
    - **Ruling:** rulings §36 rulings 2-3; §36 update; §40 N1-N4. All post-RC1 analyses (T1b, RR, O, the 400 USD
      study) use true method 10, with method 8 beside it as a sensitivity row.
    - **Status:** closed. The method-10 and method-8 limits are in §36 ruling 3 and t1-report.md and are not restated
      here.

44. **Protocol O amendment O7: which Newcombe method.**
    - **What happened:** "method 10" in protocol O §2, §5 and O5 item 3 means Newcombe's method 10 (Wilson score limits
      combined through the continuity-corrected phi), with method 8 beside it as a sensitivity row. This covers the F
      vs O primary and the O vs O-min contrast. The product's `paired_risk_difference` and `studio stats proportion`
      paired are not used for these intervals. Research computes both intervals with its own script and checks it
      first against the §36 goldens. No other part of the protocol changes.
    - **When:** 11:40 EST, 2026-12-10 (fed116b43), before any O send and before O's protocol sha is pinned in its
      deviation entry.
    - **Effect on evidence:** none (before any O send). The O driver computes no intervals, so no paid tooling depends
      on MG-1129.
    - **Ruling:** protocol O §5 amendment O7; rulings §36; b26 P8.
    - **Status:** fixed.

45. **Pre-outcome analysis rulings for T1b, T2, RR and O.**
    - **What happened:** before any T1b, T2, RR or O outcome was read, research adopted b4's defaults, with G1 settled
      by §36:
      - **General:** a cell's outcome is its last attempt that reached the model, deduped on (line, arm, prompt or
        brief, seed) (G2). "Provider-refused" means refused before any answer and not successfully rerun; failures
        after an answer are outcomes (G3). A cap or budget refusal mid-cell is operational missingness, excluded from
        the primary and counted failed in a sensitivity row; T2's `budget.tokens` refusals stay outcomes under A4 (G4).
        Cost is billed wire-log USD, with booked-not-billed beside it (G5).
      - **T1b:** the 5% threshold rounds down (as T1's A2). Scope is all run medium cells, with a complete-pairs row;
        0 accepted cells at a limit is "not estimable" and fails (c).
      - **T2:** blocks with 0 role loops count for the tokens estimand only; a complete block has all 4 rows with an
        analysable final attempt; a route failure after tokens is a failed outcome; tolerance floor(2n/24); bootstrap
        with Python `random.Random(20261209)`, `choices` over blocks, nearest-rank percentiles, and [0, 0] does not
        exclude 0; rows 3-24 are read from their "-a2" folders (T2-7).
      - **RR:** RR-1's verdict is the replication criterion only. Pooled T1 + RR-1 is reported with a method-10
        interval and no verdict. The sample map is fixed (A 6-7 = RR-1 direct, B 6-7 = RR-2, C4 = RR-3, C5 = RR-5,
        D3 = RR-4).
      - **O:** the T0/T2 line is written before the first O send (O-a; item 51). A transport failure after tokens is
        "not complete", with a sensitivity row excluding those pairs (O-b). Complete means rc 0, a committed song and an
        indexed .mid (O-d). §33 yields and key-5 stops are missing reasons, not failures (O-e). Pairs are numbered 1-40
        in fixed brief order, seed 4 before seed 5; odd pairs run O first, even pairs O-min first, and the pinned order
        file must match (O-f; item 52). Listening seeds are fixed (O-h; item 47).
      - **T1b and RR-1 script choices (rulings §45, b31, no row read):** "reached the model" (G2) means input plus
        output tokens above 0, as for T2. A sent request with 0 output tokens and a provider or transport code is
        provider-refused (G3); a provider failure after output tokens is an outcome. T1b rule (a) counts only the @12
        medium cells that reached the model. If no @12 cell reached the model, rule (a) does not hold vacuously: the
        verdict is "not estimable at 12", with the reason; if rule (c) cannot be computed because billed USD is
        missing, the verdict is "not estimable at 12: billed USD not given". "No gain per USD shown at 12" is used only
        when a cost ratio was computed and is above 1.25. Rule (c) and every G5 figure use billed USD from the wire logs, passed per line; the
        cells.jsonl `usd` fallback is reported only as a labelled sensitivity ("not G5"). RR-1 per-arm USD is the sum
        of that arm's wire-log request charges.
    - **Disclosure line:** "Before these rulings research had seen only the two aggregates already disclosed in §27 and
      O1 (b4)."
    - **When:** recorded 11:27 EST (fc202eee4); T1b and RR-1 script choices 11:45 EST (867d88390) and addendum 11:47
      EST (813109f3c), 2026-12-10.
    - **Effect on evidence:** none (rules fixed before outcomes).
    - **Ruling:** rulings §34 (G1 by §36; method 10 per item 43); §45 and its addendum under §49.
    - **Status:** fixed. These rules settle how item 30's attempt-2 cells are analysed (G2, T2-7, G5).

46. **T2 field mapping and reduced-cap rule fixed before any T2 row was read; a later commit-flag glimpse.**
    - **What happened:** from the lead's map of real_validation.cpp at 8555d5e46, research fixed: role loops =
      `generation.tool_loops` (the lead then confirmed `generation.tool_loops_durable` is a subset, so the denominator
      is `tool_loops` alone); failed loops = entries in `generation.tool_loop_failures[]` with code
      `response.tool_input`, `response.truncated`, `tool.loop_limit` or `budget.tokens`, each counted once; h = count of
      `tool.loop_limit` entries; approved proposals = `generation.proposals.approved`; completed song =
      `final.committed` true; USD = `wire_log_totals.charged_usd`; plan validity = `plan.status` and `plan.real_path`.
      Not recorded and so not reported: turns per role loop, a successful loop's outcome, role per send and a
      budget.tokens counter.
    - **Reduced caps (corrected by §41):** reduced caps are not in result.json; they are counted from wire-log
      dispatch lines. §35 as first written counted every dispatch below the cell's `role_max_tokens`. That would have
      marked the fixed role literals (lead composer 1024, critic 800 and the others, kept by A4) as failures in the 1500
      cells although no session total ran low. The corrected rule: a dispatch is a reduced cap only when its
      `max_tokens` is not one of the values the request would carry with a full session (the plan limit, the cell's
      `role_max_tokens`, the run's `max_tokens`, and each role literal in role.cpp at 8555d5e46 computed through
      min(literal, max(maxOutputTokens, roleMaxTokens)) for that cell). The script reads the literals from the source
      once and lists them. Reduced caps are added to the numerator with f capped at 1 (primary) and left out in a
      sensitivity row; per-cell lists of below-cap dispatch values are still printed.
    - **Commit-flag glimpse:** at about 11:35 EST a song-keeping check (b23) read `final.committed` on T2 rows while T2
      was running, so research learned per-attempt commit counts, a T2 secondary. The field map and denominator were
      fixed before this. The §41 correction came after it; it is a code-reading fix (role.cpp), made with no T2 row
      read, and does not use the commit flag.
    - **Disclosure line:** "During T2, a song-keeping check read the per-row commit flag, so research saw per-attempt
      commit counts (a T2 secondary) before the analysis. The T2 field rules were fixed earlier. One later correction
      (which dispatches count as reduced caps) was made from the source code, with no T2 row read."
    - **When:** map ruled 11:29 EST; denominator settled 11:31-11:32 EST; glimpse note 11:35 EST; reduced-cap rule
      corrected 11:41 EST (d64ed86e0), 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 T2-4, §35, §35 update (under §37), §35 note (under §38), §41; agents-1210b/b27. The five
      observability items named in §35 and `--plan-max-tokens` in result.json go to MG-1128.
    - **Status:** closed.

47. **Listening packet defaults (protocol O amendment O4).**
    - **What happened:** research confirmed b5's packet defaults. The draw seed is 20261210 and the A/B order seed is
      20261211. Part B's garbage-screen pool leaves out O comparison and O-min songs. Loudness is matched by RMS (-23
      dBFS, -1 dBFS peak ceiling), not LUFS. Short material is padded with silence; the excerpt start is never moved
      earlier. The renderer is FluidSynth with FluidR3_GM; the oscillator is used only by a dated ruling and only for a
      whole packet. MG-500 A/B alignment and MG-632's inferential ranking are not used.
    - **When:** 11:27 EST, 2026-12-10, before any listening packet was built.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-h and packet-defaults line; protocol O §5 amendment O4 (item 32).
    - **Seed scope (rulings §44):** the second seed (20261211) covers side assignment within each pair, presentation
      order and the blind file codes. The first seed (20261210) covers only the draw of songs.
    - **Status:** fixed. Packet tooling is an engineering hand-off (b5). O8 adds details (item 48).

48. **Protocol O amendment O8: listening details from the literature check.**
    - **What happened:** O4 stays as written, with six additions that change no count, pair or draw: a 15 ms linear
      fade-in beside the 1 s fade-out; the BS.1770 integrated loudness (LUFS) of each excerpt logged in the key after
      RMS matching, with pairs more than 1 LU apart flagged in the report and not re-matched; the section of the 30%
      start recorded for both sides of each pair (from the song's own section map); a time stamp per trial, with Part A
      counts also reported for the first and second ten trials, descriptively; a 1-2 minute pause between parts A and
      B, and "no preference" stated as a valid answer; and the report table and limitation wording committed before the
      session. Not adopted: repeated swapped pairs and a synthetic garbage anchor (they would add trials to a fixed 60
      minutes).
    - **When:** 11:40 EST, 2026-12-10 (fed116b43), before any O send and before the listening packet is drawn.
    - **Effect on evidence:** none.
    - **Ruling:** protocol O §5 amendment O8; agents-1210b/b25; rulings §44.
    - **Status:** fixed. Rulings §44: the BS.1770 loudness method must be checked against the primary text (ITU-R
      BS.1770-5 Annex 1) and recorded in the source register before the tool is built. Until then the 48 kHz
      coefficient test stays pending, and LUFS is a logged guard only, never a matching step.

49. **Protocol O form guard: stated-form rules fixed from the brief texts.**
    - **What happened:** no code implements the form guard; it exists only in protocol O's wording and only reports.
      Before any O song is read, research fixed a per-brief stated-form table from the brief texts
      (m-batch-briefs-v1.txt, sha256 76e4d18c…6994; table in b12) and three rules: (1) the five ambiguous rows keep
      their ranges (pop-1 8-9, latin-1 5-6, jazz-1 3-4, chiptune-1 4 or more, gospel-1 4-5), and a count inside the
      range is "within"; (2) length uses the run option `--duration 180` with ±20% (144-216 s), measured to the last
      note end; (3) sections are scored by count only, not label or order. Key, tempo and metre are checked exactly as
      stated; trap-1's "half-time feel" is 4/4.
    - **When:** 11:29 EST, 2026-12-10, before any O send.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-g and its form-guard line.
    - **Status:** fixed.

50. **O-c: no 0-token billing refusal among the M3 (F arm) cells.**
    - **What happened:** the lead scanned M3-run.log (95 lines) and all 40 M3 result.json files. None holds a credit,
      usage-limit or billing refusal. The only failure codes are provider.max_tokens and response.truncated. The 11
      rc 3 stops are plan refusals or max-token stops after tokens were produced. No F cell becomes operational
      missingness under O-c.
    - **When:** 11:28 EST, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-c result. The plan-token fix is Round 8 MG-1128 (citing 7c01540bd).
    - **Status:** closed.

51. **O-min = T0 (`--role-tools off`) on binary 65bcd68d7, recorded before any O send.**
    - **What happened:** research reviewed branch chore/reserve-role-tools-off, head 65bcd68d7 on a5e6992e2 (one
      commit, two files), reading the full real_validation.cpp diff. With tools off, each role asks in one plain request
      with no tool loop. Invalid values, off combined with role tool turns, use on any command but aisong, and a resume
      with the other value all exit 2 with nothing written or sent. Off records `role_tools: "off"` and
      role_tool_turns 0. O6's three conditions held: (a) identity report 63/63 files identical between a5e6992e2 and
      65bcd68d7, and the copied-out mg_qt_tests.exe has sha256 128b46a9…1dfa
      (MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release); (b) `TestRealValidationConnect::reserveRoleToolsOff`
      passes, and the targeted ctest ran 358/358 passed; (c) research GO.
    - **Condition, now resolved (rulings §47):** §39 required a new identity report, copy-out and re-check if the
      base-build check added commits to a5e6992e2, with a T2 fallback if it failed. The lead's check added no commits.
      The quality files match byte for byte and defaults identity against 8555d5e46 is 77/77. Its one test failure
      (`cli.r6_studio_client_cli_parity` e057) also occurs on 8555d5e46, comes from long Windows working paths
      (`ws.archive.io`, archive_container.cpp:291) and does not touch aisong; it is a separate Round 8 fix. No fullsong
      ran. O and O-min use the single binary 65bcd68d7, O-min stays T0, and the a5e6992e2 copy is kept for reference
      only. The choice never switches once O has started.
    - **Label (rulings §42):** O6 item 4 governs. The O-min line is labelled "exploratory tools-off pilot on
      development briefs". §39's "exploratory tool-turn pilot" wording is superseded.
    - **Report caveat:** each role's user turn can differ between arms because the songs develop differently; system
      prompts are byte-identical up to the tool guidance. The contrast is "tools offered (with loops) vs one plain turn
      per role", and calls per song are reported beside it.
    - **When:** 11:38 EST, 2026-12-10 (c21390feb), before any O send; label settled 11:42 EST (f018dd0a5); base-build
      re-check recorded 11:46 EST (da4688758).
    - **Effect on evidence:** none (before any O send).
    - **Ruling:** rulings §39, §42, §47; protocol O §5 amendment O6; rulings §34 O-a.
    - **Status:** closed.

52. **Protocol O: eight run-file questions ruled before GO.**
    - **What happened:** with no O outcome in existence, research ruled the lead's run-file questions (agents-1210b/b30):
      1. Preset: "the documented model maximum v2 accepts" is read from v2's own ranges: `--role-max-tokens 4096`,
         `--session-output-tokens 65536`, `--role-tool-turns 32`, `--aisong-repairs 5`. Any `budget.tokens` refusal or
         reduced cap is reported per arm.
      2. Plan tokens: the plan limit stays as in M3's logged command ("no other option changes"). O3 item 3 still
         reports plan length against 8192. The plan-limit question belongs to plan16k (M6a/M6b) and MG-1128, not O.
      3. Keys: the v2 binary's own key ring holds key-5 only, so O cannot draw on keys 3-4 except through §33's marker
         that the frozen lines have ended. The lead documents the ring contents in the run log before the first send.
      4. Share: O spends from its own named share on the v2 ring, so S - S0 is O's spend alone; if that is not
         possible, O's spend is the sum of its own wire logs and the bound uses that sum.
      5. Label: as item 51.
      6. The 6.00 USD GO file name carries the arm: `O-GO-<brief>-s<seed>-<arm>` (arm O or Omin).
      7. Reruns: a refusal before any token is rerun as the same cell in a fresh `-a2` folder (§32). A refusal after
         answered calls is never resent; on resume that song continues from its checkpoint with no resend of answered
         or uncertain requests.
      8. Cap priority: the order file runs as fixed. Before each O-min song the driver checks that the headroom under
         S0 + 300.00, after that song's W, still covers the W of every remaining O song. If not, the remaining O-min
         songs are skipped (missing reason "cap priority for O") and the remaining O songs run.
      - Counts: 40 O songs and 40 O-min songs, so the order file has 80 rows. Its expected LF sha256 is
        6411c6e30ae2a589acdca21ddb7609fff3afe7d20145829d157364fcb1e7ef80; the lead's file must match.
      - Lane check: the O driver watches only its own recorded PIDs, never any process that merely uses the reserve
        build or r6-evidence.
    - **When:** 11:42 EST, 2026-12-10 (c85a22b65), before any O send.
    - **Effect on evidence:** none (before any O send). O-min songs skipped for cap priority are missing with that
      reason (as item 33).
    - **Ruling:** rulings §43; §32, §33; protocol O §5.
    - **Status:** fixed. The pre-GO checks are open (see the open list): ring contents logged, order file sha match,
      and research's check of both key-split rules in the O driver and itemO (item 31).


### Still open after this addendum (2026-12-10, about 12:05 EST)

Carried from b8:
1. Run# and request ids of the 6 stage-2 truncated answers, from the stage-2 wire logs (item 10).
2. D1 exact command line per run (item 17; rulings §20.9 (c)).
3. Per-entry overlap list of paid lines for offline entries run before the E04 pass, now also for E08-E52 (items 22,
   41).
4. E32-r2 bundle.zip sha256 and storage place outside the repository, or an exclusion note (item 23).
5. E15 attempt 4, last in the quiet window (items 19, 37).
6. Request times of the T2 rows 3-24 refusals, from T2-run.log (item 28).

New:
7. Protocol O pre-GO checks: ring contents logged, order file sha256 match, and research's check of both key-split
   rules in the O driver and itemO (items 31, 52).
8. BS.1770 loudness method checked against ITU-R BS.1770-5 Annex 1 and recorded in the source register before the
   packet tool is built (item 48; rulings §44).
9. MG-1129 (post-run sweep): relabel method 8, add method 10 with the §36 goldens, replace the Round 8 oracle
   goldens, fix the inherited labels and scripts/experiments/README.md:153; the 400 USD study's oracle row stays
   blocked until then (item 35).

Tracked as Round 8 backlog, not counted here: the `auto log` album-run product id and the new E31 entry id, the
e31.cpp `meanOr0` fix (item 42), the e057 long-path test failure (item 51), and MG-1128 (item 46).

Closed by this merge: b8 open 5 (E04 part) and 6 (O-min choice); b32's new items 1 (E31 notes, §42; exit 5, §49),
2 (storage, item 40), 3 (research text corrections done at 6530ad21b; README:153 moved to open 9) and 4 (O-min label,
§42); the T1 re-report (item 43); and the O-min base-build condition (item 51, §47).

**Count:** items 7-52 (46 items: Part A 26, items 7-24 and 35-42; Part B 20, items 25-34 and 43-52). Open: 9 (6
carried from b8, 3 new).

---

## Not done here

- No register text, rulings line, protocol, deviation log, b8, b32 or frozen file was edited.
- No outcome, adherence value, rank, metric, score or interval value was stated. T1's limits, E52's cluster count
  and T2's commit counts stay in their source rulings.
- Rulings §44-§49 landed (11:45-11:47 EST) while this merge was written and are folded in. A ruling after §49 is not.
