# Option 3 at 400 USD: native B vs C plus paid S vs W, one shared brief set

Status: research proposal for the owner, sent through the PM, 2026-12-09. It answers the owner's question "can we do
both and spend the full 400?" about option 3 of the R05 memo. It registers nothing, allocates no MG id and spends
nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were not opened or searched.

Pins (research/paper): [r05-design-memo.md](r05-design-memo.md) 394183433;
[rev14-candidate-studies.md](rev14-candidate-studies.md) 7feede747;
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) aa06b19fc (sections 11-14);
[../paper/candidate-studies.md](../paper/candidate-studies.md) 254e1ea0c;
[study400-readiness.md](study400-readiness.md) 33805182e; [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md)
297361a3a (S9-5, S9-6, S9-12a, S9-12b); [../paper/findings-backlog.md](../paper/findings-backlog.md) 7d09de9ae;
[r08-novelty-prep.md](r08-novelty-prep.md) 584b7a542; RC1 costs from
[../paper/v2/rp031-stage1-commands.md](../paper/v2/rp031-stage1-commands.md) fcb838c67 (step 0 and the stage 2
table) and [../paper/v2/rp031-report.md](../paper/v2/rp031-report.md) b73c8de7f. Round 8 rows from `round8-plan.md` on
origin/round8/integ 8e42fb39e (plan lists MG-1000..MG-1103). `design-gap-routes.md` is not committed on any branch
yet; this file does not depend on it.

## 0. Summary

- **Design.** Two registered families on one sealed brief set. Family 1 (F1) asks the context question: native B vs
  C, 0 USD, with arm D (paid contextual planner) as its secondary. Family 2 (F2) asks the scope and lock question:
  paid S vs W and S vs S-nolock. Each family has its own Holm family and its own pilot stop.
- **Split (recommended).** Target n = 150 briefs. Planned 283 USD, reserve 80, committed 363. A margin of 37 USD is
  never committed. The run cap is 390; the 400 key-ring cap is never reached.
- **What the money buys.** Not mainly power for S vs W. SeraEdit already compares a scoped protected route with a
  full rewrite (R08, 584b7a542). The new parts are the lock-on vs lock-off ablation (S vs S-nolock), the oracle-counted
  endpoint, the matched native B vs C contrast and the native-vs-AI-planner step (arm D). The extra n is mostly for
  those, and it is free for F1 once the briefs exist.
- **The real cost of n is briefs, not dollars.** n = 150 needs about 195 written briefs instead of 130.
- **Expected spend.** Planning prices are twice the recorded ones. Actual spend is likely about half of planned,
  near 140-150 USD. Committing 363 does not mean spending it.

## 1. Allocation of the 400 USD

### 1.1 Per-cell cost assumptions

| Cell | Planning USD per cell | Source | RC1 analogue | Note |
|---|---|---|---|---|
| S (scoped plan, locks, at most 1 repair) | 0.30 | REV-14 protocol section 13 (recorded about 0.15 x 2) | No RC1 measure | Scoped requests carry the base song; token size unknown |
| S-nolock (same request, no locks) | 0.30 | Same | No RC1 measure | Same bytes as S |
| W (whole-song plan, "keep everything else", at most 1 repair) | 0.60 | Same (twice S) | RC1 arm A largest stage 1 cell 0.164776, 2x 0.329552 | Planning price is 3.6x the RC1 maximum |
| D (S request plus declared context, locks, at most 1 repair) | 0.40 | This proposal: S plus one third for context input tokens | No RC1 measure; RC1 arm A 2x 0.33 as sensitivity (R05 section 2) | Set by the paid pilot before n is fixed |
| B, C, native A, R0, E0, controls | 0 | Offline | none needed | Time and compute recorded |

Worst-case factors, from committed RC1 figures only:
- **In-flight reservation.** RC1 step 0 reserved 9.351000 USD for 12 A+B cells, about 0.78 USD per cell, against a
  largest actual cell of 0.164776 (about 4.7x). The study's request guard reserves this way, so a block of 10 briefs
  with 4 paid arms (40 cells) holds about 31 USD in flight. The 37 USD margin covers one block.
- **Price factor on the total.** The final-n rule (section 1.3) is computed at 1.0x, 1.5x and 2.0x the planning price.

### 1.2 Recommended split (n = 150 target)

