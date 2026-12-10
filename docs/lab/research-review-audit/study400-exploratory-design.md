# 400 USD study: the exploratory design on research-written dev briefs

Date: 2026-12-09 (EST). Author: research lead. Status: design for the owner, through the PM. It registers nothing,
allocates no MG id, spends nothing and edits no sealed file. No run output, RC1 figure or study outcome was read.
out/, the holdout, its backup and MidiGenesis-out were not opened or searched. Nobody handles the holdout prompts.

**Owner decision**, relayed verbatim by the PM on 2026-12-09: "Exploratory, dev briefs". The withheld-brief design
is dropped. Option (a) (generated briefs) is not chosen. The seed answer "drand, Bitcoin fallback (Rec.)" and the
holdout answer "Skip and state why (Rec.)" are moot: there is no random value to read and no holdout check to run.

Sources (research/paper):
- [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) rev 2026-12-09f ("REV-14");
- [study400-funding-triggers.md](study400-funding-triggers.md), sealed at aa9786350 ("SEALED"), and amendments
  [001](study400-funding-triggers-amendment-001.md) (35c4038c3), [002](study400-funding-triggers-amendment-002.md)
  (cee7b2dd0), [003](study400-funding-triggers-amendment-003.md) (d85fcbb1f) and
  [004](study400-funding-triggers-amendment-004.md) (1bda1bbfc);
- [study400-brief-source-options.md](study400-brief-source-options.md) rev d (9f33bd536) sections 5A and 12
  ("OPT"), with its red teams [redteam](study400-brief-source-options-redteam.md) and
  [redteam2](study400-brief-source-options-redteam2.md) (B1 and M1 on the money routes, M9 on the P07 engine);
- [h2-h3-power-check.md](h2-h3-power-check.md) ("POWER"); [../paper/candidate-studies.md](../paper/candidate-studies.md)
  ("CAND"); [study400-readiness.md](study400-readiness.md) ("READY");
  [round8-amendments-study400.md](round8-amendments-study400.md); [r14-audit-rules.md](r14-audit-rules.md);
  [r14-brief-authoring.md](r14-brief-authoring.md) ("KIT"); [design-gap-routes.md](design-gap-routes.md).

This file is the full design that OPT section 5A.8 points to. Where it differs from OPT section 5A, it says so and
gives the reason (section 13).

## 0. Summary

- The study is a **pre-specified exploratory comparison**. Nothing in it is confirmatory: not F2 (S, W, S-nolock), not
  F1 (B, C, D). It reports paired differences with 95% intervals. p values are descriptive. There is no Holm family
  and no alpha.
- **Research writes every brief.** About 175-195 main-list briefs, with the kit, frozen by sha256 before A5 if
  possible and in any case before the paid pilot.
- **The pilot stays.** The 28 USD cap, the option (f) pilot, the T3 retest and the D step guard stay.
- **Money.** The sealed rule gives Release (T5 has no certificate). Paid spend beyond the pilot needs the owner's own
  choice. Recommended: the owner names it at the decision moment, in the decision record (route (ii)). The arithmetic
  is fixed now (T1e, floor 60), so the owner accepts a computed block, names a smaller figure, or names none.
- **One amendment before A5 (005).** It records the Release and changes the two pilot stops from the sealed T1
  (floor 100) to T1e (floor 60). Without it, at planning prices the pilot stops after step 1 and the block could
  only ever be S and W. 005 funds no block. It is not the money route.
- **Engineering shrinks.** No generator, no `beacon-verify`, no custodian tooling. MG-1110 narrows. MG-1044, MG-1078,
  MG-1079 and MG-1109 stay as handed off.
- **Owner time:** about 15 minutes now (two questions, section 11), about 15 minutes at the decision moment, plus
  about 1-2 h if the owner rates the listening items.

## 1. Hypotheses as pre-specified exploratory estimates

### 1.1 What is estimated

| Id | Contrast | Endpoint | Estimate |
|---|---|---|---|
| H2 | W - S, per brief | E (REV-14 section 4.2) | paired difference |
| H3 | S-nolock - S, per brief | E | paired difference |
| F1 | C vs B, per brief | the endpoint chosen after A5 | paired difference in proportions |
| F1-D | D vs C, per brief (only if D runs) | same endpoint | paired difference in proportions |
| H1 | W - S | preservation P | paired difference (secondary) |

The other REV-14 section 4.3 measures (acceptable-as-is rate, full preservation rate, cost per acceptable export,
wrong refusal, lock cost, D vs S) are reported the same way, as estimates with intervals.

### 1.2 Methods (named now, before any data)

For H2 and H3, three numbers per contrast, all on the same n paired briefs:
1. **Mean paired difference in E**, with a 95% BCa bootstrap interval (10,000 resamples of briefs, index-based, as
   REV-14 section 5 and oracle rule R6). This is the headline E estimate.
2. **Paired difference in the acceptable-export share** (E = 0), with Newcombe's hybrid score interval for paired
   proportions (Newcombe 1998, method 10, no continuity correction). This is the companion estimate.
3. **Hodges-Lehmann shift** (median of the Walsh averages of all n differences, zeros kept) with the
   Wilcoxon-inverted 95% interval, as REV-14 section 5 names it. It is reported, not headlined. Reason: E has many
   zero differences, and under the POWER assumptions this interval is exactly [0, 0] in most samples at low and
   central discordance (section 1.4). That says only that most briefs tie.

For F1 and F1-D: the paired difference in proportions with Newcombe's hybrid score interval.

