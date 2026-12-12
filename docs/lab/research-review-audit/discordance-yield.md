# Discordance yield of the 400 USD study comparisons

Status: research note for the PM, 2026-12-09. It answers "how many discordant briefs would each comparison in
[option3-400-proposal.md](option3-400-proposal.md) realistically yield?" It registers nothing and spends nothing.

No run output was read. No RC1 or RP-031 outcome, results table or stage-2 figure was read. out/, the holdout, its
backup and MidiGenesis-out were not opened, listed or searched. X38 figures were not used.

## 1. Sources used

- **SeraEdit** (doi:10.1016/j.softx.2026.103158), as recorded in [../paper/novelty-matrix.md](../paper/novelty-matrix.md)
  and r08-novelty-prep.md (research/paper:docs/lab/research-review-audit/r08-novelty-prep.md): strict success Full Rewrite 72/110, Patch Only 65/110, Sera Full
  63/110; Sera Full 34/110 wrong refusals; 0/73 scores with non-target changes. Marginals only. SeraEdit reports no
  paired table, so discordance is bounded, not known.
- **Minimal code edits** (arXiv:2609.04061): a preservation instruction cuts excess edit distance from 0.195 to 0.131.
  Over-editing persists when the model is only told to preserve.
- **DELEGATE-52** (arXiv:2604.15597): about 25% of content corrupted over long delegated edits. Whole-document edits
  lose unrelated content.
- **RevGuard** (arXiv:2611.40161, abstract only in the register): safe whole-file replacement under 5% task success;
  contracts 0 faults. Protection and completion trade off.
- **Diffs vs whole files** (arXiv:2609.05779): whole-file generation beat diff editing on task success in small code
  models. Contrary evidence on direction.
- **X4** (manuscript 5.4): 80/80 locked edits refused, state unchanged. One command-line principal, no AI actor. So a
  touch of locked material is refused for certain, but X4 says nothing about how often a model touches it.
- **X8** (manuscript 5.8): realisations are bitwise deterministic given plan and seed (183/183). Claude cells failed
  acceptance in 2 of 111, Qwen in 44 of 118 (with up to 2 repairs). Stated key: Claude direct vs the rule parser
  P-text, b = 10, c = 0 of 30 prompts; tempo vs P-hint, b = c = 0.
- **REV-14 and R05 planning assumptions** ([rev14-candidate-studies.md](rev14-candidate-studies.md),
  [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) section 12,
  [r05-design-memo.md](r05-design-memo.md) section 6): E is zero-inflated; S-nolock may be uninformative if the model
  seldom touches locks; B and C may agree on nearly every brief (under about 10% discordance).
- Not used: `r08-full-reads.md` is not committed on any branch.

## 2. Method

- d is the share of briefs where the binary outcome differs between the two arms. The binary outcome is "acceptable
  export" (E = 0), the binary form of the registered endpoint. For H2 and H3 the registered test is Wilcoxon on E;
  its non-tied share is at least d, so binary d is a lower bound on the informative pairs there.
- The split q is the share of discordant briefs that favour one arm. Given the net gap delta = p1 - p2 in the
  marginals, q = (1 + delta / d) / 2. So the split is not free: it follows from d and the gap.
- **Bounds from marginals.** d is at least |p1 - p2| and at most min(p1 + p2, 2 - p1 - p2). Independence gives
  p1(1 - p2) + p2(1 - p1). Positive within-brief correlation (hard briefs are hard for both arms) puts the true d
  between the floor and the independence value.
- **Sampling noise.** Paid arms are separate samples of a stochastic model. Two samples of the *same* arm on the same
  brief already disagree at d_noise = 2 mu (1 - mu)(1 - ICC). At mean success 0.5-0.7 and ICC 0.3-0.7 this is
  0.13-0.35. Noise discordance is split 50/50. It raises d and pulls q towards 0.5. Native arms B and C are
  deterministic (X8), so they have no noise term.
- Exact McNemar power by binomial enumeration: power = sum over m of Bin(m; n, d) x P(reject | m, q). Two-sided exact
  p = min(1, 2 P(X <= min(b, c))), X ~ Bin(m, 0.5). Alpha 0.05 for B vs C (F1 primary, m = 1); 0.025 for H2, H3, D vs
  S and D vs C (Holm first step of 2).
- Scratch script `discord_yield.py`, standard library only, run with `python -I`, imports no repo code (sha256
  6732ff310463f6d945cb3e2ee314049054aef0b252c6f29cbc54bf88f673bbb7; session scratchpad, not committed). It reproduces
  the proposal's table (n = 100, d = 0.20, q = 0.8, alpha 0.05: 0.74; n = 150, d = 0.10, q = 0.8, alpha 0.025: 0.47)
  and the MG-1047 goldens (6/0: 0.03125; 8/1: 0.0390625; 5/5: 1).