| Line | Cells | Planning USD | Planned | Committed | Note |
|---|---|---|---|---|---|
| Paid pilot: 10 research-written dev briefs x (S, W, S-nolock, D) | 40 | 1.60 per brief | 16 | 16 | Cost, validity and refusal only; no outcome read |
| F2 main: 150 briefs x (S, W, S-nolock) | 450 | 1.20 per brief | 180 | 180 | Final-n rule may lower n to 60 |
| F1 arm D: 150 briefs x D | 150 | 0.40 per brief | 60 | 60 | Dropped first if n would fall below 60 |
| Replicates: random 30 briefs, second sample of S and W | 60 | 0.90 per brief | 27 | 27 | Test-retest, reported, not tested |
| **Planned total** | **700** | | **283** | | |
| Reserve: definite transport failures (one retry each) and price overrun only; never to raise n after outcomes | | | | 80 | As REV-14 |
| **Committed total** | | | | **363** | |
| Margin, never committed (absorbs one block's in-flight reservation) | | | | 37 | |
| **Key-ring hard cap (enforced in code)** | | | | **400** | Never reached |

F1's primary arms (B, C), native A, R0, E0, the controls N1-N4 and P1-P3, the A5 pilot and all analysis cost 0 USD.

### 1.3 Final-n rule at three price factors

Fixed now, applied after the paid pilot and before the withheld set is opened. Budget for main plus replicates =
390 run cap - 80 reserve - actual pilot spend (16 assumed). n is the largest multiple of 10 in [60, 150] that fits.

| Price factor on planning prices | Per brief (S+W+S-nolock+D) | Replicates | n that fits |
|---|---|---|---|
| 1.0x (planning prices hold) | 1.60 | 27 | 150 (ceiling) |
| 1.5x | 2.40 | 40.5 | 100 |
| 2.0x | 3.20 | 54 | 70 |

If fewer than 60 briefs fit: drop D first (F1 secondary "not run"), then S-nolock (H3 "not run"), then narrow and
re-approve. F2 is never run below 60 as confirmatory. F1's native primary keeps the full brief count whatever the
paid n is, because it costs nothing.

### 1.4 Cap-stop rule

- The key ring keeps the 400 USD hard cap. It is never touched.
- Every paid line runs with `--cap 390` against the study share's cumulative spent plus reserved. The request guard
  refuses, before sending, any request that would pass it (as in RP-031 stage 2).
- A block of 10 briefs starts only if spent + reserved + the block's worst-case reservation is at most 390.
  Otherwise the run stops and the remaining briefs are "not run (cap)", excluded from the paired analysis and
  counted.
- The 80 USD reserve is spent only on one retry of a definite transport failure, or on a price overrun. Uncertain
  requests are never resent (S9-6 e). The reserve never raises n after an outcome is seen.
- No paid call before the owner's separate activation of the budget and keys at P08 (O17).

## 2. What the extra spend buys

### 2.1 Exact McNemar: the discordant-pair rule

For a binary paired endpoint, only discordant briefs count. With m discordant briefs split b and c, the two-sided
exact p is min(1, 2 x P(X <= min(b, c))) for X ~ Bin(m, 0.5). So:
- at alpha 0.05 at least 6 discordant briefs are needed, all one way (b = 6, c = 0: p = 0.03125); 5 can never be
  significant (p = 0.0625);
- at alpha 0.025 (Holm first step of 2) at least 7 (b = 7, c = 0: p = 0.015625);
- critical b at alpha 0.05: 9 of 10, 15 of 20, 21 of 30 discordant; at 0.025: 9 of 10, 16 of 20, 22 of 30.
- Checks against the MG-1047 goldens: b = 8, c = 1 gives 0.0390625; b = c = 5 gives 1.

### 2.2 Power by exact binomial enumeration

Discordance rate d per brief, 80/20 split of discordant briefs. Scratch script `mcnemar_power.py`, run with
`python -I`, imports no repo code (sha256 572ea2a921ba8b8149604faff219a587e46ea8b233b4a538df4aeb8fa2fd2a12; kept in
the session scratchpad, not committed). Power = sum over m of P(m | n, d) x P(reject | m, split 0.8).

| n | alpha 0.05, d = 0.10 | d = 0.20 | d = 0.30 | alpha 0.025, d = 0.10 | d = 0.20 | d = 0.30 |
|---|---|---|---|---|---|---|
| 60 | 0.15 | 0.46 | 0.69 | 0.08 | 0.36 | 0.57 |
| 80 | 0.26 | 0.62 | 0.82 | 0.17 | 0.50 | 0.74 |
| 100 | 0.36 | 0.74 | 0.90 | 0.27 | 0.63 | 0.85 |
| 120 | 0.45 | 0.82 | 0.95 | 0.35 | 0.74 | 0.92 |
| 150 | 0.58 | 0.90 | 0.99 | 0.47 | 0.85 | 0.97 |

Smallest n (step 10) with power at least 0.80: alpha 0.05: d 0.10 needs 240, d 0.20 needs 120, d 0.30 needs 80;
alpha 0.025: 280, 140 and 90.

Wilcoxon on E (REV-14 section 12, normal approximation, efficiency 0.955, two-sided alpha 0.025; recomputed by the
same script):

| d_z | n = 60 | n = 100 | n = 120 | n = 150 |
|---|---|---|---|---|
| 0.2 | 0.23 | 0.39 | 0.46 | 0.56 |
| 0.3 | 0.51 | 0.76 | 0.83 | 0.91 |
| 0.4 | 0.78 | 0.95 | 0.98 | 0.99 |

### 2.3 Gain per family

- **F1, B vs C (0 USD).** If A5 picks a binary primary (requested-edit success or acceptable export) at d near 0.20,
  power rises from 0.46 at n = 60 to 0.90 at n = 150 (alpha 0.05, m = 1). This is the largest gain in the plan and
  it costs no USD. At d = 0.10 even n = 150 gives 0.58: master 7.3's rule (narrow to exploratory under about 10%
  discordance) still holds, and more n would not rescue it.