**p values.** Exact Wilcoxon signed-rank for H2, H3 and H1 (zeros dropped, Pratt as a sensitivity); exact McNemar for
F1 and the rate measures. They are reported unadjusted, beside the interval, as descriptive numbers. No threshold
is applied.

**Words.** The report never says "confirmed", "significant", "rejected", "accepted" or "shows that S is better". It
says "the estimate is ... with a 95% interval from ... to ...". A null-centred interval is reported as "compatible
with no difference and with differences up to ...", never as equivalence. A result in S-nolock's or W's favour is
reported as found.

**Analysis sets.** All included briefs with every funded arm complete (cap stops are "not run", REV-14 section 7).
The no-output rule, the sensitivity views (per-protocol, worst case for S, "refused S keeps the base") and the
per-scope-kind tables stay as in REV-14. A later confirmatory study sets its own family and alpha. These estimates
may inform its size. They are never pooled with it.

### 1.3 Expected precision at the planned n (not power)

Assumptions: the POWER model exactly (N_base 200-800, N_scope 8-64, the "same" failure mix, low / central / high
discordance d and gap per contrast). Ties split evenly between both-acceptable and both-failing pairs (this moves the
Newcombe width very little). These are assumed values, not data. The true values are unknown. Research simulation,
standard-library Python run with `python -I`, in the session scratchpad, not committed: `width.py` (sha256
dfbe851e2aa25dd0584e4ade11dbd9bb02a52f700213fc05e756171c8d0b964e, 400 replicates per cell) and `f1.py` (sha256
dc37a60f0b9afe898d8f6c784494d46a4edf735300185dc9ebd68cbcd31d896a, 3,000 replicates per cell). Figures are median
full widths (upper minus lower).

**Acceptable-export share difference, Newcombe hybrid score, full width:**

| Contrast, case | n = 60 | n = 100 | n = 120 | n = 150 |
|---|---|---|---|---|
| H2 low (d 0.10, gap 0.08) | 0.15 | 0.12 | 0.11 | 0.10 |
| H2 central (d 0.30, gap 0.10) | 0.26 | 0.21 | 0.19 | 0.17 |
| H2 high (d 0.50, gap 0.25) | 0.32 | 0.25 | 0.23 | 0.21 |
| H3 low (d 0.05, gap 0.02) | 0.11 | 0.09 | 0.08 | 0.07 |
| H3 central (d 0.25, gap 0.08) | 0.24 | 0.19 | 0.17 | 0.16 |
| H3 high (d 0.40, gap 0.20) | 0.29 | 0.23 | 0.21 | 0.19 |

In words: at n = 100 under central assumptions, the interval for the difference in acceptable-export share is about
plus or minus 0.10 around the estimate.

**Mean paired difference in E, full width in note edits** (normal-approximation stand-in for the BCa width; the BCa
interval will differ somewhat, and both are dominated by E_max cells):

| Contrast, case | n = 60 | n = 100 | n = 120 | n = 150 |
|---|---|---|---|---|
| H2 low | 38 | 29 | 27 | 25 |
| H2 central | 68 | 53 | 48 | 44 |
| H2 high | 87 | 68 | 62 | 55 |
| H3 low (few discordant briefs; unstable) | 6 | 18 | 18 | 17 |
| H3 central | 59 | 48 | 45 | 40 |
| H3 high | 79 | 63 | 56 | 50 |

**Hodges-Lehmann interval:** exactly [0, 0] in 62-100% of samples for every low and central cell; at the high cases
its width is about 7-15 note edits.

**F1 (0 USD, all included briefs).** B vs C, full width: low 0.05 / 0.04, central 0.09 / 0.07, high 0.14 / 0.11 at
n = 100 / 173. D vs C at the block's n: low 0.12-0.15, central 0.17-0.26, high 0.20-0.30 for n = 150 down to 60.

The power figures stay as context only, under the same assumptions, true values unknown (POWER, single test at
two-sided 0.025, n = 100 to 150): H2 about 0.25-0.39 central, 0.55-0.78 low, 0.83-0.96 high, about 0.04-0.05 if S is
refusal-heavy; H3 about 0.20-0.29 central, 0.02-0.07 low, 0.73-0.90 high. The design no longer uses them. They show
why a precise statement about the size of a difference matters more here than a test.

## 2. Briefs

### 2.1 Who writes them

- **Research writes every brief**: the nine A5 briefs, the 10 paid-pilot briefs and the main list. Research here is
  the project's research session, an AI agent session (Claude Code) that also wrote the request templates T_S, T_W
  and the S-nolock clause, and the kit. No volunteer, custodian or outside author writes or holds a brief.
- The model under test is also a Claude model (REV-14 section 3, newest Opus). Briefs written by one model family and
  answered by the same family may share wording habits. The direction of any effect on S, W or S-nolock is unknown.
  The paper states this.

### 2.2 How

- The kit (KIT): canonical JSON, the closed list of 16 genre labels, 3-6 tracks, 2-4 checks from the closed
  scope-check list (REV-14 section 4.2, no chord check), one scope kind per brief (track, section or region, no
  chord-only kind, O11). W is sent as one request, as for S (O02); the brief does not change for W.
- **No THEME in main-list briefs (research ruling, reversible until the freeze).** Every pitched track uses an
  engine source. So no brief carries a melody written by research, and the corpus fingerprint check has nothing to
  compare (section 8). The cost: melodies come from the engines at the brief seed, so the study does not cover
  user-written themes. If research uses a THEME in any brief, the M2 measures and the corpus check run on that brief.
