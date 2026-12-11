# Steer 13 input S8: next studies and budget

Research input for steer.md section 13 ("Steering round 3"), 2026-12-10 (EST). Doc-only: it registers nothing,
spends nothing and reads no run output. Paths are under `docs/lab/research-review-audit/` (RRA) on `research/paper`
unless stated otherwise. The commit shown is each file's last commit.

## 1. The 400 USD study after Round 8

**What it is now.** The owner answered "Exploratory, dev briefs" on 2026-12-09. Since then the study has been a
pre-specified exploratory comparison: intervals only, no alpha, no confirmatory claim. "Peer-reviewed" means three
things: a frozen protocol (P06), an outside reviewer (O09/P08) and a registration venue (O08)
(RRA/agents-1210/a8-study400-plan.md a3e28d407, top note). The design has two families on one sealed brief set:
- F1: native B vs C, at 0 USD, with paid D as a secondary.
- F2: paid S (scoped regeneration) vs W (whole song), with S-nolock.

F2's primary is E (edits needed to reach an acceptable export) for H2 and H3. The owner chose "H2 and H3
(Recommended)", and H1 (locked-material preservation) is a tested secondary (RRA/rev14-new-study-protocol-draft.md
48db4314e, section 17 Q1; RRA/option3-400-proposal.md b889f1ced, section 0). Funding, the final n and whether D runs
follow by arithmetic from the sealed triggers T1-T6. Nobody picks them. The owner answered "Approve both
(Recommended)" (rev14 header).

The rev14 draft still contains Holm and alpha text. a8 R12 replaces it with DESIGN 1.2; until that is done, the
"no alpha" reading comes from a8.

**Readiness rows still open** (a8 sections 1.1-1.3):

| Owner | Open rows |
|---|---|
| Engineering and joint | E15 (plan folds into MG-1102..1110), E18 (stats oracle; paired Newcombe and the large-sample HL are in, BCa, the percentile fallback and Pratt zeros are left), E19 (output path), J01 (X06 closeout), and E01-E14, E16, E17 placed but not passed |
| Research | R01-R04, R06-R09, R11-R13, R15, R19-R22, R24, R25, R26 |
| Owner and PM | O06 (model), O07 (volunteers and consent), O08 (venue), O09 (reviewer), O12 (oracle or product values primary), O16 (Holm rule; proposed as moot), O17 (activating the budget and keys), O19 (amendment 005), O20 (listening test), O21 (terms per key) |

R26 is still undecided. The design says the HL interval is normal-approximation at 95%. The product's
`hlExactInterval` is exact with a default level of 0.90. The oracle's interval is large-sample at 0.95. Research leans
to (a): the exact interval at 0.95, with the level passed explicitly (a8 section 1.4).

**Ordered path to preregistration** (a8 section 4):
1. Research groundwork at 0 USD: R15, R11 then R01, R25 hand values plus the verified S3 anchors, R26, R04 then R03,
   R08 and R24.
2. Owner packet through the PM: O19 first, then O06-O09, O12 and O20 together.
3. Amendment window: E15 and the rest of E18.
4. Round 8 waves 2-3: E01-E03, E09, E10 and E17.
5. List freeze (R20, at least 196 briefs).
6. A5 free pilot, then R06.
7. T6 (verdict), then R07, then the allowed RC1 variance fields, then R09.
8. R12, the protocol assembly.
9. P06: freeze and preregister.

The paid pilot (cap 28) comes after P06, behind J01, P07 and R13.

**Cost and sample size** (a8 section 3.2; m is the charged USD of the dearest S, W or S-nolock cell):

| m (USD per cell) | Pilot | Final n | D kept | Ceiling USD | Expected spend USD |
|---|---|---|---|---|---|
| 0.11 (like bench direct) | 4.91 | 150 | yes | 185.6 | about 72 |
| 0.22 (direct plus repair) | 9.83 | 150 | yes | 291.1 | about 144 |
| 0.35 (like bench tools at 6 iterations) | 15.63 | 120 with D (150 without) | yes | 358.1 | about 191 |
| 0.56 (like aisong) | 25.01 | 80 (T1e only; sealed T1 not met) | no | 357.0 | about 193 |

