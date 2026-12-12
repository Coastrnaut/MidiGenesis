# Option 3 at 400 USD: native B vs C plus paid S vs W, one shared brief set

Status: research proposal for the owner, sent through the PM. First version 2026-12-09 (f0037281d). **Revised
2026-12-09** to answer every finding of the red team option3-400-redteam.md (research/paper:docs/lab/research-review-audit/option3-400-redteam.md) (RT-01..RT-16,
315f27e97); the change log at the end maps each finding to its disposition. It registers nothing, allocates no MG id
and spends nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were not opened or
searched.

Pins (research/paper): [r05-design-memo.md](r05-design-memo.md) 394183433;
[rev14-candidate-studies.md](rev14-candidate-studies.md) 7feede747;
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) 03e08ce71 (one no-output rule for every arm;
W gets the base plan); [../paper/candidate-studies.md](../paper/candidate-studies.md) cabef1cf8 (section 10, staged
plan); [discordance-yield.md](discordance-yield.md) 4af3bc467 (derived splits, triggers T1-T6);
[design-gap-routes.md](design-gap-routes.md) f0037281d (sections 1-5) and d00a009aa (section 6, route C for W);
[study400-readiness.md](study400-readiness.md) 33805182e; [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md)
297361a3a (S9-5, S9-6, S9-12a, S9-12b); [../paper/findings-backlog.md](../paper/findings-backlog.md) 7d09de9ae;
r08-novelty-prep.md (research/paper:docs/lab/research-review-audit/r08-novelty-prep.md) 584b7a542; RC1 costs from
[../paper/v2/rp031-stage1-commands.md](../paper/v2/rp031-stage1-commands.md) fcb838c67 (step 0 and the stage 2
table) and [../paper/v2/rp031-report.md](../paper/v2/rp031-report.md) b73c8de7f; the cap comments and guard in
tests/tools/real_validation.cpp (lines 33-41 and 413-420, read on this branch). Round 8 rows from `round8-plan.md` on
origin/round8/integ 8e42fb39e (plan lists MG-1000..MG-1103).

All numbers below come from one scratch script, `opt3_rev.py`, run with `python -I`, standard library only, no repo
import (sha256 c3c3e1594ea6711ca6461de5ff2e4822e12c4d8e006aa8c459e90bc5caaa3749; session scratchpad, not
committed). It reproduces the red team's and discordance-yield.md's checks (McNemar goldens 6/0: 0.03125, 8/1:
0.0390625, 5/5: 1; n = 100, d = 0.20, q = 0.8, alpha 0.05: 0.736; derived-split rows of discordance-yield.md
section 4).

## 0. Plan status and summary

**Owner decision on the staged plan.** The owner approved the PM's staged plan, relayed verbatim by the PM (PM
session, about 20:30 EST): "i agree, as you recommneded". As recorded in candidate-studies.md section 10:
- No budget commitment now. Whether the paid family runs, its n and whether D is kept are decided later.
- **Funding is decided by the outcome-blind trigger rule in discordance-yield.md section 7 (T1-T6)**, once, before
  the withheld set is opened, from dev-brief and pilot quantities only. The owner does not pick a split.
- The working target for briefs and engineering is the full design on one shared sealed brief set. The scoped
  paid request builder (S, W and S-nolock templates) is a Round 8 feature now. The arm-D path and the continuity
  oracle wait for A5.

So this file no longer asks the owner to choose a split. Section 1 shows what the trigger rule and the final-n
rule would fund at each price level. The only new owner question is the endpoint question (section 7).

Summary of the revision:
- **Design.** Two families on one sealed brief set. F1 (context): native B vs C, 0 USD; secondary D vs C (paid D,
  only if T6 holds). F2 (scope and lock): paid S vs W, with S vs S-nolock as a secondary. Each family has its own
  Holm family and pilot stop.
- **Endpoints.** F2 keeps REV-14's primaries, H1 (P) and H2 (E). Moving H3 into the primaries is a separate,
  optional owner question. Note (2026-12-09, O01 decided): the owner chose "H2 and H3 (Recommended)". F2 primary
  is H2 + H3 (Holm m = 2); H1 is a tested secondary. See section 3 and REV-14 rev 2026-12-09c.
- **Prices.** S and S-nolock are now priced like W (0.60 USD per cell), because under the route spec both return a
  full revised plan and carry the base plan. At planning prices the full design fits n = 110, not 150.
- **Planned at planning prices, full design (n = 110 with D):** 300 USD; reserve 80; committed 380; 10 USD below
  the 390 run cap; 20 below the 400 key-ring cap. n = 150 with D fits only if the priced cost per cell is at most
  0.79x the planning price.
- **Power.** The derived splits of discordance-yield.md replace 80/20. At the central assumptions the paid family
  is underpowered at any n under the cap (H2 Wilcoxon about 0.26-0.38 at n = 100-150). That is why the paid family
  runs only if the triggers hold.
- **Briefs.** Authors write in a seeded slot order. Every n (F1 and F2) is a prefix of that order, so n stops where
  authoring or funding stops, never by choice. Target 140 written for n = 100 and 210 for n = 150 (spare raised
  from 1.3 to 1.4 for two extra exclusions).

## 1. Allocation of the 400 USD

### 1.1 Per-cell planning prices

| Cell | Planning USD per cell | Basis | RC1 analogue |
|---|---|---|---|
| W (whole-song revised plan, base plan in the request, at most 1 repair) | 0.60 | REV-14 section 13 | RC1 arm A largest stage 1 cell 0.164776; 0.60 is 3.6x it. W also carries the base plan, which RC1 did not |
| S (scoped revised plan, locks, at most 1 repair) | **0.60** (was 0.30) | Same reply kind and base plan as W, plus the MG-453 scope payload (design-gap-routes.md 2.1, 2.2, 6.5) | none |
| S-nolock (same bytes as S, no locks) | **0.60** (was 0.30) | Same request as S | none |
| D (scoped request plus declared context, `transaction` reply, at most 1 repair) | 0.40, **an assumption**; 0.60 as a sensitivity row | Smaller reply (a transaction), larger input (base plan, scope, context). No measure | none |
| B, C, native A, R0, E0, controls | 0 | Offline | none needed |

Only W has an RC1 analogue, and it is an imperfect one. Nothing supports a claim that actual spend will be about
half of planned. Anchors only: if every paid cell cost RC1's largest arm A cell (0.164776 USD), the 540 paid cells
of the n = 110 design would cost about 89 USD, and the 700 cells of an n = 150 design about 115. At twice that,
178 and 231. The paid pilot measures the real cost per arm.

### 1.2 Full design at planning prices (n = 110, the largest that fits with D)

| Line | Cells | Planning USD | Planned | Committed |
|---|---|---|---|---|
| Paid pilot: 10 research-written dev briefs x (S, W, S-nolock, D) | 40 | 2.20 per brief | 22 | 22 |
| F2 main: 110 briefs x (S, W, S-nolock) | 330 | 1.80 per brief | 198 | 198 |
| F1 arm D: 110 briefs x D (only if T6 holds) | 110 | 0.40 per brief | 44 | 44 |
| Replicates: 30 completed briefs, second sample of S and W | 60 | 1.20 per brief | 36 | 36 |
| **Planned total** | **540** | | **300** | |
| Reserve: definite transport failures (one retry each) and price overrun only; never to raise n | | | | 80 |
| **Committed total** | | | | **380** |
| Slack to the run cap 390 / to the key-ring cap 400 | | | | 10 / 20 |