### SeraEdit bounds

| SeraEdit pair | p1 | p2 | d floor | d if independent | d max | q at independence |
|---|---|---|---|---|---|---|
| Full Rewrite vs Sera Full (W - S analogue) | 0.655 | 0.573 | 0.082 | 0.478 | 0.773 | 0.59 |
| Patch Only vs Sera Full (S-nolock - S analogue) | 0.591 | 0.573 | 0.018 | 0.487 | 0.836 | 0.52 |
| Full Rewrite vs Patch Only | 0.655 | 0.591 | 0.064 | 0.472 | 0.755 | 0.57 |

The marginal gaps are small (0.02-0.08). In SeraEdit the whole-rewrite route had the *higher* strict success. Its 34
wrong refusals mean protection cost completions almost as often as it saved them. If those analogues hold, the paid
comparisons will show many discordant briefs with a near-even split.

## 3. Per comparison

### 3.1 W - S on E (H2)

- **Direction is open.** S cannot damage locks (X4), but it can be refused (SeraEdit: 31% wrong refusals) and E then
  equals N_scope. W can damage locks (DELEGATE-52, minimal code edits), but it may meet the scope checks more often
  (SeraEdit, arXiv:2609.05779). W keeps locked notes only if it rewrites the locked tracks' plan text and seed exactly
  (X8 determinism).
- **Low, d = 0.10** (SeraEdit floor): strong brief correlation; gap 0.08 for S.
- **Central, d = 0.30**: below SeraEdit's independence value (0.48) for brief correlation, plus noise. Gap 0.10 for S.
- **High, d = 0.50**: W often damages locks; gap 0.25.
- Wilcoxon on E will see more than d, because W's lock damage and S's refusals give unequal E values.

### 3.2 S-nolock - S (H3)

- Same request bytes, separate samples. The effect exists only when the S-nolock sample touches locked material.
  Nothing in the sources gives that rate for scoped MIDI requests. Minimal code edits says it is not zero.
- In MidiGenesis a lock refusal is not a SeraEdit "wrong refusal": S refuses only the plans that would change
  locked notes, then gets one repair. So the gap favours S. But the noise term is large, because S and S-nolock are
  two samples of the same model on the same request.
- **Low, d = 0.05**: the model seldom touches locks, and outputs are stable (SeraEdit Patch Only vs Sera Full gap 0.02).
- **Central, d = 0.25**: noise 0.17-0.20 plus a lock-touch effect near 0.08.
- **High, d = 0.40**: frequent drift into locked material; gap 0.20.

### 3.3 D vs S (F1 secondary)

- Same route, same locks, same request; D only adds the declared context. Scope checks (GM program, bar count, a
  named chord) hardly depend on adjacent notes or motif. Discordance is mostly sampling noise.
- **Low 0.08** (gap 0), **central 0.20** (gap 0.04), **high 0.35** (gap 0.10).

### 3.4 D vs C (F1 secondary)

- Paid planner vs deterministic native generator under the same locks. The two fail in different ways. X8 anchors
  both sides: the LLM reads free-text facts the rule parser misses (key: b = 10, c = 0 of 30), but adds nothing when the
  native side gets the same structured hint (tempo: b = c = 0). D also fails acceptance on some cells (Claude 2/111 in
  X8 with two repairs; the product allows one).
- **Low 0.10** (C gets the request parsed into the same checks; gap 0.04), **central 0.30** (gap 0.12), **high 0.45**
  (free-text requests that the native parser misreads; gap 0.25).

### 3.5 Native B vs C (F1 primary)

- Same generator, same locks, same seed, no sampling noise (X8). Discordance comes only from context changing whether
  the scope checks pass. For the "acceptable export" endpoint that is rare. R05 and master 7.3 already expect under
  about 10%. When it happens it should mostly favour C, so q is near 0.9-1.0.
- **Low 0.02**, **central 0.06**, **high 0.15** (if A5 picks a continuity or boundary endpoint, which context can move).

## 4. Table

Exact McNemar. E[m] is the expected number of discordant briefs. Columns give n = 60 / 100 / 150. The last column
repeats the proposal's 80/20 split for comparison.