- Below about 0.35 USD per cell, the binding limits are the number of briefs and the n ceiling of 150, not money.
- Half-width on the headline paired share is about 0.05-0.10 at n = 150 and above 0.10 at n = 100 (a8 section 3.3).
  A half-width of 0.05 is out of reach.
- The T1 figure (54/60 vs 35/60) is used only as sensitivity, never for choosing the contrast or for funding (a8
  section 3.3; sealed section 6).

**New findings from a8** (proposed rows, not yet in the tracker; a8 section 1.5):
- **N1.** "Method 10, no continuity correction" is ambiguous. In Newcombe 1998, method 8 has no continuity correction;
  method 10 has uncorrected limits with a corrected phi. The two give different values on published rows, for example
  (20, 12, 2, 16): m8 0.0618-0.3242 vs m10 0.0562-0.3292. Fix: reword the protocol and add a golden test where the two
  differ.
- **N2.** The confidence level must be a tested parameter. T1b and RR use 90%; the study uses 95%.
- **N3.** A per-arm, per-brief SD is not an allowed field in sealed section 6. A dated note must name it before it is
  read, and it may be used for sizing only.

## 2. The internal paper plan

Source: RRA/rev06-16-internal-paper-plan.md (cd15d9e4d).
- **Title and banner.** The current paper becomes "Internal RC1 exploratory research - not for submission", for good.
  It answers a narrower question than the registered comparative one: what the deterministic substrate does with the
  plans it is given (section 1.1). The comparative question passes unchanged to the 400 USD study, which cites this
  paper only as design rationale.
- **Labels.** Every paragraph carries one of six evidence labels: Observed, Product test, Exploratory association,
  Literature, Post-hoc explanation or Untested hypothesis. There is also a banned-word list (section 2.1).
- **RC1 slots.** RC1 results go only into fixed slots A-J, which are filled after the runs end. RC1 grades go to the
  technical report as history (section 2.8 and section 8 item 1).
- **Limits.** Section 3 lists 20 claims not made. Deviation items 26-35 are disclosed beside the results they touch
  (section 7).
- **The 11 topic files** (section 6.1):
  1. README
  2. manuscript
  3. technical-report
  4. assertionoutline
  5. experiments
  6. deviations
  7. sources
  8. reviews
  9. candidate-studies
  10. findings-backlog
  11. songwriter-guide (outside `paper/`)
- **File count.** The A9 merge map gives every one of the 562 tracked paper files exactly one target: 527 go into the
  topic files, 7 stay as byte-preserved records and 28 are deleted. The research-side total is 11 topics plus 8
  records, or 19 (RRA/agents-1210/a9-paper-merge-map.md e34ec8af3, section 1).
- **Still open in A9.** Seven of the map's open questions still need answers (A9 section 5):
  - Q1: which file is the 8th record;
  - Q2: `deviations.md` takes appended rows only;
  - Q3: hash-pinned working files;
  - Q4: `reproduction-rules.md`, which `mg_evidence reproduce` reads by path;
  - Q5: `equivalence-checklist.md`;
  - Q6: the map for the research subfolders;
  - Q7: generated files.

## 3. Remaining money and the deadline

- **Credit.** At 22:46 EST on Dec 9 the owner reported "exactly 800 left accross the keys 2 to 5"
  (RRA/rc1-disclosure-register.md:494). The research lead put the remaining key credit at about 610 USD at 09:47 EST
  on Dec 10. That figure is not yet in a committed file. Stage 2 and R-1..R-6 have ended, with 130.396822 and
  219.371478 USD of research spend (RRA/agents-1210/a1-rc1-analysis-status.md 7c803644b, section 1).
- **Deadline.** The keys expire on Dec 13. No line starts after Sat Dec 12 22:30 EST (RRA/t1b-protocol.md:81,
  RRA/rr-replication-protocol.md:58, RRA/midi-frozen-vs-optimised-draft.md section 5). T1 bench lines stop at 22:00
  (RRA/midi-lane-studies-protocol.md:21).
- **Approved caps:**