A cell has at most 2 calls (one repair), so at most 1080 calls. The T3 retest (a second S sample on the 10 pilot
briefs, discordance-yield.md section 7) adds 10 cells, 6 USD at planning price.

For comparison at planning prices: n = 150 with D would plan 388 and commit 468, so it does not fit. Without D,
n = 140 fits exactly (planned 310, committed 390). S and W alone fit n = 150 (planned 238, committed 318).

### 1.3 Final-n rule

Fixed now, applied once after the paid pilot and the trigger decision, before the withheld set is opened.

**Basis (changed from REV-14, stated).** REV-14 sets n from the dry-run worst case per cell. This rule sets n from
the expected cost: each arm is priced at 1.5 times its mean actual cost per cell in the paid pilot, the same basis
as trigger T1. The cap is still protected by the worst case, through the per-request guard and the block start rule
of section 1.4.

Budget for main and replicates = 390 run cap - 80 reserve - actual pilot spend. n is the largest multiple of 10 in
[60, 150] that fits. Priority, fixed now:
1. D is kept only if n >= 100 still fits with D (and T6 holds). Otherwise D is dropped first and F1's secondary is
   "not run".
2. S-nolock is kept only if n >= 60 fits with it (and T4 holds). Otherwise H3 is "not run".
3. If S and W alone fit fewer than 60, F2 is narrowed and re-approved, never run as confirmatory.

What the rule gives (pilot at its 22 USD planning line; f = priced cost per cell as a multiple of the planning
price; committed = planned + 80):

| f | Arms kept | n | Planned | Committed |
|---|---|---|---|---|
| 0.50 | S, W, S-nolock, D | 150 (ceiling) | 205.0 | 285.0 |
| 0.75 | S, W, S-nolock, D | 150 (ceiling) | 296.5 | 376.5 |
| 1.00 | S, W, S-nolock, D | 110 | 300.0 | 380.0 |
| 1.25 | S, W, S-nolock (D dropped) | 100 | 292.0 | 372.0 |
| 1.50 | S, W, S-nolock | 80 | 292.0 | 372.0 |
| 2.00 | S, W, S-nolock | 60 | 310.0 | 390.0 |
| 2.50 | S, W (S-nolock dropped) | 60 | 292.0 | 372.0 |

Thresholds: n = 150 with D needs f <= 0.79 (actual cost at most about 0.52x the planning price, since f is 1.5x
actual). D is dropped above f = 1.125. S-nolock is dropped above f = 2.0. F2 is narrowed above about f = 2.67.
D sensitivity at 0.60 per cell: n = 140 at f = 0.75 and n = 100 at f = 1.0; above that D is dropped as before.

Trigger T1 asks for n >= 100 for S, W and S-nolock at 1.5x the pilot's actual cost. With one cost c per cell for
those three arms, that holds when c is at most about 0.53 USD (0.89x the planning price). At planning prices
exactly, T1 fails and F2 is not funded.

Other final-n rules:
- If a cap stop (section 1.4) leaves fewer than 60 complete briefs, F2 is reported as exploratory.
- Replicates are drawn only from completed F2 briefs, by the registered generator from the master seed.
- F2's n is the first n included briefs in seeded slot order (section 5.1). F1's n is every included brief of the
  sealed set, whatever F2's n is.
- The split assumes O02 = the one-shot W route. If O02 picks `aisong` (planning price 3.20 per W cell, register
  section 0), only about 40-45 briefs fit even with S and W alone (39 if the pilot's W cells are also priced at
  3.20, 46 if not). F2 would then have to be narrowed.

### 1.4 Cap-stop rule and key safety

What keeps spend under 400 is the **per-request guard**, not a margin:
- Before every send the guard refuses any request whose worst case does not fit: spent + in-flight + worst > cap
  (real_validation.cpp:413-420). It runs under a cross-process lock (lines 33-34).
- Each reservation is at least the actual charge: an input upper bound times max(input, cache-write) price, plus
  `max_tokens` times the output price (lines 414-416).
- Reservations count inside the run cap. So the guarantee fails only if the price table is wrong or if spend
  happens outside the guard. The 10 USD between the 390 run cap and the 400 key-ring cap is slack against a wrong
  price table. It is not money in flight. (The first version said the "37 USD margin covers one block"; that was
  wrong.)
- The 9.351 USD of RC1 step 0 was a dry-run worst-case total for 12 cells (about 0.78 per cell, 4.7x the largest
  actual cell). It is used below only as a ratio for block worst cases.

Rules:
- Every paid line runs with `--cap 390` against the study ring's cumulative spent plus reserved.
- **Blocks of 10 briefs, replicates included.** A block starts only if spent + reserved + the block's dry-run worst
  case is at most 390. Otherwise the run stops, and the rest is "not run (cap)", excluded from the paired analysis
  and counted. Worst-case check at the RC1 ratio (0.78 per cell): a main block of 10 briefs x 4 arms holds 31 USD
  at f = 1.0 and 62 at f = 2.0 (3 arms: 23 and 47); a replicate block of 10 briefs x 2 arms holds 16 and 31. Since
  planned spend is at most 310, a block of up to 80 USD worst case still starts at the end of the run unless the
  reserve has been used. The replicates never run as one 60-cell block (47 USD at f = 1.0, 94 at 2.0).
- The 80 USD reserve is spent only on one retry of a definite transport failure, or on a price overrun. Uncertain
  requests are never resent (S9-6 e). The reserve never raises n.