- **Scope kinds.** Equal thirds with the O11 adjustable rule: if A5 picks the continuity measure as F1's endpoint, the
  block uses 2/5 section, 2/5 region and 1/5 track. The list is frozen before A5 is read, so it must serve both splits.
  Research writes at least 60 section, 60 region and 55 track briefs that pass inclusion at the freeze (175 in all).
  The split is applied mechanically to the frozen list. Only the name of the endpoint A5 picks is read, never which
  arm did better.
- **Size.** At least 173 briefs pass inclusion at the freeze (150 x 1.15), so about 175-195 are written (OPT 5A.1
  item 7). Research time is about 15-65 agent hours, untested (OPT 5A.2).

### 2.3 Checks before the freeze

1. **Inclusion rules 1-4** (REV-14 section 6), offline, at each brief's seed, on the current engine: the base song
   compiles and round-trips; at least 16 locked notes; at least 8 scope notes; every check is evaluable and at least
   one fails on the base.
2. **MG-1110 against the tuning sources** (r14-audit-rules.md measures and thresholds; section 8 below): RC1 tuning
   prompts, the RC1 paper and experiment briefs, the product's prompt kit and examples, and the T_S, T_W and S-nolock
   template text. Also brief against brief across the main list, and the main list against the A5 and pilot briefs.
   A hard flag is closed only by REVISE or REPLACE; a review flag may also be kept with a K-reason code
   (r14-audit-rules.md section 6.1). Inclusion rule 5 reads these flags only. The RC1 holdout prompts are not a
   source: nobody handles them. The paper states that gap.
3. A brief that fails is revised or replaced before the freeze. After the freeze, nothing is replaced.

### 2.4 The freeze

- One research commit holds: the sha256 of the canonical main list, the list order rule (below), the sha256 of the
  T_S, T_W and S-nolock template text, the MG-1110 report (counts per code, tier and disposition; rules sha256; tool
  version) and the inclusion log.
- **When.** Before A5 starts, so no A5 record can shape the list (OPT 5A.1 item 4). If the list is not ready, it is
  frozen before research reads any A5 output (READY R06), and in any case before the paid pilot's first send. The
  paper then states the date and what research had seen.
- **Custody.** The list text goes to MG-doc and to one more copy outside any repository worktree, the same day. It is
  committed in full to research/paper after P07, so engineering cannot fit Round 8 work to it.
- **Separate sets.** The nine A5 briefs, the 10 paid-pilot briefs and the main list are three disjoint sets. MG-1110's
  exact-duplicate test across them must report 0.

### 2.5 Order and the n prefix

- **Order seed** = sha256("mg.study400.order/1" || main-list sha256). It drives the within-brief arm order, the
  replicate subset and the list order. No public random value is used.
- **List order.** Within each scope kind, briefs are sorted by sha256(order seed || brief sha256). The block takes,
  for the split in force, the first included briefs of each kind in that order, interleaved kind by kind. So research
  does not place briefs by hand.
- **Limit (redteam2 m6).** Research writes the list and can compute the seed before freezing, so it could reword
  briefs to steer the order or which briefs fall inside n. This is not closed. The paper states it.

### 2.6 Inclusion re-checked on the P07 engine (redteam2 M9)

- Round 8 changes the engine. So inclusion rules 1-4 are re-run at each brief's seed on the qualified release (P07),
  offline, 0 USD, before the first main-block call. The base songs, N_base, N_scope and lock sets used in scoring are
  the P07 ones.
- A brief that now fails is dropped in list order and logged. It is never replaced (a replacement written after P07
  would be picked with the P07 output in view).
- **Brief cap.** n is capped at the largest multiple of 10 that the included count of each scope kind supports under
  the split in force. Below 60, the paid block is not run. F1 runs on every brief included on P07.

## 3. Arms, priority and order

### 3.1 Arms

| Arm | Family | Paid | Runs when |
|---|---|---|---|
| S, W | F2 (H2) | yes | the block runs at all |
| S-nolock | F2 (H3) | yes | T3 and T4 are met (sealed definitions); never dropped by cost |
| D | F1 secondary | yes | T6 is met, D's pilot failure share is at most 0.20, at least 10 charged D pilot cells, and the priority rule below |
| B, C | F1 | no | always |
| R0, E0, Q-S, Q-W | controls, strata | no | as REV-14 |

Why T3 and T4 still gate S-nolock: without lock refusals in S (T4), S and S-nolock send the same bytes and differ only
by sampling, so H3 would measure noise; T3 shows how large that noise is. This keeps OPT Draft 2's arm rule.

### 3.2 Priority when money is short

1. **S and W** come first. If T1e cannot fund them with S-nolock (when S-nolock is due), no block runs.
2. **S-nolock** is second. It is never dropped by cost (as sealed): if S, W and S-nolock give n below 60, the
   outcome is no block, not a narrower arm set.
3. **D** is last. D now has no F2 floor of its own: the sealed rule kept D only if F2 with D still reached n 100.
   Here D is added only if **n with D equals n without D, or is at least 100**. So D never pushes the main arms below
   100, and when they are already below 100 it does not cut them at all. D runs only when the S and W block runs (OPT reading of SEALED:178).

This D rule is narrower than OPT Draft 2's T1e-D (n with D at least 60). Section 13 gives the reason.

### 3.3 Order

Within each brief, all funded arms are interleaved in an order drawn from the order seed (MG-1043 bench mode). Briefs
run in blocks of 10 in list order. The replicate subset (30 briefs, second S and W sample) is drawn from the same
seed.

## 4. The pilots

### 4.1 A5 (free)

Unchanged: nine research-written dev briefs, native B and C, 0 USD. It sets F1's endpoint and T6. Only the
discordance share is read for T6, never its direction.

