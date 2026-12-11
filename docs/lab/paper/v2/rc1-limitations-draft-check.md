# Check of the RC1 Limitations draft (non-writer review, outcome blind)

Subject: `docs/lab/paper/v2/rc1-limitations-draft.md` at commit 735903a3d. Checked 2026-12-11 EST by a reviewer who did
not write it. Doc-only: nothing built, run or sent; no token; 0 USD.

Not opened by the reviewer: `rulings-2026-12-10.md`, anything under `docs/lab/research-review-audit/steer13/`, any
cells file, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run output, any git log subject, and any
held-out path. Seen in cited protocols and not used: the same two facts the draft discloses, plus the T1 figures quoted
in section 1 of the RR protocol (see fix 1).

Every cited file exists. Line numbers below are those of the checked file.

## Verdict: FAIL (3 major, 8 minor; all wording or citation fixes, no rule change needed)

| Check | Result |
|---|---|
| 1. Statements match cited files | FAIL: fixes 1, 2, 5, 8, 9 |
| 2. No result stated or implied; conditional wording | FAIL (minor): fixes 3, 11 |
| 3. Each item says what it can and cannot affect, with correct logic | FAIL: fixes 4, 6, 7 |
| 4. Consistent with the Methods draft and the reading guide | PASS (row classes, no pooling, per-segment rule, ITT all agree); fix 3 aligns tense with the Methods "as designed" |
| 5. 400 USD study described as exploratory unless the owner orders otherwise | PASS (lines 25-29) |
| 6. Plain English | PASS |

## Fixes

1. **Major, lines 18-20 (exposure).** Section 1 of `rr-replication-protocol.md`, which L2 and L11 cite, quotes the T1
   contrast and its 90% interval, and section 3 quotes measured costs of earlier lines. The draft discloses only "cost
   figures". Replace with: "the RR protocol quotes figures from earlier lines as design background (the T1 estimate and
   its interval in section 1, measured costs in section 3)". Keep the closing sentence.
2. **Minor, lines 37-38 (L1 source).** The surplus README covers P2 and P3 (and P4) only. For RR cite
   `docs/lab/research-review-audit/rr-replication-protocol.md`, section 4 ("Disclosure": samples added after the
   registered study).
3. **Minor, line 122 (L5).** "Lanes ran on the frozen build ..." states a run fact. Write "Lanes were designed to run on
   ..." and "for P1, a build the P1 field list labels ...", matching Methods section 2.
4. **Major, lines 125-128 (L5 logic).** The item treats build differences as a between-lane problem only, but two
   contrasts compare builds by design inside one lane: lane O's primary F vs O (F is the frozen build's batch M3 already
   recorded; O is the optimised build with `--role-tool-turns 32`, 5 repairs and maximum tokens; o-plan section 1) and the
   frozen vs optimised halves of the production batches (midi-lane protocol section 4). Add to "Can affect": "Lane O's F
   vs O contrast and the production-batch halves compare builds by design; a difference there also mixes build with
   settings, time and key, and F was run earlier than O." Change line 127-128 to: "The rules forbid cross-lane
   comparisons, apart from those a lane's own section allows and the one labelled O + P2 sensitivity row ..."
   (`exploratory-closeouts.md`, common rules).
5. **Minor, line 145 (L6).** Run order is A+B, D, C, then C2 and the variance block (rp031-report-v2.md section 9 item 2),
   so a late stop reaches the C2 and variance blocks before arm C. Write "(in RP-031, the C2 and variance blocks, then
   arm C, which is the first of the four compared arms to be hit; fill-record deviation 001, R-2; ...)".
6. **Minor, lines 149-150 (L6).** Billed cost of a censored row is a real figure; what is unknown is its uncut cost.
   Write "so cost means for the affected arm run low against what uncut rows would have cost."
7. **Major, lines 170-172 (L7 logic).** "Such zeros can only pull arm C's ITT values down against the other arms" is
   too strong. Non-model zeros can also fall in A, B or D (class 7 provenance mismatch, class 6 uncertain, class 4 room or
   cap refusals), and those push the C-minus-X differences up. Replace with: "A non-model zero in arm C pulls C's ITT
   value down; one in A, B or D pulls that arm down instead. Because stops near the end fall on arm C first (R-2), the
   net push is expected to be against C, but only tables T2b and T4b show where the zeros fell." Line 176 ("the ITT
   comparison for C is conservative") then stays correct as written, since it is conditional on zeros falling mostly in C.
8. **Minor, lines 173-174 (L7).** T1's sensitivity row (T1-R11) counts a last-key refusal as not accepted
   (`t1-t2-analysis-plan-deviation-002.md`, 002-3). Write "Nor does it touch the primary analyses of T1 or T2, where such
   cells are excluded or leave a block incomplete (T1's sensitivity row counts a last-key refusal as not accepted)."
9. **Minor, lines 247-249 (L11).** In the RR protocol, seeds are labels only: the request text carries no seed (section 2,
   amendment C2). Write "RR-1 repeats T1 on fresh samples under new seed labels, later in the window, on the same host,
   model, briefs and team, so it tests whether the result repeats on the same setup, not independent replication."
10. **Pass, noted.** L2 effort levels, L3 quotes (steer.md line 126; findings-backlog scope line), L4, L8 key rule, L9
    wall_ms definition (wall_ms-trace.md; waiting-steps-lead-confirmations.md), L10 class 6 record rule (review shells
    T-7) and L11 reproduction labels (rp-222 section 1) all match their sources.
11. **Minor, line 233 (L10).** "A gap between booked and billed USD is expected" reads as a prediction. Write "A gap
    between booked and billed USD can arise by design, because booked is a worst case; it is ..."

After these fixes, a re-check of fixes 1, 4 and 7 is enough for PASS.

## Re-check (2026-12-11 EST, same reviewer, same rules)

Verdict: **PASS**. The major items are closed and every minor item was applied as written.

- Fix 1 (major), lines 18-20: the RR protocol figures (the T1 estimate and its interval in section 1, measured costs in
  section 3) are now disclosed. Closed.
- Fix 4 (major), lines 128-132: lane O's F vs O contrast and the production-batch halves are named as cross-build by
  design, and the exception for lane sections is added. Closed.
- Fix 7 (major), lines 176-178: non-model zeros can fall in any arm, and tables T2b and T4b show where they fell. The
  reading at line 183 is still correct. Closed.
- Minor fixes 2, 3, 5, 6, 8, 9 and 11 were applied as written.

Optional polish, not needed for PASS:
- Line 20: "Neither" now covers three items. Use "None".
- Line 251: the source note still says "new seeds only". "New seed labels only" would match line 255.
- Lines 175 and 177 both say that late stops fall on arm C first. One of them can go.