- **MG-1079 scope (new acceptance items; today's code is not a study cap).** The code hard-codes a combined cap of
  1000 USD, shares of 500 and 400, a stop on 2026-12-12 23:59 EST and an opening balance outside the cap
  (lines 36-40). For this study MG-1079 must make these configurable and prove:
  - a study ring with a 400 USD cap, counted over every key and every process, with no opening balance outside it;
  - the study's own share and sub-cap, with `--cap` clamped to it;
  - the study's own end date in place of 2026-12-12;
  - a dry-run proof that `--cap 390` refuses a request that would pass 390.
- **Dedicated study keys.** The study uses fresh keys used for nothing else. Their provider console limits are set
  to sum to at most 400 USD, as a second guard outside the code. Rollover stays announced and does not reset the
  cumulative cap.
- No paid call before the owner's separate activation of the budget and keys at P08 (O17).

## 2. Power

### 2.1 Exact McNemar: the discordant-pair rule (unchanged, verified)

Two-sided exact p = min(1, 2 P(X <= min(b, c))), X ~ Bin(m, 0.5). At alpha 0.05 at least 6 discordant briefs, all
one way, are needed (6/0: 0.03125; 5 never suffices); at 0.025 at least 7 (7/0: 0.015625). Critical b at 0.05:
9/10, 15/20, 21/30; at 0.025: 9/10, 16/20, 22/30. Goldens: 8/1 gives 0.0390625; 5/5 gives 1.

### 2.2 McNemar comparisons, derived splits

The split q is not free: q = (1 + gap / d) / 2, from discordance-yield.md section 2. Low, central and high cases as
there. Power at n = 60 / 100 / 110 / 150.

| Comparison | Test, alpha | Case | d | q | Power |
|---|---|---|---|---|---|
| B vs C (F1 primary) | McNemar, 0.05 | low | 0.02 | 1.00 | 0.00 / 0.02 / 0.02 / 0.08 |
| | | **central** | 0.06 | 0.92 | **0.09 / 0.35 / 0.42 / 0.65** |
| | | high | 0.15 | 0.90 | 0.60 / 0.89 / 0.92 / 0.98 |
| D vs C (F1 secondary, Holm m = 1) | McNemar, 0.05 | low | 0.10 | 0.70 | 0.06 / 0.15 / 0.17 / 0.26 |
| | | **central** | 0.30 | 0.70 | **0.32 / 0.52 / 0.57 / 0.74** |
| | | high | 0.45 | 0.78 | 0.80 / 0.97 / 0.98 / 1.00 |
| D vs S (descriptive, no test) | for reference, 0.05 | central | 0.20 | 0.60 | 0.06 / 0.10 / 0.11 / 0.14 |

The first version's 80/20 table is withdrawn. At 80/20 it showed 0.85-0.97 at n = 150; the derived central values
are far lower.

### 2.3 Wilcoxon comparisons (H1, H2, H3)

H1 (P), H2 (E) and H3 (E) are exact Wilcoxon signed-rank tests on per-brief differences (REV-14 section 11). Their
power is shown two ways.

**(a) Normal approximation on d_z** (REV-14 section 12, efficiency 0.955), two-sided alpha 0.025, labelled **Holm
step 1, a lower bound**. n = 60 / 100 / 110 / 150:

| d_z | Power |
|---|---|
| 0.2 | 0.23 / 0.39 / 0.42 / 0.56 |
| 0.3 | 0.51 / 0.76 / 0.80 / 0.91 |
| 0.4 | 0.78 / 0.95 / 0.97 / 0.99 |

MDE at power 0.80: d_z 0.315 (n = 100), 0.301 (110), 0.258 (150).

**(b) Simulation on a stated E distribution with ties and E_max cells.** 2000 replicates per cell (Monte Carlo SE
at most about 0.011), fixed seed. Model:
- A pair is tied with probability 1 - d. This treats briefs where both arms fail with different E as ties, so it is
  a lower bound.
- A discordant pair has one arm with E = 0 and one failing arm. Split q as in discordance-yield.md (H2: d 0.10,
  0.30, 0.50 with gaps 0.08, 0.10, 0.25; H3: d 0.05, 0.25, 0.40 with gaps 0.02, 0.08, 0.20).
- A failing cell's E: a scope-check failure gives N_scope (uniform 8-64); lock drift alone gives 2-32; no output
  gives E_max = N_base + N_scope (N_base uniform 200-800).
- Failure mixes (scope / drift / no output): **same** in both arms 0.5 / 0.3 / 0.2. **S refusal-heavy**: S
  0.5 / 0 / 0.5, other arm 0.4 / 0.5 / 0.1. **Other arm fails large**: S 0.8 / 0 / 0.2, other arm 0.3 / 0.3 / 0.4.
- Two-sided exact Wilcoxon with midranks for m <= 25 discordant pairs, normal approximation with tie correction
  above; zeros dropped; alpha 0.025.

Power to reject in S's favour, n = 60 / 100 / 110 / 150:

| Test | Case, mix | Power |
|---|---|---|
| H2, W - S on E | low, same | 0.21 / 0.53 / 0.61 / 0.79 |
| | **central, same** | **0.16 / 0.26 / 0.28 / 0.38** |
| | central, S refusal-heavy | 0.05 / 0.05 / 0.05 / 0.05 |
| | central, other arm fails large | 0.17 / 0.29 / 0.30 / 0.43 |
| | high, same | 0.59 / 0.82 / 0.87 / 0.96 |
| H3, S-nolock - S on E | low, same | 0.00 / 0.03 / 0.03 / 0.07 |
| | **central, same** | **0.12 / 0.19 / 0.22 / 0.29** |
| | central, S refusal-heavy | 0.04 / 0.04 / 0.04 / 0.04 |
| | central, other arm fails large | 0.13 / 0.21 / 0.24 / 0.32 |
| | high, same | 0.48 / 0.72 / 0.79 / 0.89 |

H1 (P) under the no-output rule, alpha 0.025, n = 100 / 110 / 150, 1000 replicates. Model: S has P = 1 unless it
has no output (share x_S, P = 0); W has no output with share 0.03 (X8's Claude rate), else damages locks with share
d_W (P = 1 - k/|L|, k up to |L|/4, |L| uniform 16-128), else P = 1.

| d_W | x_S | Rejects for S | Rejects for W |
|---|---|---|---|
| 0.30 | 0.05 | 0.73 / 0.76 / 0.90 | 0.00 |
| 0.30 | 0.10 | 0.13 / 0.13 / 0.17 | 0.00 |
| 0.30 | 0.20 | 0.00 | 0.26 / 0.28 / 0.39 |
| 0.50 | 0.10 | 0.67 / 0.70 / 0.83 | 0.00 |
| 0.50 | 0.30 | 0.00 | 0.51 / 0.56 / 0.71 |

What this shows:
- Rank tests give no-output cells the top ranks, because E_max and P = 0 are the largest differences. A modest S
  refusal share can cancel or reverse H1 and H2. H1 is no longer "near 1 by construction": it now measures what S's
  refusals cost against what W's lock damage costs.
- The McNemar sign-test reading (2.2) is close to the "same mix" rows only. RT-10's caution holds: the size of E
  differences matters, and in which direction depends on the refusal share.
- These models are assumptions, not data. The registered report states the achieved MDE from the observed ties.

### 2.4 What the money buys, per family

- **F1, B vs C (0 USD).** The count of discordant briefs is the limit, not the split. At central d = 0.06, power
  rises from 0.35 at n = 100 to 0.65 at n = 150 (alpha 0.05). This is the main reason to write about 210 briefs,
  and it costs no USD. At d = 0.02 no n helps; master 7.3's narrowing rule (under about 10% discordance) still
  holds.
- **F1 secondary, D vs C (paid D).** The clean D contrast (section 4). Central power 0.52 at n = 100, 0.57 at 110,
  0.74 at 150 (alpha 0.05). D is the native-vs-AI-planner step that R08 found not covered.
- **F2, H2 (S vs W on E).** SeraEdit already reports this contrast (strict success 72/110 vs 63/110; 34/110 wrong
  refusals). At central assumptions power is about 0.26-0.38 at n = 100-150. Only the high case (W often damages
  locks) reaches 0.80. What the money buys here is an oracle-counted replication with the no-output rule, not a
  likely significant result.
- **F2 secondary, H3 (S vs S-nolock).** The new part (R08 D1 (a)). It is a gamble on the lock-touch rate: central
  power 0.19-0.29; trigger T4 drops it when the pilot shows few lock refusals.
- **Not worth it.** n above 150, or a second paid study (CS-3, CS-5, CS-6); unchanged from the first version.

## 3. Endpoints: REV-14 primaries are the default

**Note, 2026-12-09 (O01 decided).** The owner answered question (a), relayed verbatim by the PM: "H2 and H3
(Recommended)". The F2 primary family is now H2 (S vs W on E) and H3 (S vs S-nolock on E), Holm m = 2, as in the
sealed funding rule (study400-funding-triggers.md at aa9786350, section 1, outcome 1). H1 (P) is a tested F2
secondary; the secondary family is the acceptable-as-is rate, the full preservation rate and H1, Holm m = 3. Under
"H2 alone", H2 is tested at two-sided alpha 0.025 (sealed rule, section 5). The text below is the earlier
recommendation and is kept as written. The protocol is REV-14 rev 2026-12-09c.

F2's primary family stays as REV-14 section 11 has it: **H1 (P) and H2 (E), Holm m = 2**, exact Wilcoxon on W - S.
This matches the binding owner decision (the primary "measures locked-material preservation and the edits needed",
protocol lines 8-11). The split, the final-n rule and the triggers do not depend on the endpoint choice.

Moving H3 into the primaries is now a **separate, optional owner question** (section 7, question a). It is a third
answer to O01, beside "P and E co-primaries" and "E alone". Its pros and cons:

Pros of H3 in place of H1:
- H3 (lock on vs lock off) is the part of F2 that R08 found new. SeraEdit already covers S vs W.
- H1 shares much of its signal with H2: lock damage enters both P and E (E = D_lock + R_scope).

Cons:
- It conflicts with the binding owner text, which names locked-material preservation in the primary.
- It reverses R05, which recommended dropping S-nolock (r05 section 7 item 4).
- **H2 power cost.** H1 can reject at Holm step 1 and let H2 be tested at 0.05. With H3 (likely small) in its
  place, H2 is mostly tested at 0.025. At d_z 0.3: **0.83 → 0.76** at n = 100, 0.87 → 0.80 at 110, 0.95 → 0.91 at
  150. This is the largest cost. It is realised to the extent H1 would have rejected; section 2.3 shows H1 rejects
  only when S's no-output share is small.
- H3 is fragile. Central power is 0.19-0.29. A refusal-heavy S takes it to about 0.04. It can also reject in the
  "wrong" direction: S-nolock better than S, meaning lock enforcement cost more completions (refusals) than it saved
  (lock drift). That would be a real finding, but not the one the primary is meant to test.
- Trigger T4 may drop S-nolock before the main block. A primary family would then have a "not run" member.
- H1 is no longer near 1 by construction under the 03e08ce71 no-output rule (section 2.3), so the stated reason for
  the swap is gone.

Research recommendation: keep the default. Report H3 in the secondary family. Decide O01 at registration, before
any data, as the protocol requires (section 4).

## 4. Families and multiplicity

- **F1 primary:** B vs C on the A5-chosen endpoint, m = 1, alpha 0.05.
- **F1 secondary:** D vs C on that endpoint, Holm m = 1, alpha 0.05, only if D is funded (T6). D vs C is the clean
  pair: same generator (MG-1059), same locks, same context bytes; they differ only in who plans the scope
  (design-gap-routes.md 3.1).
- **D vs S is confounded and descriptive only.** D differs from S in three ways: the declared context, the reply
  kind (`transaction` vs `revised_plan`) and the generator that writes the notes. A difference cannot be put down to
  context. It is reported with exact CIs and no test.
- **F2 primary:** H1 and H2, Holm m = 2 (default; section 3).
- **F2 secondary:** acceptable-as-is rate (exact McNemar), full preservation rate (exact McNemar), H3 (Wilcoxon):
  Holm m = 3. Cost per acceptable export is taken out of the Holm family and reported with a bootstrap CI and no
  test claim. (REV-14 lists it as a fourth member; this is a P06 edit.)
- Note (2026-12-09, O01 decided, "H2 and H3 (Recommended)"): the two bullets above are superseded. F2 primary: H2
  and H3, Holm m = 2. F2 secondary: the two rates and H1 (Wilcoxon), Holm m = 3. H3 is in the primary family only.
- **Study-wide bound.** Each claim is made per family. With two primary families and no correction across them,
  the chance of at least one false primary claim in the study is at most 0.10 (Bonferroni bound, any dependence).
  The protocol states this.
- **Shared arms.** C is shared by F1's primary and secondary. S is used only in F2's tests; D vs S is descriptive,
  so no confirmatory test uses S across families. The families share briefs, so their results are correlated; this
  is stated too.
- Every power figure at alpha 0.025 is Holm step 1, a lower bound.

## 5. Costs beyond money

### 5.1 Briefs: seeded order, exclusions, F1's n

- **Seeded slot order.** Before authoring starts, a dated authoring seed (separate from the master seed) numbers
  210 brief slots and assigns each a scope kind (track, section, region) in about equal thirds per block of 10.
  Authors write slots in number order. Every n is a prefix of that order: F2 takes the first n included briefs; F1
  takes every included brief of the sealed set. So n stops where authoring or funding stops, never by choice.
- **Two tranches, both sealed before P06.** Tranche 1: slots 1-140 (n about 100). Tranche 2: slots 141-210 (n about
  150). If tranche 2 is never written, F1 runs at n about 100. The final n of F2 is set after P08, so writing both
  tranches is a cost paid before n is known; the tranche cut limits it.
- **Extra exclusions.** Two rules join REV-14's inclusion list (section 6), for both families:
  - the declared context is non-empty (C and D need neighbouring material; a brief with none fails before any send,
    design-gap-routes.md test 3.4-10). This narrows the frame: scopes at the very start or end of a song with no
    neighbour are out. The protocol states the narrower frame;
  - the 16-note lock-set floor and the 8-note scope floor are computed on the realised base, which authors do not
    see. The template asks authors for lock sets of at least four bars and scopes away from the first and last bar.
  Inclusion is applied after the master seed is drawn, so excluded briefs cannot be replaced after sealing. The
  spare is therefore raised from REV-14's 1.3 to **1.4 written per included brief** (an assumption; the custodian
  reports the actual rate).
- **Count and time (research estimate, not measured).** At 15-20 minutes per brief and 3 custodian minutes per
  brief:

| Included n | Written (1.4x) | Author hours | Custodian hours |
|---|---|---|---|
| 100 | 140 | 35.0-46.7 | 7.0 |
| 110 | 154 | 38.5-51.3 | 7.7 |
| 150 | 210 | 52.5-70.0 | 10.5 |

  Custodian time covers template checks only. The overlap audit is automated, but its replacements, the sealing and
  the open add custodian time not counted here.
- **Declared context is computed, not authored.** MG-1061 computes it from the base after the master seed is drawn
  and before the first attempt; the manifest records its hash then.
- **Custodian and schedule.** The authors and the custodian are unpaid volunteers (no participant payments). O03
  must name the custodian before any funding decision; T5 needs sealed briefs anyway. Relative schedule from the O03
  answer: template and check list (R14, 1.5 h research) → tranche 1 written → custodian checks, overlap audit and
  replacements → tranche 2 written and audited → both sealed, before P06. Dates are set when O03 names the people;
  at 3 authors giving 5 hours a week, tranche 1 takes about 2.5-3 weeks and tranche 2 about 1.5 weeks.
- **Note for the PM on T5.** T5 reads "at least 130 sealed briefs". At 1.4 written per included brief, 130 sealed
  briefs give about 93 included. Reading T5 as "at least 140 sealed (about 100 included)" keeps it consistent with
  T1. This is a wording note, not a new question.

### 5.2 Engineering on the paid path (after X06)

No paid route for S, W or S-nolock exists today (design-gap-routes.md section 1). The paid path needs, after X06
(design-gap-routes.md 3.5, 4.5, 6.7):

| Piece | Engineering | Research |
|---|---|---|
| Shared scoped request builder, system constant, T_S | about 4 h | 1 h |
| Route B: S-nolock (lock-free copy, pairing) | about 4 h | 1.5 h |
| Route C: W (`whole` scope mode, T_W, pairing hash, planted rows) | about 5.5 h | 2.5 h |
| **F2 routes total** | **about 13.5 h** | **about 5 h** |
| Route A: arm D (context serialisation, D operation, fidelity rows), only if T6 | about 7.5 h more (21 h in all) | about 2 h more |

Split by cycle-time rule 7 into slices of 3 h or less (about five slices for the F2 routes, about eight with D). The builder and its planted tests
may be drafted before X06 on the branch, as MG-1080 allows. Nothing runs against a real provider before X06, the
qualified release, gates S11-7 and the owner's registration. The paid path waits on MG-1078, MG-1079, MG-1080 and
MG-1081 and the qualified release in every option. Paid cells rise from REV-14's 390 planned paid cells (pilot and
replicates included) to 540 at n = 110 with D; calls are at most 2 per cell.