### 4.2 The paid pilot: what is kept and what lapses

| Item | Source | Status under this design |
|---|---|---|
| 28 USD cap for the pilot and the retest, dev briefs, after X06 and O17 | amendment 001 | **kept** |
| Option (f): 10 pilot briefs x S, W, S-nolock, D; S, W, S-nolock interleaved, then 8 retest cells, then D last | amendment 002 | **kept** |
| Planning prices 0.60 (S, W, S-nolock, retest) and 0.40 (D) | amendment 002 | **kept** |
| T3 retest on the first 8 pilot briefs, scored blind by the engineering lead (two numbers only) | SEALED T3, amendment 002 | **kept**: T3 still gates S-nolock |
| Cost stop after step 1 | amendment 002 | **kept in form, re-based**: reads T1e, not T1 (amendment 005 item 4) |
| D step guard, bound u, 28.00 USD fallback, no `real_validation fullsong --dry-run` | amendments 003, 004 | **kept in form, re-based**: reads T1e (005 item 4) |
| At least 10 charged D cells; T6 not changed by the guard | amendment 004 items 1-2 | **kept** |
| T1-T4 and T6 computed and recorded as sealed | SEALED section 4 | **kept**, plus T1e beside T1 |
| T5 | SEALED section 4 | **lapses**: no certificate; T5 is unknown, so the sealed table gives Release |
| "Only then is the withheld set opened" | SEALED section 2 step 7 | **lapses**: there is no withheld set |
| Sealed "Analysis under H2 alone", alpha 0.025 | SEALED section 5 | **lapses in effect**: it governs a confirmatory F2, which will not exist |

**Why the stops are re-based.** At planning prices (every S, W and S-nolock pilot cell charged 0.60 USD, so m = 0.60)
the sealed T1 fails, so amendment 002's cost stop ends the pilot after step 1: no retest and no D cells. T3 is then
unknown (no S-nolock) and D has no cells. A block chosen later could only be S and W. Under T1e the same prices give
n = 70 with S, W and S-nolock (section 5.3), so the retest and the D step should run. The change spends at most what
the 28 USD cap already allows.

## 5. Budget within 400 USD

### 5.1 Cell-cost basis (REV-14 section 13)

- S, W and S-nolock: planning price 0.60 USD per cell. A cell is one request plus at most one repair; each carries the
  base plan and returns a full revised plan. D: 0.40 USD (0.60 as a sensitivity). B, C, R0, E0, Q: 0 USD.
- Priced cost per arm: c_a = 1.5 x the largest charged USD among that arm's pilot cells.
- In-flight reservation per cell: r_a = the largest reserved USD in the pilot (planning 0.78, the RC1 dry-run ratio).
- Only W has an RC1 analogue, and an imperfect one. The pilot measures the real cost.

### 5.2 T1e (fixed now)

T1e is the sealed T1 formula with the floor lowered from 100 to 60 (OPT 5A.5 Draft 2):
- B = c_S + c_W (+ c_Snl if S-nolock is due) (+ c_D if D is added); R = 30 x (c_S + c_W); K = 10 x the sum of r_a over
  the funded arms; P = the pilot's actual spend.
- Room = 390 - 80 - P - R - K.
- n = the largest multiple of 10 in [60, 150] with n x B <= Room, then capped by section 2.6.
- Met if such an n exists. The 60 floor is a widening against SEALED:81; it is admissible only through the owner's
  route (ii) choice (section 7) or a route (i) amendment.

### 5.3 Split: pilot, main, reserve

Planning view at a common price factor f (m = 0.4f for S, W, S-nolock; d = 0.267f for D; r = max(0.78, m)). Research
arithmetic with exact fractions on hypothetical values, research scratchpad `t1e.py`; it reproduces REV-14's sealed
row at f = 1.0 (n = 100 with D). "Ceiling" = P + n x B + R + 80, the most the block can commit.

| f | Largest charge m | Pilot P | n, three arms | Sealed T1 | D added? | n if S-nolock is not due (S, W) | Ceiling |
|---|---|---|---|---|---|---|---|
| 0.50 | 0.20 | 8.93 | 150 | 150 | yes, n 150 | 150 | 271.93 |
| 0.75 | 0.30 | 13.40 | 150 | 150 | yes, n 140 | 150 | 351.40 |
| 1.00 | 0.40 | 17.87 | 120 | 120 | yes, n 100 | 150 | 353.87 |
| 1.10 | 0.44 | 19.65 | 110 | 110 | no (n 90 with D) | 150 | 357.05 |
| 1.25 | 0.50 | 22.33 | 90 | Release | no (n 70) | 150 | 349.83 |
| 1.50 | 0.60 | 26.80 | 70 | Release | no (n 60) | 110 | 349.80 |
| 1.75 and above | 0.70+ | over 28 | 60 or none | Release | no | 90 or less | the pilot cap cuts D cells first |

Lines of the budget (at f = 1.0, the planning case):

| Line | USD |
|---|---|
| Paid pilot and retest (cap 28; planned 26.80 at planning prices) | 17.87 actual at m = 0.40 |
| Main block: 100 briefs x (S, W, S-nolock, D) at priced cost | 220.00 |
| Replicates: 30 briefs, second S and W sample | 36.00 |
| Reserve: one retry of a definite transport failure, or a price overrun; never raises n | 80.00 |
| **Ceiling** | **353.87** |
| In-flight term K (held while a block runs; not spend) | 31.20 |
| Run cap / key-ring cap | 390 / 400 |

The reserve and any unused room stay unspent. Nothing is moved to another use.

### 5.4 Guards and the hard cap