| Comparison (alpha) | Case | d | Gap | Split q | E[m] | P(m >= 6) | P(m >= 7) | Power, derived q | Power, q = 0.8 |
|---|---|---|---|---|---|---|---|---|---|
| W - S on E, H2 (0.025) | low | 0.10 | 0.08 | 0.90 | 6.0 / 10.0 / 15.0 | 0.56 / 0.94 / 1.00 | 0.39 / 0.88 / 0.99 | 0.19 / 0.56 / 0.82 | 0.08 / 0.27 / 0.47 |
| | **central** | **0.30** | 0.10 | 0.67 | 18 / 30 / 45 | 1.00 / 1.00 / 1.00 | 1.00 / 1.00 / 1.00 | **0.14 / 0.28 / 0.45** | 0.57 / 0.85 / 0.97 |
| | high | 0.50 | 0.25 | 0.75 | 30 / 50 / 75 | 1.00 | 1.00 | 0.66 / 0.90 / 0.99 | 0.86 / 0.98 / 1.00 |
| S-nolock - S, H3 (0.025) | low | 0.05 | 0.02 | 0.70 | 3.0 / 5.0 / 7.5 | 0.08 / 0.38 / 0.77 | 0.03 / 0.23 / 0.63 | 0.00 / 0.02 / 0.05 | 0.01 / 0.05 / 0.15 |
| | **central** | **0.25** | 0.08 | 0.66 | 15 / 25 / 37.5 | 1.00 | 1.00 | **0.11 / 0.20 / 0.34** | 0.47 / 0.76 / 0.93 |
| | high | 0.40 | 0.20 | 0.75 | 24 / 40 / 60 | 1.00 | 1.00 | 0.53 / 0.81 / 0.95 | 0.74 / 0.95 / 1.00 |
| D vs S, F1 secondary (0.025) | low | 0.08 | 0.00 | 0.50 | 4.8 / 8.0 / 12.0 | 0.35 / 0.82 / 0.98 | 0.20 / 0.70 / 0.96 | 0.00 / 0.01 / 0.01 | 0.04 / 0.17 / 0.35 |
| | **central** | **0.20** | 0.04 | 0.60 | 12 / 20 / 30 | 0.99 / 1.00 / 1.00 | 0.97 / 1.00 / 1.00 | **0.03 / 0.06 / 0.09** | 0.36 / 0.63 / 0.85 |
| | high | 0.35 | 0.10 | 0.64 | 21 / 35 / 52.5 | 1.00 | 1.00 | 0.12 / 0.24 / 0.39 | 0.66 / 0.91 / 0.99 |
| D vs C, F1 secondary (0.025) | low | 0.10 | 0.04 | 0.70 | 6.0 / 10.0 / 15.0 | 0.56 / 0.94 / 1.00 | 0.39 / 0.88 / 0.99 | 0.03 / 0.10 / 0.17 | 0.08 / 0.27 / 0.47 |
| | **central** | **0.30** | 0.12 | 0.70 | 18 / 30 / 45 | 1.00 | 1.00 | **0.22 / 0.43 / 0.63** | 0.57 / 0.85 / 0.97 |
| | high | 0.45 | 0.25 | 0.78 | 27 / 45 / 67.5 | 1.00 | 1.00 | 0.72 / 0.94 / 0.99 | 0.81 / 0.97 / 1.00 |
| Native B vs C, F1 primary (0.05) | low | 0.02 | 0.02 | 1.00 | 1.2 / 2.0 / 3.0 | 0.00 / 0.02 / 0.08 | 0.00 / 0.00 / 0.03 | 0.00 / 0.02 / 0.08 | 0.00 / 0.00 / 0.02 |
| | **central** | **0.06** | 0.05 | 0.92 | 3.6 / 6.0 / 9.0 | 0.15 / 0.56 / 0.89 | 0.07 / 0.39 / 0.80 | **0.09 / 0.35 / 0.65** | 0.04 / 0.15 / 0.31 |
| | high | 0.15 | 0.12 | 0.90 | 9.0 / 15.0 / 22.5 | 0.90 / 1.00 / 1.00 | 0.82 / 1.00 / 1.00 | 0.60 / 0.89 / 0.98 | 0.31 / 0.58 / 0.79 |

n for power 0.80 at the central case (step 10): H2 300; H3 390; D vs S not reached by 400; D vs C 210; B vs C 200.

Net gap needed for power 0.80 at alpha 0.025, whatever d is:

| d | n = 100 | n = 150 |
|---|---|---|
| 0.15 | 0.12 | 0.10 |
| 0.20 | 0.14 | 0.12 |
| 0.30 | 0.18 | 0.15 |
| 0.40 | 0.20 | 0.17 |
| 0.50 | 0.23 | 0.19 |

Native B vs C with q = 0.95 at alpha 0.05 needs d of at least 0.16 (n = 60), 0.10 (n = 100) or 0.07 (n = 150).

## 5. What the numbers say

1. **For the paid comparisons the count of discordant briefs is not the problem.** At central d, P(m >= 7) is about
   1 at every n. The problem is the split. Sampling noise between two paid samples adds balanced discordance. The
   proposal's 80/20 split is optimistic for every paid pair. At the derived splits the central power is 0.09-0.63 at
   n = 150, not 0.85-0.97.