### 5.3 Fair baseline, pilot stops, arm order

- **Fair baseline (master 7.3).** W gets the base plan and the same request bytes as S minus the `scope` member.
  This is checked by record: W's `first_request_sha256` must equal the paired S `scope_stripped_request_sha256`
  (code `request_differs`, design-gap-routes.md 6.2). The registered W arm text says "the description, the base plan
  and the change request".
- **Pilot stops.** F1: A5 (0 USD, nine dev briefs). If discordance is under about 10% and no valid continuity oracle
  exists, F1 becomes exploratory and D is dropped (T6). F2, in REV-14 section 14's words: if more than half of the
  pilot cells fail technically in any arm, stop and fix by a dated amendment before the withheld set is opened. Added
  branch: if that arm is D only, D may instead be dropped ("not run") and F2 goes on without an amendment. Trigger T2
  (at most 20% failure per paid arm) is stricter and applies to the funding decision.
- **Repair limit for D.** S9-6 (g) lists S, W, S-nolock and the Q arms. D is added at P06 (at most 1 repair).
- **Arm order.** Seeded and interleaved per brief over all arms (MG-1043 bench mode, FB-011).

## 6. Round 8 rows it needs

| Need | Fits an existing id | Change |
|---|---|---|
| M7 and M8 records: `route`, `context_sha256`, `regen_scope_sha256`; manifest `declared_context_sha256`, `scope_sha256`, `whole_song_scope_sha256`; codes `route_mismatch`, `context_given`, `context_mismatch`, `context_empty`, `pair_differs`, `scope_not_whole`; planted pass and fail record per M1-M8 | MG-1044 (S-8 fidelity fields, FB-006, FB-015) | Amendment note naming S9-5 at 297361a3a. Research side done |
| `first_request_sha256`, `scope_stripped_request_sha256`, `paired_attempt_id`, `reply_kind`; code `request_differs` | MG-1044 | Same amendment note (design-gap-routes.md 6.2) |
| Seeded interleaved order over all arms; registration of the M7 and M8 arms | MG-1043 | Amendment note |
| Native C (read-only RegionContext) and the fair B vs C comparison | MG-1061, MG-1062 | None (wave 3, G14) |
| Native A (M8) as a registered kit arm | MG-1062 | Amendment note: name A beside B and C |
| B = E0 = control P1 | MG-1059, MG-1103 | None |
| P, D_lock, E for every arm; exact McNemar | MG-1045, MG-1102, MG-1047 | None |
| Paid safety: real dry-run, `mg.auth/1`, transport spy | MG-1078 | None (start at X06) |
| **Study cap**: configurable ring cap (400, every key and process, no opening balance outside), share and sub-cap, study end date, dry-run proof that `--cap 390` refuses | MG-1079 | **New acceptance items** (section 1.4); was "None" |
| **Paid edit routes S, W and S-nolock**: templates T_S and T_W; lock application set only by the registered arm; S-nolock sends the S bytes with no lock | none | **New id** (proposed MG-1109; the lead allocates on round8/integ). **Deps MG-1043, MG-1044, MG-1078, MG-1079, MG-1080, MG-1081.** MG-1059 removed: S, W and S-nolock do not use scoped regeneration (design-gap-routes.md 4.6, 6.8). MG-1080 scans `base_plan`; MG-1081 (`mg_real_run`) is the only place the routes run |
| **Arm-D planner path** (only if T6): T_D, `transaction` reply through MG-159 and MG-1059, locks as S | none | **New id** (not yet allocated; MG-1110 is the overlap-audit tool). Deps MG-1059, MG-1061, MG-1109 |
| **Continuity or boundary oracle** (only if A5 picks primary candidate 2) | none | **New id** (proposed MG-1111). Deps MG-1037, MG-1102. Check MuseCPEval (arXiv:2512.14629) and SMEBENCH (arXiv:2610.36715) first |
| Plan entries MG-1102..MG-1108 and the amendment notes | E15 in the readiness tracker | Still open; the three new ids join it |