- **Per request, before every send.** The route computes the request's worst case (input tokens at the input price
  plus the maximum output tokens at the output price, for the pinned model) and reserves it under the cross-process
  spend lock. The send is refused if spent + reserved + worst case is above 390, or above the open share.
- **Per cell.** A cell starts only if the open room covers the worst case of both its calls (first request and one
  repair). The repair is never refused for money mid-cell.
- **Per block.** A block of 10 briefs starts only if spent + reserved + the block's dry-run worst case is at most 390.
  Otherwise the rest is "not run (cap)". Replicates run in blocks of 10.
- **Hard caps.** `--cap 390` on the study ring; the MG-1079 study profile caps every key and process at 400, with no
  opening balance outside it; dedicated study keys whose provider console limits sum to at most 400 USD (owner
  attestation, MG-1079 item 6).

## 6. Stop rules

- **Cost.** Any guard refusal ends that cell as "not run (cap)", not as an outcome. At the cap, the remaining briefs
  are "not run (cap)". If fewer than 60 briefs are complete in every funded arm, the estimates are reported with
  that n and the shortfall is stated first.
- **Refusal share.** There is no stop on the lock-refusal share. Lock refusals are part of E and P; stopping on them
  would be a look at the outcome. They are reported (REV-14 section 4.3). A request-guard (cost) refusal share above
  0.20 in a block of 10 pauses the run: the price table or the worst-case bound is wrong. It resumes only after a
  dated deviation entry.
- **Provider errors.** A definite transport failure with no response and no charge is retried once, as a new logged
  attempt, from the reserve. An uncertain request is never resent; it is scored as its end state. If more than half
  of the cells of any arm in a block end `provider_error`, `uncertain` or `invalid_export`, the run pauses until a
  dated deviation entry. A changed or unknown served model id is refused, never substituted, and pauses the run. No
  switch of provider or model, ever.
- **Time.** The study profile's end date (set at P08; proposed 21 days after the decision record) stops all sends.
  Briefs not run by then are "not run (time)".
- **Safety.** A privacy or key-safety incident stops the run. It resumes only after a dated deviation entry.
- No interim look at P or E. The per-block checks read status codes and cost fields only.

## 7. The sealed triggers and the money

### 7.1 T1-T6 in one line each

| Trigger | Status |
|---|---|
| T1 (cost, floor 100) | **Kept as a recorded value**; the block uses **T1e** (floor 60) instead |
| T2 (technical validity) | **Kept**; the block needs it |
| T3 (within-arm noise) | **Kept**; gates S-nolock |
| T4 (lock refusals present) | **Kept**; gates S-nolock |
| T5 (custodian certificate, ids) | **Replaced in part.** Input (a) never exists, so the sealed T5 is unknown and the sealed table gives Release. Its input (b) is kept as a block condition: MG-1078, MG-1079 and MG-1109 recorded pass on the qualified release. Its brief cap is replaced by section 2.6 |
| T6 (A5 discordance, for D) | **Kept**; gates D |

So the triggers are not retired. The sealed decision table still runs and gives Release. The exploratory block is a
separate owner choice on fixed arithmetic.

### 7.2 Two lawful money routes, and only two (OPT 5A.5; redteam2 B1)