- **F1 secondary, D vs S and D vs C (paid D only).** Same table at alpha 0.025 (Holm m = 2). At n = 150 and d = 0.20
  power is 0.85; at n = 100 it is 0.63. D is the native-vs-AI-planner step that R08 found not covered by prior work.
- **F2, S vs W on E (H2).** At n = 100 the MDE is d_z about 0.32; at 150 it is about 0.26. SeraEdit already reports
  this contrast (strict success 72/110 vs 63/110, 34/110 wrong refusals). Extra n here buys a tighter replication,
  not a new finding. On its own it is not worth the briefs.
- **F2, S vs S-nolock on E (H3).** This is the new part of F2 (R08 D1 (a)). It is likely the small effect: if the model
  seldom touches locked material, most pairs tie and E behaves like a binary endpoint at d of 0.10-0.20. n = 150 moves
  power at d = 0.20 from 0.63 (n = 100) to 0.85 (alpha 0.025). This is the main paid reason for n = 150.
- **Not worth it.** n above 150: d = 0.10 needs 240-280 briefs, beyond the authoring capacity, and the REV-14
  range ends at 150. A second paid study (CS-3, CS-5, CS-6) would need its own engineering (C05) and a third brief
  set; option 3 already uses the headroom.

### 2.4 Change to F2's primary family that follows from R08

Proposed with the split, and it answers O01 and O05 together: F2 primary family = H2 (E, W - S) and H3 (E, S-nolock
- S), Holm m = 2. H1 (P) moves to the secondary family, since P under S is near 1 by construction. S-nolock is no
longer the first arm dropped by the final-n rule; D is. If the owner keeps REV-14's H1 and H2 as primaries, the
split and costs do not change.

## 3. Costs beyond money

- **Fresh briefs.** One shared withheld set serves both families: every brief gets B (= E0), C, native A, R0, S, W,
  S-nolock and D. n = 150 at REV-14's ratio of 130 written per 100 used means about 195 written briefs (130 for
  n = 100). Each needs a description, a change request, a lock set of at least 16 notes and 2-4 closed scope checks.
  C and D need a declared context. The proposal is that it is not authored: MG-1061 (RegionContext) computes it from
  the base song after the master seed is drawn and before the first attempt, and the manifest records its hash then.
  This is a P06 detail and adds no author time.
- **Author and custodian time (research estimate, not measured).** At 15-20 minutes per brief, authoring is about
  49-65 hours for 195 briefs against 33-43 hours for 130. Custodian checks at about 3 minutes per brief (template
  completeness) add 10 hours against 6.5; the overlap audit is automated (REV-14 section 9.3) and its replacements
  scale with the count. O03 (authors, custodian) already has the longest lead time, so this is the main schedule
  cost.
- **Schedule.** The paid part waits on X06, MG-1078 and MG-1079 (wave 4) and the qualified release (wave 5) in every
  option, so the extra paid cells do not move the critical path. Main-block calls rise from 390 (REV-14) to 700 paid
  cells; wall time per cell is measured in the pilot. Two things are added to the path: the brief count (O03) and,
  for D, MG-1061 and MG-1062 before the pilot (they were already needed for C before A5). The continuity oracle sits
  on the A5 path only if A5 picks a continuity primary.