Research rows: brief slots 210 in two tranches in R14 and O03; R04 pilot briefs cover D; R03 adds a C pair control
(B and C share scope and locks); P06 edits: D in S9-6 (g), the two inclusion rules, cost out of the secondary Holm
family, the study-wide bound sentence, the F2 pilot-stop D branch.

## 7. Owner questions

**(a) Endpoint question (new, optional; part of O01).** Answered 2026-12-09: "H2 and H3 (Recommended)" (owner,
relayed verbatim by the PM). Option 2 below is adopted; see the note in section 3.

"For the paid family of the 400 USD study (S vs W), keep REV-14's primaries, H1 locked-material preservation P and
H2 edits needed E (default, recommended), or put H3 (S vs S-nolock on E) in the primary family in place of H1? This
does not change the budget, the split or the funding triggers."

1. **Keep H1 and H2 (default, recommended).** Matches your binding decision that the primary measures preservation
   and edits needed. Under the new no-output rule, H1 measures what S's refusals cost against W's lock damage. H3 is
   reported as a secondary.
2. **H3 and H2.** Puts the new lock-on vs lock-off ablation in the primary. Costs: H2 power drops from 0.83 to 0.76
   at n = 100 (d_z 0.3); H3 itself has low central power (about 0.2-0.3) and can reject in the opposite direction;
   if the pilot shows few lock refusals (T4), H3 is dropped and the primary family loses a member; it reverses R05
   and departs from the binding text.

O01's other choice (P and E co-primaries, or E alone) stays open and is answered at registration, before any data.

**(b) Funding triggers and pilot cap (already sent to the PM; no new question).** The trigger rule T1-T6 and the
paid-pilot cap are in discordance-yield.md sections 6-7 and were sent to the PM. This revision only adds two
inputs for the PM: the re-priced paid pilot is 22 USD at planning prices (plus 6 for the T3 retest), and T1 holds
only if the pilot's actual cost is at most about 0.53 USD per S, W or S-nolock cell (section 1.3). The T5 wording
note is in section 5.1.

## Change log (revision of 2026-12-09)