1. **Route (i):** a widening amendment sealed before A5 that sets the block and its figure as standing text.
2. **Route (ii), recommended:** the owner's section 7 "other choice", written in the one decision record after
   T1-T6 (and T1e) are recorded. It quotes SEALED:208 ("The owner may not fund more arms or a larger n than the table
   gives."), says it funds more than the table gives, lists the departures, and is a dated deviation.

No spending decision may be given between A5 start and the decision moment. Under route (ii) the owner sees T1-T4
before choosing. That is acceptable only because every result is exploratory, and the paper says so. Route (ii)
also means the pilot may be spent for nothing, if the owner then names no figure.

### 7.3 Why amendment 005 is still sealed before A5

005 is not the money route. It sets no figure and funds no block. It is needed for one thing only: the pilot's cost
stop and D guard must read T1e, or at planning prices the pilot stops before the retest and D (section 4.2). A change
to the pilot stops after A5 has started would widen against SEALED section 9 and amendment 004 item 4, so it must be
sealed before A5. Its items 1-3 are OPT's 005-e record note, unchanged in substance. If 005 is not sealed before A5,
the design still works by route (ii), but the block can then only be S and W whenever the sealed T1 fails at the cost
stop.

If the owner prefers to fix the figure before any pilot record exists, the decision-record text of section 7.5 goes
into 005 as standing text, and 005 then is route (i).

### 7.4 Draft: amendment 005 ("exploratory redesign")

File to create on the owner's approval: `study400-funding-triggers-amendment-005.md`, committed before A5 starts.

> # Amendment 005 to the sealed funding-trigger rule (study400-funding-triggers.md): exploratory redesign
>
> Date: [date] (EST). Sealed before A5 and before any study call, with no outcome seen. Owner decision, relayed
> verbatim by the PM session on 2026-12-09: "Exploratory, dev briefs". Owner approval of this amendment, relayed
> verbatim by the PM session: "[owner's words]", [time]. This amendment does not edit the sealed rule (aa9786350) or
> amendments 001 (35c4038c3), 002 (cee7b2dd0), 003 (d85fcbb1f) or 004 (1bda1bbfc). Where it differs from them, it
> governs.
>
> 1. **No withheld set.** No withheld brief set will be made, sealed or certified. T5 input (a) will not exist. T5 is
>    therefore unknown, and the decision table gives Release at step 1. F2 and D are "not run" as confirmatory
>    families. The 80 USD reserve is not committed under the sealed rule.
> 2. **Pilot.** The paid pilot runs as amendments 001-004 order, on 10 research-written dev briefs, within 28 USD,
>    after X06 and the owner's budget activation. T1-T4 and T6 are computed and recorded as sealed. T1e (item 3) is
>    recorded beside T1.
> 3. **T1e defined.** T1e is the sealed T1 formula with "the largest multiple of 10 in [60, 150]" and the threshold
>    "n_fit is at least 60" in place of 100. It is a recorded value. It funds nothing by itself.
> 4. **Pilot stops read T1e.** In amendment 002's cost stop ("compute T1 from the step-1 spend plus 4.80 USD; if T1
>    cannot be met, stop with outcome Release"), T1 is replaced by T1e. In amendment 003's guard as corrected by
>    amendment 004 ("If T1 would then fail, the D step is not run"), T1 is replaced by T1e. The bound u, the 28.00 USD
>    fallback, the ban on `real_validation fullsong --dry-run`, the minimum of 10 charged D cells and the rule that T6
>    keeps its A5 value are unchanged.
> 5. **Exploratory label.** Every result of this study is exploratory. The sealed sentence "H2 (W - S on E) is
>    analysed by Wilcoxon on E, as registered, at two-sided alpha 0.025" (section 5) governs a confirmatory F2 that
>    will not exist; no alpha is used.
> 6. **Money.** This amendment commits no USD beyond the 28 USD pilot cap. A paid block beyond the pilot widens funding
>    and is allowed only by the owner's choice in the decision record at the decision moment (section 7), on the
>    arithmetic fixed in study400-exploratory-design.md at [sha256], or by a separate widening amendment sealed before
>    A5. No spending decision is given between A5 start and the decision moment.
> 7. **Departures (this amendment).** Item 4 departs from amendment 002 (the cost stop sentence quoted above) and
>    from amendment 003 lines "If T1 would then fail, the D step is not run" and "compute T1 with P equal to the spend
>    so far plus 10 x u", as corrected by amendment 004. Item 4 widens the pilot only: in the band where T1e is met
>    and the sealed T1 is not, the retest and D cells now run, within the 28 USD cap already approved. It funds no
>    main-block cell. Items 1, 2, 3, 5 and 6 change no threshold, formula, input rule or step of the sealed decision
>    table.
> 8. **Departures of a later block (named now, made only by item 6's routes).** SEALED:28 ("all held money is
>    released"); SEALED:29 ("D never runs under outcome 3"); SEALED:81 (T1's threshold 100); SEALED:161 (D's floor
>    100); SEALED:166-167 (final n capped by T5's brief cap); SEALED:178 ("never funds D without F2"; the S and W block
>    counts as F2); SEALED:208 ("may not fund more arms or a larger n than the table gives").
> 9. **Sealing.** Valid only if committed before A5 starts. The commit SHA and this file's sha256 go into the PM
>    tracker.

### 7.5 The owner's choice at the decision moment (route (ii) text)

Proposed text for the decision record. It follows OPT Draft 2, with one narrowing (the D rule, section 3.2).

> Exploratory block, owner decision of [date], relayed verbatim by the PM: "[owner's words]". This is the owner's
> section 7 choice, in the decision record, after T1-T6 and T1e were recorded. Sealed section 7 says "The owner may
> not fund more arms or a larger n than the table gives." This choice funds more than the table gives (the table
> gives Release). It is a dated deviation. Every result of this block is exploratory.
> - Cap: up to [X] USD beyond the pilot. X is at most 390 minus the pilot's actual spend. Default: X is the ceiling
>   that T1e gives (P + n x B + R + 80, minus P).
> - The block runs only if T1e and T2 are met, MG-1078, MG-1079 and MG-1109 are recorded pass on the qualified
>   release, and at least 60 briefs of the frozen list pass inclusion on the P07 engine.
> - Arms: S and W. S-nolock if T3 and T4 are met. D if T6 is met, D's pilot failure share is at most 0.20, at least
>   10 D pilot cells were charged, and n with D equals n without D or is at least 100.
> - n: T1e's n on the funded arms, capped by section 2.6 of the design. With a smaller X, Room = X - 80 - R - K; if n
>   is then below 60, no block runs.
> - Briefs: the main list at sha256 [hash], committed [commit], in the design's list order.
> - Departures: SEALED:28, 29, 81, 161, 166-167, 178 (the block counts as F2 for D) and 208. This widens funding.
> - The 80 USD reserve is used only for one retry of a definite transport failure or a price overrun. It never
>   raises n.

The owner may also name no figure. Then F2 and D are "not run", F1 runs alone at 0 USD, and the pilot's T1-T4 values
are reported as cost and validity data for a later design.

### 7.6 Deviation rows (text for the lead)

| Date (EST) | Rule changed | Change | Widens or narrows | Approval | A5 started? | Commit |
|---|---|---|---|---|---|---|
| [date] | Sealed rule via amendment 005 | No withheld set (T5 unknown, Release recorded); T1e defined; pilot cost stop and D guard read T1e; exploratory label | Widens the pilot stops only, within the 28 USD cap; funds no block | Owner, verbatim via PM: "Exploratory, dev briefs" (2026-12-09) and "[words]", [time] | No | [SHA] |
| [date of decision record] | Sealed section 7, owner's "other choice" | Exploratory block: arms [ ], n [ ], cap [X] USD | **Widens funding**; departs from SEALED:28, 29, 81, 161, 166-167, 178, 208 | Owner, verbatim via PM: "[words]", [time]; made after T1-T6 and T1e were recorded | Yes | [SHA] |

