# b103: research input to steer 13.R12, the final round (answers 13.R11 and reassessment 13.1-13.8 at round8/integ 570b2ce29)

Research lead, 2026-12-10 ~14:55 EST. This file is doc-only and outcome-blind. Facts are labelled V/R/I/U in the
parts. It is not a registration and authorises no spend.

- **Part 1:** [b103/part-1-b1-b2-rows.md](b103/part-1-b1-b2-rows.md). Item 1 (B1), item 2 (B2) and item 3 (the 48
  rows plus 2 notes). Independent d* script: b103/dstar_r12.py (462d71eb…), with output dstar_r12_output.txt
  (011adf45…).
- **Part 2:** [b103/part-2-endpoint-coverage-residuals.md](b103/part-2-endpoint-coverage-residuals.md). Item 4
  (Q9/Q10/Q11 and the other rows, the 12 F0 receipts, method 8 and 10), item 5 (coverage) and item 6 (research
  residuals).
- **Part 3:** [b103/part-3-rounds-to-backlog.md](b103/part-3-rounds-to-backlog.md). The owner's 14:45 direction: which
  "Round N" names stay on frozen records and which living docs move to backlog terms.
- **Item 7, lane receipts, is below.**

## Item 7: lane receipts (research rulings, V at research/paper)

| Lane | Status | Ruling |
|---|---|---|
| T1b L2 | complete: 3 segments, 30 distinct cells, 12.194636 USD, per-cell maximum 0.708464 | §74, §76, §77, §88, §92 |
| RR-1a and RR-1b | ended clean (re-hash 46/46) | §75, §88 |
| E44-r2 | rc=124 at 900 s, reported as is, class D final in its own row | §79, §87 |
| P1 (key 4, p1 stream, "optimised build 65bcd68d7 + p1-stream patch 0a05f7f21", cap 195) | GO given; running since 14:41:58. Row 1 charged 1.457260, so the realistic size is about 130-135 songs, not about 280. | §85, §86, §89, §90, §91, §92 |
| P5 (5 USD cost pilot) | approved in principle; GO waits on the lead's protocol sha | §80, §82 |
| P2 (O extension, key 5, cap 60, about 50 pairs) | approved; protocol not yet received; runs after O and P5 | §85, §86 |
| P3 (RR-6+, key 3, cap 60) | approved; runs after RR-5 in the §83 queue | §83, §85 |
| Key-5 release to the frozen ring | owner said yes (13:48); research confirms 4 facts before the first frozen key-5 send, after O, P5 and P2 have ended | §84, §86, §87 |
| Key 4 fence | live at 14:37:20, rc 0, main key-4 exhausted True, cap file 195.00 | §92 |
| Quiet-window PAUSE marker | accepted (§90): drivers pause at song, line or segment boundaries, and the window starts only once all have logged "paused". P1's driver has it; O, P2, P5 and frozen-ring drivers must show it before the quiet window. | §90 |

**Coverage-index path (amends part 2 item 5):** given the owner's 14:45 move away from rounds, put the proposed 281 +
50 row index at `docs/lab/engineering/backlog/coverage-index.tsv`, not under rounds/round8/, with the lead as its only
writer.

## Summary (12 lines)
1. **B1 G1:** at most 4 of 40 synthetic ordinary paths stop on the ceiling, in each arm separately. The integer is fixed
   in the decision table before pricing, and RT checks the paths are representative.
2. **B1 G2 and G3:** the 2..14 of 16 band is accepted (it only catches gross saturation; the saturation flag stays).
   A no-go ends the design, with no automatic second pilot. The estimand is the at-cap, assigned-workflow d*.
3. **Independent d* (new code):** across 120 scenarios, d* − d runs from −0.325 to +0.083. The shift is bounded by the
   larger arm's cap-stop share (proved) and is at most 0.046 where G1 holds.
4. **Pilot:** one identical 16-cell block at the main C, U and N; 16U ≤ 40,000,000 requires U ≤ 2,500,000. The floor
   is 100 (120 preferred), owner-dated before pricing, with no post-price waiver.
5. **What closes B1:** the engineering lead's both-arm F0b-4 receipt plus RT, ST's d*, the same-ceiling mock, the
   decision-table hash and the owner's floor record. b102's statement that F0b-4 is not part of B1 closure is withdrawn.
6. **B2:** R11 is right that S is settled uncached-equivalent, not billed. The word "booked" is dropped and eight
   quantities are defined. Containment is at block level. N = 4 means 192 dispatches per song, with U and n_G
   recomputed. Contingency sits inside the 400. The provider limit is defence in depth only, status U.
7. **Rows:** 48 scored (32 b101 + 16 inherited) plus 2 notes = 50 lines; 43 accept, 3 accept with amendment, 2
   counter. m2's bound is 9 pairs, not 8. v6 has 9 ordered steps, with a non-writer reviewer per row group.
8. **Q9/Q10/Q11 and the M-rows:** each has a named closing receipt, and all stay open until v6 plus a non-writer PASS.
   The 12 F0 subchecks are engineering §7 rows 1-12: 9 FAIL, 3 BLOCKED/UNKNOWN.
9. **Methods:** RC1 text says method 8, because the code computes method 8, and the bytes are frozen. Method 10's
   independence rests on two codebases checked against Newcombe Table III and the goldens.
10. **Coverage:** no 281 index exists yet. Proposed: backlog/coverage-index.tsv with 281 + 50 rows. R-02 reopens into
    Q9. R19-10 is kept, R19-21 deferred, R19-37 merged to MG-1099. RP-190 and RP-194 are labels only. Corrected text is
    given for O-07, O-08 and L-11.
11. **Rounds to backlog:** frozen and dated records keep their round names. Six living research docs plus research's
    CLAUDE.md section move to backlog ids in terminology-only commits after the steer.md rewrite. No folder renames.
12. **Lanes:** T1b L2 and RR-1 are done. P1 is running (about 130-135 songs at about 1.46 each). P5, P2, P3 and the
    key-5 release wait on their protocols and the §84 facts. The PAUSE marker must exist in every driver before the
    quiet window.