| RT | Severity | Disposition | Where |
|---|---|---|---|
| RT-01 | blocker | **Fixed.** Endpoint change taken out of the split question. REV-14 primaries (H1 P, H2 E) are the default. H3-for-H1 is a separate optional owner question with pros, cons and the H2 cost 0.83 → 0.76 (n = 100, d_z 0.3). States the R05 reversal and the binding-text conflict. H1 rationale redone under the 03e08ce71 no-output rule (simulation) | 0, 2.3, 3, 7 (a) |
| RT-02 | major | **Fixed.** S and S-nolock priced at 0.60, like W. Full design n = 110 with D: planned 300, committed 380. n = 150 with D needs f <= 0.79. "About half of planned" removed; RC1 anchors only (89 / 115 USD at RC1 cost) | 0, 1.1-1.3 |
| RT-03 | major | **Fixed.** 80/20 withdrawn. Derived splits q = (1 + gap/d)/2 from discordance-yield.md for every comparison. H3 modelled with refusal-heavy and drift-heavy mixes; wrong-direction rejection stated | 2.2, 2.3, 3 |
| RT-04 | major | **Fixed.** Cap-stop rewritten around the per-request guard; the 10 USD is slack against a wrong price table. MG-1079 acceptance items (configurable cap, shares, end date, no outside balance, `--cap 390` proof). Dedicated study keys with console limits as a second guard. Replicates in blocks of 10 with a worst-case check | 1.4, 6 |
| RT-05 | major | **Fixed.** D vs C is F1's confirmatory secondary (Holm m = 1). D vs S marked confounded (context, reply kind, generator), descriptive only | 2.2, 4 |
| RT-06 | major | **Fixed.** Seeded slot order, so n is a prefix and stops where authoring or funding stops; two tranches (140, 210), both sealed before P06; two extra inclusion rules and spare raised to 1.4; custodian named via O03 before funding; relative schedule; T5 wording note | 5.1 |
| RT-07 | major | **Fixed.** Post-X06 engineering hours added (13.5 h for F2 routes, 21 h with D). MG-1109 deps corrected (MG-1059 dropped; MG-1080, MG-1081 added). Stale "not committed" line removed; pins updated to 03e08ce71, d00a009aa, 4af3bc467. O02 assumption stated: `aisong` voids the split (about 40-45 briefs fit) | Pins, 1.3, 5.2, 6 |
| RT-08 | minor | **Fixed.** Study-wide bound 0.10 stated; claims per family; S no longer shared across families (D vs S descriptive), C named as shared within F1; cost out of Holm (secondary m = 3); alpha 0.025 labelled Holm step 1, lower bound | 2.3, 4 |
| RT-09 | minor | **Fixed.** Change of basis stated (1.5x pilot actual cost; worst case kept for the cap); fewer than 60 complete briefs after a cap stop makes F2 exploratory; replicates drawn only from completed briefs by the registered generator | 1.3 |
| RT-10 | minor | **Fixed.** Wilcoxon power shown by normal approximation (d_z) and by simulation on a stated E distribution with ties and E_max cells, for H1, H2 and H3 | 2.3 |
| RT-11 | minor | **Fixed.** "Planned paid cells rise from 390 to 540 (n = 110 with D); calls are at most 2 per cell" | 1.2, 5.2 |
| RT-12 | minor | **Fixed.** W gets the base plan and the S bytes minus `scope`, checked by record (`request_differs`) | 5.3 |
| RT-13 | minor | **Fixed.** F1's n = every included brief of the sealed set, in seeded slot order | 1.3, 5.1 |
| RT-14 | minor | **Fixed.** D added to S9-6 (g) at P06 | 5.3, 6 |
| RT-15 | minor | **Fixed.** D's 0.40 labelled an assumption; 0.60 sensitivity row (n = 100 at f = 1.0) | 1.1, 1.3 |
| RT-16 | minor | **Fixed.** REV-14 section 14 wording used, with the D-only branch after it | 5.3 |

Other changes: staged-plan status quoted (section 0); the owner no longer picks a split, funding follows T1-T6;
the old owner question with options 1-3 is withdrawn and replaced by section 7.

## Pilot within the 20 USD cap

Added 2026-12-09 (EST). Inputs: the sealed trigger rule [study400-funding-triggers.md](study400-funding-triggers.md)
at aa9786350 (not edited) and the planning prices of section 1.1. No run output was read.

**Decided.** Owner, verbatim via the PM, 2026-12-09: "Raise the pilot cap to $28 (Recommended)". The paid pilot and
the T3 retest may use up to 28 USD after X06. The table below is kept as the record of the alternatives considered.

### Minimum counts in the sealed rule

- T1 and T2 are unknown if S, W or S-nolock has fewer than 8 pilot cells. Unknown counts as not met, and T1 or T2
  not met means Release.
- T3 is unknown below 8 retest pairs. T4 is unknown if fewer than 8 S1 cells reach a response. Either one unknown
  gives H2 alone at best.
- At 8 cells T2 allows at most 1 failure (2 of 8 is 0.25). At 10 cells it allows 2. T3 allows 2 discordant pairs at
  8 or 10. T4 needs at least 1 lock refusal at 8 or 10.
- Arm D needs its own pilot cost and failure share. With no D cells, D cannot be added. T6 still comes from A5.

### Worst-case in-flight reservation

The guard refuses a send if spent + in flight + worst case > cap (section 1.4). The pilot sends one request at a
time. So the planned spend plus one worst-case reservation must fit. Base case: 0.78 USD per cell (the RC1 dry-run
ratio of section 1.4 at f = 1.0). Stress case: 1.56 (f = 2.0).

### Options considered

Planning prices: S, W and S-nolock 0.60 per cell, D 0.40, retest S 0.60.

| Option | Cells | Planned USD | + 0.78 | + 1.56 | Fits 20? | Triggers it can evaluate | Best funding outcome |
|---|---|---|---|---|---|---|---|
| (a) 8 briefs x S, W, S-nolock + 8-pair S retest; no D | 32 | 19.20 | 19.98 | 20.76 | yes, 0.02 to spare (base) | T1, T2, T3, T4 (each at its minimum) | Full F2; D not run |
| (b) 7 briefs x 4 arms + 6-pair retest | 34 | 19.00 | 19.78 | 20.56 | yes | none of T1-T4: 7 cells per arm is below 8 | **Release, always** |
| (c) 8 briefs x 4 arms; no retest | 32 | 17.60 | 18.38 | 19.16 | yes | T1, T2, T4, D's condition; T3 unknown | H2 alone + D |
| (e) 10 briefs x S, W, S-nolock; no retest, no D | 30 | 18.00 | 18.78 | 19.56 | yes | T1, T2, T4 with 2-cell margin; T3 unknown | H2 alone; D not run |
| (f) 10 briefs x 4 arms + 8-pair retest | 48 | 26.80 | 27.58 | 28.36 | no; fits 28 (base) | all: T1, T2, T3, T4, D's condition | **Full F2 + D** |
| (g) 10 briefs x 4 arms + 10-pair retest (sealed section 8 design) | 50 | 28.00 | 28.78 | 29.56 | no; needs 29 | all | Full F2 + D |

Notes:
- Option (b) as first sketched cannot fund H2 alone. Every arm has 7 cells, so T1 and T2 are unknown and the
  table gives Release.
- Full F2 needs at least 8 x 3 pilot cells plus 8 retest pairs: 19.20 USD. Adding D needs 8 more cells (3.20). So
  under 20 USD no option can reach Full F2 + D.
- (g) is the design of the sealed section 8 at the new prices. It does not fit 28 once the reservation is counted.
  A 9-pair retest also does not fit (28.18). 8 pairs is the most that fits.

### Recommended: option (f) under the 28 USD cap

10 research-written dev briefs x S, W, S-nolock and D, plus a second S sample on the first 8 pilot briefs in seeded
order. Planned 26.80 USD; with one worst-case reservation 27.58, under 28 by 0.42.

Order, fixed before the pilot:
1. S, W and S-nolock, interleaved per brief in seeded order (30 cells).
2. The 8 retest cells of S.
3. D on the 10 briefs (10 cells), last.