If the owner instead fixes the figure in 005 (route (i)), the second row is dropped and the first row reads "widens
funding; departs from the same sentences".

## 8. Engineering impact

| Item | Under the withheld design | Now |
|---|---|---|
| Generator id (option (a)) | 16-30 h, never created | **Not created** |
| `mg_evidence beacon-verify`, BLS12-381 library, licence review | part of the generator id | **Not built** |
| Custodian tooling: encrypted archive, keyed HMAC audit log, counts-only reports to research | in MG-1110 and the kit | **Dropped.** Research is author and auditor |
| Commit-reveal for the listening answer key | planned with the key holder | **No tooling.** The key holder commits the key's sha256 before the first rating and reveals it after; a plain hash commit. Dropped if listening is dropped (section 11) |
| MG-1110 overlap-audit tool | custodian tool, counts only, holdout class, corpus fingerprints | **Still needed, narrower.** Against the tuning sources, brief against brief, and against the A5 and pilot sets. Adds a per-brief report (flag code, value, matched source class and item) so research can revise. Drops HMAC keying and the `rc1_holdout` class. The corpus input (M2-corpus) is optional: with no THEME in main-list briefs it has nothing to compare, and R16 (corpus copy) is not needed. Goldens: r14-audit-rules.md section 8, unchanged |
| MG-1109 (scoped paid request builder) | reads the sealed brief manifest | **Unchanged in scope.** The frozen list in canonical form is the brief manifest (design-gap-routes.md section 2.3). Add one pre-send check: the manifest sha256 equals the frozen list hash (about 0-2 h, inside MG-1109). No separate brief-list loader id |
| MG-1044 (typed `refusal_code`, closed status set) | needed for T2 and T4 | **Unchanged.** T2, T4 and the lock-cost counts still read it |
| MG-1079 (budget profile) | needed for the 400 cap | **Unchanged.** The main share opens only by an appended ledger entry quoting the owner's decision-record choice |
| MG-1078 (dry-run, consent, spy) | T5 input | **Unchanged**; a block condition |
| MG-1102 (pair-count mode for T3) | T3 | **Unchanged** |
| Inclusion script | the custodian's script | **Still needed**, run by research before the freeze and again on P07 (section 2.6). Expected inside the kit verify step (MG-1045) and the oracles; engineering confirms at specify. No new id expected |
| Arm-D planner path, continuity oracle (MG-1111) | held until A5 | **Unchanged**: held until A5 |

Readiness tracker changes (not edited here): E17 "no brief sealed" becomes "list not frozen" until MG-1110 passes;
R14 (custodian hand-off) closed as not needed; R15 continues (its section 6 loses the custodian roles); R16 not needed
unless a THEME is used; O03 and O10 moot; O18 decided; new rows for the list freeze, the P07 re-check and amendment
005. The Round 8 hand-off (round8-amendments-study400.md) needs no change beyond the MG-1109 hash check above.

## 9. Order of events

1. Amendment 005 sealed (before A5).
2. Research writes and checks the main list; MG-1110 must pass its goldens first; list frozen (before A5 if ready,
   else before research reads A5).
3. A5 (0 USD). T6 recorded. F1 endpoint named; the O11 split follows.
4. Registration, P06, P07, owner activation of the budget and keys (O17).
5. Inclusion re-run on the P07 engine (0 USD); the included counts are recorded.
6. Paid pilot (up to 28 USD), with the T1e cost stop and D guard. T1-T4, T1e and D's figures recorded.
7. **Decision moment.** The PM puts one record to the owner: the sealed table's outcome (Release), T1-T6, T1e, the
   arms and n the design's arithmetic gives, the ceiling, and the included counts. The owner accepts that block,
   names a smaller figure, or names none (route (ii)).
8. Main block in blocks of 10, under section 5.4 and section 6.
9. Analysis as section 1. Tracks A and B as REV-14 section 15.

## 10. Owner time

- Now: about 15 minutes for the two questions below.
- At the decision moment: about 15 minutes to read one record and give one choice.
- Listening, if kept: about 1-2 h if the owner rates up to 40 items.
- Still open from REV-14 and not new here: O06 (model and effort), O07, O08, O09, O12, O16 and O17.

## 11. Owner questions (two)

**Question 1. When do you decide the money for the paid part, and may we adjust the pilot's stop rule now?**
The study is now exploratory, on test cases research writes. Under the sealed funding rule, with no hidden test set,
the paid part is cancelled unless you choose to fund it. The test pilot (up to 28 USD) runs either way.
- **Decide at the funding decision, and approve the pilot change now (Recommended).** We seal one short note
  (amendment 005) before the free practice run A5. It records that the study is exploratory and lets the paid pilot
  run its repeat sample and arm D whenever a smaller study (60 or more test cases) would fit the money. After the
  pilot you get one record with the cost, the error rates and the size the fixed arithmetic allows, and you then
  accept that size, name a smaller dollar figure, or fund nothing. At planning prices that is about 70-120 test
  cases and up to about 355 USD in all. Cost: you see the pilot's cost and error figures before choosing; the paper
  says so. If you fund nothing, the pilot money is spent for cost data only.
- **Fix the dollar figure now.** The same note, plus your figure, sealed before A5. You never see a pilot record
  before choosing. Cost: the figure cannot react to the pilot's real prices; if the prices are high, less runs.
- **No note now; decide at the funding decision.** Nothing is sealed. Cost: at planning prices the pilot stops early
  under the old rule, so any paid study you choose can only compare scoped and whole-song editing, without the lock
  test or arm D.