| Line | Cap USD | Share | Basis |
|---|---|---|---|
| T1b (bench tool iterations 6 vs 12, frozen build) | 120 | engineering | t1b-protocol.md cc00354b1; deviation item 44 (main ff66d7140) |
| RR (replication of T1, plus balanced A/B/C/D samples) | 150 (planning about 91) | research | rr-replication-protocol.md c255a3fc2 section 3; item 45 (main 1fee5d909) |
| T2 (role tokens x role turns, reserve build) | 100 | reserve | midi-lane-studies-protocol.md ec5c4bf0a; item 43 (main 64c2a9900) |
| Lane O (40 songs comparing frozen and optimised builds, then production) | 300 | engineering MIDI | midi-frozen-vs-optimised-draft.md O2 (ac3469572) |
| **Sum** | **670** | | about 60 above the 610 left |

- **What the shortfall means.** The caps cannot all be reached. The per-line credit gate decides what is cut unless an
  order is set beforehand. Lane O's own rule already stops the run at its cap and reports complete pairs if the 40
  comparison songs do not fit (O2).
- **The 400 USD study is separate.** It needs owner activation of a budget and keys (O17), after Round 8. None of the
  610 USD can fund it, and all of that credit expires on Dec 13.

## 4. Priority order (research's recommendation)

1. **Close the evidence lane at 0 USD.** That means the offline entries (1 of 40 recorded at about 09:00; a1 section 1),
   the Sunday quiet window and the T6 (verdict). Under CLAUDE.md's 2026-12-09 amendment, this is what lets Round 8
   merge into main.
2. **Paid lines before Sat 22:30, in this order:**
   1. RR, which extends the evidence-adjacent result, is cheapest per unit of information and has frozen research
      money.
   2. T1b, which settles a product default the 400 USD study's tools arm prices.
   3. Lane O's 40-song comparison.
   4. T2.
   5. Lane O production, last, as the line that uses up whatever credit is left (it makes no comparative claim).

   Cuts come from the bottom of this list.
3. **After Dec 12.** Run the internal paper fill (slots A-J) after T6. Run the a8 step 1 groundwork and the O19 packet
   now, since they need no money. Then follow the a8 order to P06.

## 5. Decisions for the owner

1. **Order and cuts for the 610 USD against 670 of caps.**
   - Recommended: the order in section 4 item 2, with cuts from the bottom, so that lane O production absorbs the
     shortfall.
   - Alternative: leave it to the credit gate's first-come order.
2. **O19 and amendment 005** (T1e, floor 60, pilot stops re-based).
   - Recommended (a8 section 1.3): seal 005 now, and decide the money at the funding decision.
3. **One owner packet for P06** (O06, O07, O08, O09, O12, O20; O16 proposed as moot).
   - Recommended: ask all of them in one PM packet now.
   - For O08, research suggests a public registry with an embargo option rather than a private timestamped commit,
     because an outside reviewer and a public venue are what "peer-reviewed" means here. This is research's lean,
     not an a8 recommendation.
4. **The 8th research record** (A9 Q1).
   - Recommended (a): keep `preregistration.json` until the study protocol is frozen, then swap it out after X06 by
     amendment, for 19 files.
   - Alternative (b): keep both, for 20 files.
5. **Unspent 400 USD study money.** At prices like bench direct, about 70-150 USD is expected to be spent, and the rest
   stays idle under the sealed rules (a8 section 3.2).
   - Recommended: leave the rules unchanged and revisit only by amendment before A5.
   - Alternative: pre-name a use now.

## Open questions for ChatGPT

1. Is a sealed-trigger exploratory comparison with no alpha, an outside reviewer and a registered venue enough to call
   the 400 USD study "peer-reviewed"? Or should one contrast be confirmatory?
2. Given that n is limited by briefs (ceiling 150, half-width 0.05-0.10), is a finer paired endpoint or a within-brief
   replicate design a better use of the idle budget than more briefs?
3. For the last 610 USD, does putting replication (RR) ahead of the optimised-build comparison (lane O) give the best
   evidence per dollar? Would you cut differently?
4. R26: exact Wilcoxon-inverted HL at 0.95, or the normal approximation with a pinned rounding rule? Which would an
   outside statistical reviewer expect?
5. Do the internal paper's six evidence labels and its 20 "claims not made" leave anything a reader could still take
   as an overclaim?