Why this order. A cap stop can then only cut D cells. Losing D cells drops D ("not run"). It never makes T1-T4
unknown.

When can the cap bind? T1 is met only if the largest S, W or S-nolock cell costs at most about 0.49 USD (0.45 at a
reservation of 1.56; D at 0.40). Steps 1 and 2 then spend at most about 18.6 USD (38 x 0.49), far below 28. So when
T1 can still be met, the cap can only stop step 3, and only if D cells cost about 0.8 USD or more. At that cost D's
own n_fit test is unlikely to pass anyway. If prices are high enough to stop steps 1 or 2, T1 has already failed and
the outcome is Release in any option.

Cost stop before the retest (reads cost fields only). After step 1, compute T1 with P = step-1 spend + 4.80. If T1
cannot be met, stop: the outcome is Release, and the retest and D are not run.

Departures from the sealed note, recorded as dated deviations before the pilot (the note itself is not edited):
- the pilot cap is 28 USD, not 20 (owner decision above);
- the retest has 8 pairs, not 10. T3's rule and its minimum of 8 are unchanged;
- prices are the section 1.1 planning prices (0.60 for S, W and S-nolock), not the 0.30 of sealed section 8.
None of these widens the funding outcomes. T1-T6 and the decision table are unchanged.

### Owner question (decided)

"The paid pilot plus the T3 retest cannot fully fit in 20 USD once the in-flight reservation is counted. Which pilot?"

1. **Raise the pilot cap to 28 USD (Recommended).** Option (f): 10 dev briefs x S, W, S-nolock and D, plus an
   8-pair S retest. 26.80 planned, 27.58 with the reservation. Every trigger can be evaluated. Best outcome: Full F2
   + D.
2. Keep 20 USD, option (a): 8 briefs x S, W and S-nolock, plus an 8-pair retest, no D. 19.98 with the reservation.
   Best outcome: Full F2 without D. Every trigger sits at its minimum count, and T2 allows only 1 failure in 8.
3. Keep 20 USD, option (c): 8 briefs x 4 arms, no retest. T3 is unknown. Best outcome: H2 alone + D.

**Answer, verbatim via the PM, 2026-12-09: "Raise the pilot cap to $28 (Recommended)".** Option (f) applies.

## T1 grid (rev 2026-12-09c)

Added 2026-12-09 (EST). Inputs: the sealed rule [study400-funding-triggers.md](study400-funding-triggers.md) at
aa9786350 (not edited), amendment 001 (28 USD cap) and amendment 002 (option (f), 0.60/0.40 planning prices, cost
stop after step 1). Neither is edited. No run output was read. Every value below is hypothetical.

**Why.** An agent found that at f = 1.0 with a 0.78 USD reservation per cell, T1 gives n = 120 without D and 90 with
D, so D is dropped. Section 1.3 above shows n = 110 with D at f = 1.0. Both cannot be right.

### The formula as sealed

study400-funding-triggers.md, lines 71-80, quoted:

> 71: For each arm a: c_a = 1.5 x the largest charged USD among that arm's 10 pilot cells. Refused and failed cells
> count at their charged cost.
> 73: r_a = the largest reserved USD among that arm's pilot cells (the request guard's in-flight reservation, not
> scaled).
> 75: Per brief: B = c_S + c_W + c_Snl.
> 76: Replicates: R = 30 x (c_S + c_W).
> 77: One block in flight: K = 10 x (r_S + r_W + r_Snl).
> 78: Pilot spend: P = the pilot's actual total charged USD.
> 79: Room = 390 - 80 - P - R - K.
> 80: n_fit = the largest multiple of 10 in [60, 150] with n_fit x B <= Room. If no such value exists, n_fit is none.

Threshold (line 81): met if n_fit is at least 100. D (line 161): "B_D = B' + c_D and K_D = K' + 10 x r_D, where B'
and K' use only the funded F2 arms; the rest of the T1 formula is unchanged." D is kept only if that n_fit is at
least 100.

### Assumptions

- m = the largest charged USD per cell, the same for S, W and S-nolock. So c = 1.5m for each, B = 4.5m, R = 90m.
- d = the largest charged USD per D cell. c_D = 1.5d.
- K does not depend on m. It is the reservation r, not the charge. Base r = 0.78 per cell (section 1.4), for every
  arm and D. Stress r = 1.56. A reservation is never below the charge, so r = max(0.78, m).
- Pilot spend under option (f): every cell costs its maximum, so P = 38m + 10d (30 main cells, 8 retest cells,
  10 D cells). This is the upper bound. A lower actual P gives at most a little more Room.
- Amendment 002 cost stop: after step 1, T1 is computed with P = 30m + 4.80. If it fails, the outcome is Release and
  the retest and D are not run. The 28 USD cap never binds for m <= 0.49 (P + r is at most 25.4).
- T2-T6 met, so T1 alone decides the F2 outcome (Full F2). T5's brief cap is assumed not to bind (N_sealed >= 195).

Room with D, in short form: Room_D = 310 - 40r - 128m - 10d. So D is kept at n >= 100 when
578m + 160d <= 310 - 40r (278.8 at r = 0.78). T1 itself holds when 578m + 10d <= 310 - 30r (286.6 at r = 0.78).

### Grid (r = 0.78; last column r = 1.56)

| m | d | P | B | R | K | Room | n no D | B_D | K_D | Room_D | n with D | D kept? | Outcome | n no D / with D at r 1.56 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.30 | 0.20 | 13.40 | 1.35 | 27.00 | 23.40 | 246.20 | 150 | 1.65 | 31.20 | 238.40 | 140 | yes | Full F2 + D, n 140 | 150 / 120 |
| 0.30 | 0.30 | 14.40 | 1.35 | 27.00 | 23.40 | 245.20 | 150 | 1.80 | 31.20 | 237.40 | 130 | yes | Full F2 + D, n 130 | 150 / 110 |
| 0.30 | 0.40 | 15.40 | 1.35 | 27.00 | 23.40 | 244.20 | 150 | 1.95 | 31.20 | 236.40 | 120 | yes | Full F2 + D, n 120 | 150 / 100 |
| 0.30 | 0.60 | 17.40 | 1.35 | 27.00 | 23.40 | 242.20 | 150 | 2.25 | 31.20 | 234.40 | 100 | yes | Full F2 + D, n 100 | 150 / 90 (D dropped) |
| 0.40 | 0.20 | 17.20 | 1.80 | 36.00 | 23.40 | 233.40 | 120 | 2.10 | 31.20 | 225.60 | 100 | yes | Full F2 + D, n 100 | 110 / 90 (D dropped) |
| 0.40 | 0.30 | 18.20 | 1.80 | 36.00 | 23.40 | 232.40 | 120 | 2.25 | 31.20 | 224.60 | 90 | no | Full F2, n 120 | 110 / 80 |
| 0.40 | 0.40 | 19.20 | 1.80 | 36.00 | 23.40 | 231.40 | 120 | 2.40 | 31.20 | 223.60 | 90 | no | Full F2, n 120 | 110 / 80 |
| 0.40 | 0.60 | 21.20 | 1.80 | 36.00 | 23.40 | 229.40 | 120 | 2.70 | 31.20 | 221.60 | 80 | no | Full F2, n 120 | 110 / 70 |
| 0.49 | 0.20 | 20.62 | 2.205 | 44.10 | 23.40 | 221.88 | 100 | 2.505 | 31.20 | 214.08 | 80 | no | Full F2, n 100 | cost stop: Release |
| 0.49 | 0.30 | 21.62 | 2.205 | 44.10 | 23.40 | 220.88 | 100 | 2.655 | 31.20 | 213.08 | 80 | no | Full F2, n 100 | cost stop: Release |
| 0.49 | 0.40 | 22.62 | 2.205 | 44.10 | 23.40 | 219.88 | 90 | - | - | - | - | no | **Release** (T1 fails by 0.62 USD) | cost stop: Release |
| 0.49 | 0.60 | 24.62 | 2.205 | 44.10 | 23.40 | 217.88 | 90 | - | - | - | - | no | **Release** | cost stop: Release |
| 0.60 | any | 18.00 (step 1 only) | 2.70 | 54.00 | 23.40 | 209.80 (P = 22.80 at the stop) | 70 | - | - | - | - | not run | **Release at the cost stop** | Release |
| 0.80 | any | 24.00 (step 1 only) | 3.60 | 72.00 | 24.00 | 185.20 (P = 28.80 at the stop) | none | - | - | - | - | not run | **Release at the cost stop** | Release |