**Question 2. Keep the small listening test?**
Up to 40 test cases, where a listener hears the original and two edited versions in random order and says which to
keep. It never changes the measured results. Someone who does not rate must hold the answer key.
- **Keep it; the engineering lead session holds the answer key (Recommended).** You rate if you wish (about 1-2
  hours); volunteers are optional. The key holder records a fingerprint of the key before the first rating.
- **Drop it.** No key holder and no listening time. Cost: the study has no human listening at all, which departs
  from your earlier decision on human evaluation; the paper says so.

## 12. Paper wording

### 12.1 Manuscript (docs/lab/paper/manuscript.md; not edited here)

**Status paragraph (lines 10-14).** Replace "It asks narrower questions about scoped regeneration under locks and
about declared context (Section 10.3). That study is staged: a paid pilot of up to 28 USD, then outcome-blind funding
triggers decide whether its paid family runs." with:

> It asks narrower questions about scoped regeneration under locks and about declared context (Section 10.3). It is
> planned as a pre-specified exploratory study on test briefs written by the project's research session, not on a
> withheld set, so it will make no confirmatory claim. A paid pilot of up to 28 USD comes first; any further paid
> spending is a separate, dated owner decision on fixed arithmetic.

**Section 10.3, design paragraph.** Replace the text from "The owner approved a staged plan with two families on one
sealed set of fresh briefs." to "F1 keeps its full brief count in every outcome." with:

> The owner approved a staged plan with two families on one set of fresh briefs, then chose to run it as a
> pre-specified exploratory study on development briefs (2026-12-09). There is no withheld set. The project's
> research session, an AI-assisted session that also wrote the request templates, writes every brief and freezes the
> list by its sha256 before the pilots. F1 (CS-11) compares engine-only (no model) basic regeneration (B) with the
> same generator given declared context (C), at 0 USD; its endpoint is chosen after a free nine-brief engine-only
> pilot (A5). F2 (CS-1 with CS-2) is the paid family: scoped regeneration under locks (S) against whole-song
> regeneration (W) and against the same scoped request without locks (S-nolock), on the note edits needed to reach
> an acceptable export (E). Each contrast is reported as a paired difference with a 95% interval; p values are
> descriptive, with no multiplicity family. A paid planner arm D for F1 is held until A5. A paid pilot runs on 10
> development briefs, within 28 USD. The sealed funding rule then releases the paid family, because no withheld set
> exists; a paid block runs only if the owner chooses it in the one decision record, on arithmetic fixed before the
> pilot, at 60 to 150 briefs. Results will hold for this list of research-written briefs only.

**Section 10.3, table.** CS-1 status: "Family F2 (paid), exploratory. E estimated as a paired difference with a 95%
interval; runs only if the owner funds a block at the decision moment". CS-2: "Family F2, exploratory (S vs
S-nolock on E); run only if pilot triggers T3 and T4 hold". CS-11: "Family F1 (0 USD), exploratory, endpoint chosen
after A5; paid arm D held until A5 and added last, by fixed rules".

**Section 10.3, rejected designs.** Replace "any confirmatory design under 60 briefs; ... The paid family is funded
only at n of at least 100." with "any design under 60 briefs; ... The paid block, if funded, runs at 60 to 150
briefs."

**Section 10.3, "What RC1 may inform".** Replace the sentences from "Under the protocol's central assumptions" to
"never equivalence." with:

> The study reports intervals, not tests. Under the protocol's assumptions (not data; the true values are unknown),
> at n = 100 the interval for the difference in the share of acceptable exports would be about plus or minus 0.05 to
> 0.13 wide on each side, depending on how often the arms differ. An interval that includes zero will mean "not
> distinguishable at this n", never equivalence.

### 12.2 Candidate register (CAND; not edited here)

- Section 1, Data: "Fresh briefs, written and frozen by hash by the research session before the pilots; no withheld
  set. RC1 tuning or holdout prompts are never evaluation data."
- Section 9, D1 (c): withdrawn. Add: "Under the exploratory design (owner, 2026-12-09, "Exploratory, dev briefs"),
  D1 (a) and (b) remain as exploratory evidence only. Like SeraEdit's, this study's tasks are author-written
  development tasks, so the fresh-brief gap stays open."
- Section 10: a dated entry quoting "Exploratory, dev briefs" and pointing here.

## 13. Differences from OPT section 5A, with reasons

1. **No Holm family.** OPT 5A.4 keeps REV-14 section 11's tests and Holm structure for comparison. This design drops
   Holm and alpha: with every result exploratory, a family adjustment suggests a claim the study does not make. The
   unadjusted p values are still reported, so a reader can apply any adjustment.
2. **D rule narrowed.** OPT Draft 2 adds D when n with D is at least 60 (T1e-D). That lets D cut the main arms from
   150 to 60. Here D is added only if n with D equals n without D or is at least 100 (section 3.2). This narrows
   Draft 2; it does not contradict 005-e.
3. **Amendment 005 adds item 4.** OPT's 005-e changes nothing. This design's 005 keeps 005-e's three items and adds
   T1e to the pilot stops, which must be sealed before A5 (section 7.3). The money stays route (ii), as OPT
   recommends.
4. **No THEME, so no corpus check.** OPT keeps MG-1110's melody measures as written. This design removes the need by a
   reversible research ruling (section 2.2).
5. **Kind counts.** OPT asks for at least 173 included. This design fixes the kind counts (60 / 60 / 55) so both O11
   splits are served from a list frozen before A5.

## Change log

- 2026-12-09: first version, after the owner's "Exploratory, dev briefs" and the coordinator's alignment note on OPT
  rev d (9f33bd536).