- **Holm families.** F1 primary: B vs C on the A5-chosen endpoint, m = 1, alpha 0.05. F1 secondary: D vs S and D vs C
  on that endpoint, Holm m = 2. F2 primary: H2 and H3, Holm m = 2 (or H1 and H2 if the owner keeps REV-14). F2
  secondary: REV-14's family (acceptable-as-is and full preservation by exact McNemar, cost per acceptable export)
  with H1 moved in. No correction across families; the protocol states this and reports both families in full.
  The families share briefs, so their results are correlated; this is stated too.
- **Pilot stops.** F1's pilot is A5 (0 USD, nine dev briefs). If discordance is under about 10% and no valid
  continuity oracle exists, F1 becomes exploratory, and D is dropped before P06 (its 64 USD stay unspent). F2's paid
  pilot stops F2 if more than half the cells of S, W or S-nolock fail technically; if only D fails that way, D is
  dropped and F2 continues.
- **Arm order.** Seeded and interleaved per brief over all arms (MG-1043 bench mode, FB-011).

## 4. Round 8 rows it needs

| Need | Fits an existing id | Change |
|---|---|---|
| M7 and M8 records: `route`, `context_sha256`, `regen_scope_sha256`; manifest `declared_context_sha256`, `scope_sha256`, `whole_song_scope_sha256`; codes `route_mismatch`, `context_given`, `context_mismatch`, `context_empty`, `pair_differs`, `scope_not_whole`; planted pass and fail record per M1-M8 | MG-1044 (S-8 fidelity fields, FB-006, FB-015) | Amendment note naming S9-5 at 297361a3a. Research side done |
| A full first-request hash for the S vs S-nolock check (S9-9 note) | MG-1044 | Same amendment note |
| Seeded interleaved order over the eight arms; registration of the M7 and M8 arms | MG-1043 | Amendment note |
| Native C (read-only RegionContext) and the fair B vs C comparison as kit operations | MG-1061, MG-1062 | None (already in wave 3, G14) |
| Native A (M8, whole-song regeneration, no locks) as a registered kit arm | MG-1062 | Amendment note: name A beside B and C |
| B = E0 = control P1 | MG-1059, MG-1103 | None |
| P, D_lock, E for every arm; exact McNemar | MG-1045, MG-1102, MG-1047 | None |
| Paid safety: real dry-run, `mg.auth/1`, cumulative cap, durable reserve, no resend | MG-1078, MG-1079 | None (start at X06) |
| **Paid edit routes S, W and S-nolock**: registered templates T_S and T_W; lock application set only by the registered arm; S-nolock sends the S request bytes with no lock applied | none | **New id** (proposed MG-1109 if still free; the lead allocates on round8/integ). Deps MG-1043, MG-1044, MG-1059, MG-1078. R05 already flagged that no row names the S-nolock route |
| **Arm-D planner path**: S request plus the MG-1061 context payload on the paid route, template T_D, locks as S | none | **New id** (proposed MG-1110). Deps MG-1061, MG-1109, MG-1079 |
| **Independent continuity or boundary oracle** (only if A5 picks primary candidate 2) | none | **New id** (proposed MG-1111). Deps MG-1037, MG-1102. Check MuseCPEval (arXiv:2512.14629) and SMEBENCH (arXiv:2610.36715) before defining it (R08 section 5) |
| Plan entries MG-1102..MG-1108 and the amendment notes | E15 in the readiness tracker | Still open; the three new ids join it |

Research rows added: brief count 195 in R14 and O03; R04 pilot briefs cover D; R03 expected control values add a C
pair control (B and C share scope and locks).

## 5. The owner question

"For the 400 USD study under option 3 (native B vs C plus paid S vs W, separate Holm families, one shared brief set),
which split do you choose? In every option the hard cap stays 400 and is never reached, the run cap is 390, the free
A5 pilot runs first, and actual spend is likely about half of the committed figure."

1. **n = 150, arm D kept, S-nolock in F2's primary family (Recommended).** Planned 283, committed 363 (80 reserve),
   37 margin. About 195 briefs written. Largest gain: F1 at no cost, and the lock ablation H3 that R08 found new.
2. **n = 100, arm D kept, REV-14 primaries unchanged.** Planned 203 (pilot 16, main 120, D 40, replicates 27),
   committed 283, about 117 left uncommitted. About 130 briefs written; shorter authoring lead time; lower power for
   H3 and F1 at d = 0.20 (0.63 and 0.74).
3. **n = 150 without arm D.** Planned 219 (pilot 12, main 180, replicates 27), committed 299. No AI-planner step in
   F1; one fewer new Round 8 id (no MG-1110).