2. **What decides power for the paid family is the net gap.** At n = 150 it must be 0.12-0.19 depending on d.
   SeraEdit's gaps were 0.02-0.08, and its whole-rewrite arm was ahead. Only the high cases reach it.
3. **H2 is the paid comparison most likely to work**, and mainly through Wilcoxon on E, which sees lock damage size,
   not just E = 0.
4. **H3 is a gamble on the lock-touch rate.** If the model rarely touches locked material it yields 3-8 discordant
   briefs at n = 60-150 and no power. If it often does, n = 100 is enough.
5. **D vs S should not be confirmatory.** Its discordance is nearly all noise. No n under the cap gives power. Keep
   it descriptive, or drop it. D vs C is the useful D contrast.
6. **For the native family the count is the problem, not the split.** No noise, so q is near 1, but d is small. At
   central d = 0.06 the yield is 3.6, 6 and 9 briefs at n = 60, 100 and 150. n = 150 is what makes F1 usable at
   d = 0.06-0.10. This supports writing about 195 briefs even if the paid family is never funded.

## 6. Comment on the PM's staged plan

The plan: commit the native family now; hold about 340 USD until the A5 pilot and the stage-2 data are in.

- **Committing F1 now is sound.** It costs 0 USD. Its power depends on n and on A5's endpoint, not on money. Keep the
  n = 150 brief target for F1 whatever happens to F2.
- **Holding the paid money is sound, with two cautions.**
  - The 60 USD not held must cover the 16 USD paid pilot (10 dev briefs x S, W, S-nolock, D). The pilot gives the
    cost, technical-failure and refusal inputs that the trigger needs. So the pilot runs before the funding decision,
    on dev briefs, and reads no P or E.
  - "Stage-2 data" may enter only as cost and within-arm variance inputs (REV-14 section 0: RC1 is design rationale
    and conservative cost or variance input only). No arm contrast, p value or song choice from stage 2 may enter the
    decision. Name the fields in advance. RC1 had no matched W or S-nolock arm, so there is no H2 or H3 contrast to
    peek at, but the rule must still be written.
- **The decision must not be driven by the 400 study's own results.** So it is taken once, before the withheld set
  is opened, from dev-brief and pilot quantities only, by a rule fixed in a dated note before A5 runs. It is binary:
  fund F2 under the final-n rule, or release the money. No partial funding tuned to what F1 shows on fresh briefs.

## 7. Pre-registered, outcome-blind triggers for funding the paid family

Fix these in a dated note before A5 runs and before any stage-2 figure is read. Fund F2 only if T1-T5 all hold. Each
reads only cost, validity, mechanism or variance on dev material, never an arm contrast on an endpoint.

| # | Trigger | Source | Threshold | Why |
|---|---|---|---|---|
| T1 | Cost fits | Paid pilot actual cost per cell and worst-case reservation, x 1.5; RC1 stage-2 cost per cell as a sensitivity only | Final-n rule gives n >= 100 for S, W, S-nolock inside 390 - 80 reserve | Below 100 the central power for H2 and H3 is under 0.3 |
| T2 | Technical validity | Paid pilot | Technical failure <= 20% per paid arm; no uncertain-request incident | Stricter than the 50% stop; failures become E_max ties or noise |
| T3 | Within-arm noise is bounded | Within-arm test-retest on dev briefs (a second S sample on the 10 pilot briefs, about 3 USD; or RC1 replicate cells, as a variance input only) | Same-arm discordance on E = 0 at most 0.25 | Above it the net gap needed at n = 150 is at least 0.15, beyond every gap seen in SeraEdit |
| T4 | Lock mechanism is present (for H3) | Paid pilot refusal mechanics, which the protocol already reads | Share of S first attempts refused with `ws.service.locked` >= 0.10 | Below it H3 yields 3-8 discordant briefs; drop S-nolock and fund H2 alone |
| T5 | Briefs and engineering exist | Custodian; ledger | At least 130 sealed briefs (n = 100) certified; MG-1078, MG-1079 and the paid-route id (proposed MG-1109) pass on the qualified release | Money is useless without them |
| T6 | Arm D only | A5 (dev panel) | A5 picks a primary with B vs C discordance >= 0.10 or a valid continuity oracle; D then tests D vs C only | If F1 is exploratory, D vs C has no confirmatory home; D vs S is never confirmatory |

How A5 enters: A5's B vs C discordance decides whether F1 has a confirmatory primary. It does not decide F2. If A5
narrows F1 to exploratory, F2 becomes the study's only confirmatory family, so T1-T5 matter more, not less. A5's
direction of effect is never read for the funding decision.

If T1-T5 hold: commit F2 (S, W, and S-nolock if T4) at the final-n rule. If T1, T2 or T5 fail: release the money and
report F2 as "not run". If only T3 fails: fund H2 alone, analysed by Wilcoxon on E as registered, and report H3 as
"not run".