Under H2 alone (T3 or T4 not met, T1 met), D's test uses B' = c_S + c_W and K' = 10 x (r_S + r_W), so D survives
more often: n with D is 150/150/150/130 at m = 0.30, 150/140/120/100 at m = 0.40, and 120/110 at m = 0.49 with
d = 0.20/0.30.

### Three rows worked by hand

**Row m = 0.40, d = 0.20 (D kept at the minimum).** c = 0.60 per arm. B = 1.80. R = 30 x 1.20 = 36.00.
K = 10 x 2.34 = 23.40. P = 38 x 0.40 + 10 x 0.20 = 17.20. Room = 310 - 17.20 - 36.00 - 23.40 = 233.40.
120 x 1.80 = 216 <= 233.40; 130 x 1.80 = 234 > 233.40; n_fit = 120, T1 met. With D: c_D = 0.30, B_D = 2.10,
K_D = 23.40 + 7.80 = 31.20, Room_D = 310 - 17.20 - 36.00 - 31.20 = 225.60. 100 x 2.10 = 210 <= 225.60;
110 x 2.10 = 231 > 225.60; n with D = 100. D is kept. Final n = 100.

**Row m = 0.40, d = 0.40 (the agent's point).** B = 1.80, R = 36.00, K = 23.40. P = 15.20 + 4.00 = 19.20.
Room = 231.40; n_fit = 120 (216 <= 231.40 < 234). With D: c_D = 0.60, B_D = 2.40, K_D = 31.20,
Room_D = 310 - 19.20 - 36.00 - 31.20 = 223.60. 90 x 2.40 = 216 <= 223.60; 100 x 2.40 = 240 > 223.60; n = 90.
D is dropped. Final: Full F2 at n = 120. This confirms the agent's figures. (The agent's other route, P = 26.80
planned with c_D = 0.40, also gives Room_D = 216.00 and n = 90.)

**Row m = 0.49, d = 0.40 (D's own pilot spend sinks T1).** c = 0.735, B = 2.205, R = 30 x 1.47 = 44.10, K = 23.40.
The cost stop after step 1 uses P = 30 x 0.49 + 4.80 = 19.50: Room = 223.00 >= 100 x 2.205 = 220.50, so it does not
fire, and the retest and D run. The real P = 18.62 + 4.00 = 22.62. Room = 310 - 22.62 - 44.10 - 23.40 = 219.88 <
220.50. n_fit = 90; T1 is not met; the outcome is Release. Without the 10 D cells, P = 18.62, Room = 223.88 and
T1 would be met at n = 100.

### Break-even (D kept at n >= 100, Full F2)

Largest m for each D cost (exact from 578m + 160d <= 310 - 40r):

| d | T1 met (no D) if m <= | D kept at n >= 100 if m <= | n = 110 with D if m <= | n = 150 with D if m <= |
|---|---|---|---|---|
| 0.20 | 0.492 (r 1.56: 0.452) | **0.427** (0.373) | 0.391 (0.341) | 0.289 (0.250) |
| 0.30 | 0.491 (0.450) | **0.399** (0.345) | 0.363 (0.313) | 0.259 (0.221) |
| 0.40 | 0.489 (0.448) | **0.372** (0.318) | 0.335 (0.285) | 0.230 (0.191) |
| 0.60 | 0.486 (0.445) | **0.316** (0.262) | 0.279 (0.229) | 0.172 (0.133) |

Seen the other way, at r = 0.78: with m = 0.30 D is kept up to d = 0.66; with m = 0.35 up to d = 0.48; with m = 0.37
up to d = 0.41. Above m = 0.427 D is never kept under Full F2 at any d of the grid.

In the f terms of section 1.3 (priced cost 1.5x actual, D scaled with the rest, so f = 2.5m and d = 2m/3), at
r = 0.78: T1 holds up to f = 1.23; D is kept up to f = 1.02 (not 1.125); n = 110 with D needs f <= 0.94;
n = 150 with D needs f <= 0.73 (not 0.79).

### Is option 3's "n = 110 with D" reachable under T1?

Yes, but not at planning prices. Section 1.3's table sets the budget as 390 - 80 - pilot, and leaves out K and K_D
(23.40 and 31.20 USD at r = 0.78). T1 has them. So:
- At f = 1.0 exactly (m = 0.40, d = 0.267, P = 17.87 at option (f)), T1 gives n = 120 without D and **n = 100 with
  D** (Room_D = 224.93, 100 x 2.20 = 220 fits, 110 x 2.20 = 242 does not). D survives, at the minimum.
- If D costs as much as the main arms (d = 0.40 actual, c_D = 0.60) or P is taken at 26.80 planned, n with D is 90
  and D is dropped. That is the agent's result.
- n = 110 with D needs 623m + 175d <= 278.8: f <= 0.94 with D scaled (m <= 0.377, d <= 0.251), or m <= 0.335 at
  d = 0.40. At r = 1.56 it needs f <= 0.84.
- Rows f = 1.25 to 2.50 of section 1.3 (n = 100, 80, 60 with S-nolock or D dropped) do not happen under T1. T1 is
  always evaluated on S, W and S-nolock together and needs n >= 100, so above f = 1.23 the outcome is Release, not a
  smaller n or a narrower arm set. The line "T1 holds when c is at most about 0.53 USD" also omits K; with K it is
  0.49 (option (f) section above has this right).

### What the planning view must change

1. Section 1.3's table, its thresholds (1.125, 0.79, 2.0, 2.67) and section 1.2's headline "n = 110 with D" are
   computed without K. They are not the funding rule. Under T1 the planning-price case gives Full F2 + D at
   n = 100 (D at 0.40 planned) or Full F2 at n = 120 without D (D at 0.60). n = 110 with D needs costs about 6 %
   below planning prices.
2. The priority list of section 1.3 (drop D, then S-nolock, then narrow F2) does not apply as written. Under the
   sealed rule a T1 failure is Release.
3. New finding: D's pilot cells count in P. Near the T1 edge (m about 0.48-0.49) they can turn T1 from met into
   Release, and amendment 002's cost stop (step-1 spend + 4.80) does not see D's spend. Any fix (for example adding
   the planned 4.00 USD of D to the cost stop) is a dated deviation for the PM and the owner. It is not made here.
