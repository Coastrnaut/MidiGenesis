# 400 USD study: the exploratory design on research-written dev briefs

Date: 2026-12-09 (EST), rev c. Author: research lead. Status: design for the owner, through the PM. It registers
nothing, allocates no MG id, spends nothing and edits no sealed file. No run output, RC1 figure or study outcome was
read. out/, the holdout, its backup and MidiGenesis-out were not opened or searched. Nobody handles the holdout prompts.

Rev b answers the red team [study400-exploratory-design-redteam.md](study400-exploratory-design-redteam.md) (1
blocker, 9 majors, 14 minors). The disposition table is section 14. "Rev a" means this file at 2a87ec376.

Rev c folds in the new-study proposals adopted as research rulings on 2026-12-09:
[rev10-fidelity-and-oracles.md](rev10-fidelity-and-oracles.md) section 6.5 (NS-10-1, NS-10-4 to NS-10-9),
[rev13-status-2026-12-09.md](rev13-status-2026-12-09.md) section 4.3 (NS-13-1 to NS-13-7) and
[rev15-artifact-manifest.md](rev15-artifact-manifest.md) section N5 (NS-15-1, NS-15-2, NS-15-5). It also fixes four
errors in the section 12.1 paper text found by [rev17-tonight-recheck.md](rev17-tonight-recheck.md) (W1-W5).
Engineering items stay proposals. NS-10-3 (O12), NS-15-3 and NS-15-4 stay open owner or PM rows (section 10).
"Rev b" means this file at 6f54dedb2.

**Owner decision**, relayed verbatim by the PM on 2026-12-09: "Exploratory, dev briefs". The withheld-brief design
is dropped. Option (a) (generated briefs) is not chosen. The seed answer "drand, Bitcoin fallback (Rec.)" and the
holdout answer "Skip and state why (Rec.)" are moot: there is no random value to read and no holdout check to run.

Sources (research/paper). Line numbers are those of the files at 2a87ec376; none of these files changed since.
- [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) rev 2026-12-09f ("REV-14");
- [study400-funding-triggers.md](study400-funding-triggers.md), sealed at aa9786350 ("SEALED"), and amendments
  [001](study400-funding-triggers-amendment-001.md) (35c4038c3), [002](study400-funding-triggers-amendment-002.md)
  (cee7b2dd0, "A002"), [003](study400-funding-triggers-amendment-003.md) (d85fcbb1f, "A003") and
  [004](study400-funding-triggers-amendment-004.md) (1bda1bbfc, "A004");
- [study400-brief-source-options.md](study400-brief-source-options.md) rev d (9f33bd536) sections 5A and 12
  ("OPT"), with its red teams redteam (research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam.md) and
  redteam2 (research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam2.md) (B1 and M1 on the money routes, M9 on the P07 engine);
- h2-h3-power-check.md (research/paper:docs/lab/research-review-audit/h2-h3-power-check.md) ("POWER"); [../paper/candidate-studies.md](../paper/candidate-studies.md)
  ("CAND"); [../paper/manuscript.md](../paper/manuscript.md) ("MS"); [study400-readiness.md](study400-readiness.md)
  ("READY"); [round8-amendments-study400.md](round8-amendments-study400.md) ("R8A");
  [r14-audit-rules.md](r14-audit-rules.md); [r14-brief-authoring.md](r14-brief-authoring.md) ("KIT");
  [design-gap-routes.md](design-gap-routes.md).

This file is the full design that OPT section 5A.8 points to. Where it differs from OPT section 5A or from REV-14, it
says so and gives the reason (section 13).

**Recomputation.** Standard-library Python run with `python -I` in the session scratchpad, not committed:
- `revb_t1e.py` (sha256 85be6d7ceee41d27242511dd4b33eacf52b89ecb0b47929fc7bd882b4287a444): exact fractions; the T1e
  table, the default X, the pilot band of 005 item 4.
- `revb_stats.py` (sha256 75da41d17557ee47324080cbab14621c9485a188782e3be79123e7e3ec11e971): tie split, the
  Hodges-Lehmann [0, 0] share, the chance of the mean-E fallback. It loads the model and helpers of the red team's
  `rt_width.py` (sha256 6abf0711f6b6c96d0dda85911567711a5181e094c7a2c85a9ec8731645368dbf).
- Rev a's `width.py` (sha256 dfbe851e2aa25dd0584e4ade11dbd9bb02a52f700213fc05e756171c8d0b964e) and `f1.py` (sha256
  dc37a60f0b9afe898d8f6c784494d46a4edf735300185dc9ebd68cbcd31d896a), unchanged. The red team reproduced their widths.

## 0. Summary

- The study is a **pre-specified exploratory comparison**. Nothing in it is confirmatory: not F2 (S, W, S-nolock), not
  F1 (B, C, D). It reports paired differences with 95% intervals. p values are descriptive. There is no Holm family
  and no alpha. The headline for H2 and H3 is the difference in the share of acceptable exports (section 1.2).
- **Research writes every brief.** At least 196 main-list briefs pass inclusion at the freeze (69 section, 69 region,
  58 track), written with the kit. The list is frozen by sha256 before A5 if ready, and in any case before research
  reads any A5 output and before the paid pilot's first send.
- **The pilot stays.** The 28 USD cap, the option (f) pilot, the T3 retest and the D step guard stay.
- **Money.** The sealed rule gives Release (T5 has no certificate). Paid spend beyond the pilot needs the owner's own
  choice. Recommended: the owner names it at the decision moment, in the decision record (route (ii)). The arithmetic
  is fixed now (T1e, floor 60, always on three arms; the default figure reproduces T1e), so the owner accepts a
  computed block, names a smaller figure, or names none.
- **One amendment before A5 (005).** It records the Release, defines T1e and changes the two pilot stops from the
  sealed T1 (floor 100) to T1e (floor 60). This matters only if the largest charged pilot cell costs between about
  0.49 and 0.72 USD. Below that the old rule already lets the pilot finish. Above it neither rule does. In that band
  005 adds pilot spend only (about 8.80 USD, within the 28 USD cap), but it makes S-nolock and D eligible for a later
  block. 005 funds no block. It is not the money route.
- **Engineering shrinks.** No generator, no `beacon-verify`, no custodian tooling. MG-1110 narrows in one way and
  grows in another (a per-brief report) and must pass before the list freeze. MG-1109 adds one pre-send hash check and
  its funding-link wording changes. The inclusion script needs an owner. MG-1044, MG-1078 and MG-1079 stay as handed
  off (section 8).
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

For H2 and H3, three numbers per contrast, in this order:
1. **Headline: paired difference in the acceptable-export share** (E = 0), with Newcombe's hybrid score interval
   for paired proportions (Newcombe 1998, method 10: Wilson limits without continuity correction, combined through the continuity-corrected phi; method 8, with plain phi, shown beside it as a sensitivity row; rulings §36). It behaves well at every n in
   section 1.3, and it does not depend on how many E values are zero.
2. **Mean paired difference in E**, with a 95% BCa bootstrap interval (10,000 resamples of briefs, index-based, as
   REV-14 section 5 and oracle rule R6). **Fallback, fixed now:** if fewer than 20 of the paired differences in that
   contrast are non-zero, the BCa interval is not reported. The percentile bootstrap interval from the same 10,000
   resamples is reported instead, labelled "fewer than 20 non-zero differences (k of n); interval unstable", with
   the counts of positive and negative differences. Reason: E is zero for every tie, and a failing cell costs N_scope
   (8-64), 2-32 for lock drift, or E_max = N_base + N_scope (208-864) (REV-14 section 4.2; POWER:21-22). With few
   non-zero differences the bootstrap distribution is lumpy and BCa's jackknife acceleration is driven by one E_max
   value. The mean E mostly measures the share of failing cells times song size, so it is read beside the headline
   share, never alone.
3. **Hodges-Lehmann shift** (median of the Walsh averages of all n differences, zeros kept), with the
   Wilcoxon-inverted 95% interval. Interval ranks come from the normal approximation to the signed-rank
   distribution (n is at least 60). It is reported third. Under the POWER assumptions this interval is exactly
   [0, 0] in most samples at low and central discordance (section 1.3). That says only that most briefs tie.

This order changes REV-14:289-290 ("Main estimate: Hodges-Lehmann shift ... Also the mean difference with a BCa
bootstrap CI"). Section 13 item 6 lists it.

For F1 and F1-D: the paired difference in proportions with Newcombe's hybrid score interval.

**p values.** Exact Wilcoxon signed-rank for H2, H3 and H1 (zeros dropped; Pratt's zero handling as a sensitivity);
exact McNemar for F1 and the rate measures. They are reported unadjusted, beside the interval, as descriptive
numbers. No threshold is applied. The Hodges-Lehmann interval keeps zeros and the Wilcoxon p value drops them, so on
the same data they can point different ways (for example an interval of [0, 0] beside a small p value). When they do,
the report says so in one sentence and gives the Pratt p value next to it.

**Words.** The report never says "confirmed", "significant", "rejected", "accepted" or "shows that S is better". It
says "the estimate is ... with a 95% interval from ... to ...". A null-centred interval is reported as "compatible
with no difference and with differences up to ...", never as equivalence. A result in S-nolock's or W's favour is
reported as found.

**Analysis sets.** Each contrast uses every included brief on which both of its arms are complete: H2 and H1 need S
and W; H3 needs S and S-nolock; F1 needs B and C; F1-D needs C and D. Cap stops are "not run" (REV-14 section 7). So a
brief that lost only its D cell to a cap stop stays in H2 and H3. The set where every funded arm is complete is
reported as a sensitivity view, with its n. The no-output rule, the other sensitivity views (per-protocol, worst case
for S, "refused S keeps the base") and the per-scope-kind tables stay as in REV-14. A later confirmatory study sets
its own family and alpha. These estimates may inform its size. They are never pooled with it.

**Fidelity failures (rev c, NS-10-6; restores rev10 section 3.3).** A fidelity failure stays in every analysis set.
The per-protocol view drops it. A fidelity failure rate above 5% in any arm is named in the summary, with the arm,
the count and the failure codes.

**Blind analysis (rev c, NS-10-7).** Arm labels are coded in the analysis files until the analysis script and its
sha256 are committed. The engineering lead holds the code key (the same holder as the listening key, section 11).
The analysis-script commit is dated before the key is revealed. Applies from the first main-block output.

**Within-arm null (rev c, NS-10-8).** On the 30 replicate briefs (section 3.3), S vs S' and W vs W' are reported
with the headline method (Newcombe share difference), beside H2 and H3. Label: "within-arm noise, same arm sampled
twice". It adds no paid cell (0 USD beyond the replicate block). At n = 30 the interval is wide. It is a scale for
H2 and H3, never a test of them.

**F1 determinism control (rev c, NS-10-9).** B' is B rerun at the same seed, 0 USD. Every B' output must equal B
byte for byte (discordance exactly 0). Any difference is a finding, reported beside F1. The context control C-x
(C given another brief's declared context) is a proposal only (section 8.1 item 5); it is not part of this design
until engineering and research accept it.

### 1.3 Expected precision at the planned n (not power)

Assumptions: the POWER model exactly (N_base 200-800, N_scope 8-64, the "same" failure mix, low / central / high
discordance d and gap per contrast). Ties split evenly between both-acceptable and both-failing pairs. Moving that
split to 10% or 90% both-acceptable widens the Newcombe interval a little: by up to about 0.02 at n = 100 and 0.03
at n = 60 in the low cases, and by 0.01 or less in the central cases (`revb_stats.py`, 1,000 replicates). These are
assumed values, not data. The true values are unknown. Figures are median full widths (upper minus lower).

**Headline: acceptable-export share difference, Newcombe hybrid score, full width** (`width.py`, 400 replicates):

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
interval will differ somewhat, and both are dominated by E_max cells). The last column of each row gives the chance
that the contrast has fewer than 20 non-zero differences, so that the fallback of section 1.2 applies (binomial on
n and d, `revb_stats.py`):

| Contrast, case | n = 60 | n = 100 | n = 120 | n = 150 | Fallback chance at n = 60 / 100 / 120 / 150 |
|---|---|---|---|---|---|
| H2 low | 38 | 29 | 27 | 25 | 1.00 / 1.00 / 0.98 / 0.89 |
| H2 central | 68 | 53 | 48 | 44 | 0.67 / 0.01 / 0.00 / 0.00 |
| H2 high | 87 | 68 | 62 | 55 | 0.00 at every n |
| H3 low | not meaningful | not meaningful | not meaningful | not meaningful | 1.00 at every n (about 3-8 non-zero differences expected) |
| H3 central | 59 | 48 | 45 | 40 | 0.91 / 0.10 / 0.01 / 0.00 |
| H3 high | 79 | 63 | 56 | 50 | 0.12 / 0.00 / 0.00 / 0.00 |

The H2 low widths rest on about 6-15 non-zero differences and are rough.

**Hodges-Lehmann interval:** exactly [0, 0] in about 55-100% of samples for every low and central cell
(normal-approximation interval ranks; lowest is H2 central at n = 60, 0.56; `revb_stats.py`, 400 replicates). At the
high cases its width is about 7-15 note edits.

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
- **Originality attestation (rev c, NS-15-1).** Each brief's KIT A15 field states AI-session authorship, not
  hand authorship (r14-brief-authoring.md A15 and checklist item 1, changed 2026-12-09). No brief claims "without AI
  tools".
- **Same model family.** The model under test is also a Claude model (REV-14 section 3, newest Opus). Briefs written
  by one model family and answered by the same family may share wording habits. The direction of any effect on S, W
  or S-nolock is unknown. The paper states this.
- **What the author knows.** The research session that writes the briefs has read RC1's results (it wrote the RC1
  report) and knows the planned Round 8 changes (it handed findings to engineering). It could, without meaning to,
  write briefs that suit or avoid what RC1 showed or what Round 8 changes. This is a bias source of unknown
  direction. It is not closed. The paper states it. The custody rule of section 2.4 guards only the other direction
  (engineering cannot fit Round 8 work to the list).

### 2.2 How

- The kit (KIT): canonical JSON, the closed list of 16 genre labels, 3-6 tracks, 2-4 checks from the closed
  scope-check list (REV-14 section 4.2, no chord check), one scope kind per brief (track, section or region, no
  chord-only kind, O11). W is sent as one request, as for S (O02); the brief does not change for W.
- **No THEME in main-list briefs (research ruling, reversible until the freeze).** Every pitched track uses an
  engine source. So no brief carries a melody written by research, and the corpus fingerprint check has nothing to
  compare (section 8). The cost: melodies come from the engines at the brief seed, so the study does not cover
  user-written themes. If research uses a THEME in any brief, the M2 measures and the corpus check run on that brief.
- **Scope kinds.** Equal thirds with the O11 adjustable rule: if A5 picks the continuity measure as F1's endpoint, the
  block uses 2/5 section, 2/5 region and 1/5 track. The list is frozen before A5 is read, so it must serve both splits
  with the 1.15 margin (redteam2 M9; OPT 5A.1 item 7) for every kind:

  | Kind | Needed at n = 150, continuity split | Needed at n = 150, thirds | Larger x 1.15, rounded up |
  |---|---|---|---|
  | Section | 60 | 50 | 69 |
  | Region | 60 | 50 | 69 |
  | Track | 30 | 50 | 58 |
  | All | 150 | 150 | **196** |

  Research writes at least 69 section, 69 region and 58 track briefs that pass inclusion at the freeze. The split is
  applied mechanically to the frozen list. Only the name of the endpoint A5 picks is read, never which arm did better.
- **Size.** At least 196 briefs pass inclusion at the freeze. That is more than OPT's 173 (150 x 1.15) because each
  kind keeps its own margin. Research writes about 200-220, since some drafts fail and are dropped rather than
  revised. Research time is about 20-75 agent hours, untested (OPT 5A.2's basis of about 5-20 minutes per brief plus
  inclusion and MG-1110 fixes, scaled from 175-195 briefs).

### 2.3 Checks before the freeze

1. **Inclusion rules 1-4** (REV-14 section 6), offline, at each brief's seed, on the current engine: the base song
   compiles and round-trips; at least 16 locked notes; at least 8 scope notes; every check is evaluable and at least
   one fails on the base.
2. **MG-1110 against the tuning sources** (r14-audit-rules.md measures and thresholds; section 8 below): RC1 tuning
   prompts, the RC1 paper and experiment briefs, the product's prompt kit and examples, and the T_S, T_W and S-nolock
   template text. Also brief against brief across the main list, and the main list against the A5 and pilot briefs.
   A hard flag is closed only by REVISE or REPLACE; a review flag may also be kept with a K-reason code
   (r14-audit-rules.md section 6.1). Inclusion rule 5 reads these flags only.
3. **No holdout check.** The briefs are not checked against the RC1 holdout prompts. Reason: nobody handles those
   prompts until the runs of record allow it, and the owner chose "Skip and state why (Rec.)" for that check. So a
   main-list brief could, by chance, resemble a holdout prompt. The paper states that gap and its reason.
4. A brief that fails is revised or replaced before the freeze. After the freeze, nothing is replaced.

### 2.4 The freeze

- One research commit holds: the sha256 of the canonical main list, the list order rule (below), the sha256 of the
  T_S, T_W and S-nolock template text, the MG-1110 report (counts per code, tier and disposition; rules sha256; tool
  version) and the inclusion log.
- **When.** Before A5 starts, so no A5 record can shape the list (OPT 5A.1 item 4). If the list is not ready by then,
  it is frozen before research reads any A5 output, and in any case before the paid pilot's first send. This is a new
  rule. It changes READY R06's acceptance ("earlier than any fresh brief is opened", READY:92), which assumed a
  withheld set (section 8.2). If the freeze comes after A5 has run, engineering keeps the A5 record and research does
  not read it until the freeze commit exists. The paper gives the freeze date against A5's start and says what
  research had seen.
- **Custody.** The list text goes to MG-doc and to one more copy outside any repository worktree, the same day. It is
  committed in full to research/paper after P07, so engineering cannot fit Round 8 work to it.
- **Separate sets.** The nine A5 briefs, the 10 paid-pilot briefs and the main list are three disjoint sets. MG-1110's
  exact-duplicate test across them must report 0.

### 2.5 Order and the n prefix

- **Order seed** = sha256("mg.study400.order/1" || main-list sha256). It drives the within-brief arm order, the
  replicate subset and the list order. No public random value is used.
- **Seed checker (rev c, NS-10-5).** The MG-1043/MG-1044 seed checker (`seed_mismatch`) derives the expected arm
  order from this order seed. The protocol's "public random beacon value or dice" wording (REV-14 section 8) is
  struck in REV-14 rev g with a dated note. Acceptance: the recorded order equals the order precomputed from the
  frozen list hash; a planted swap fails `seed_mismatch`.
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
- **Per-kind counts for a given n.** Each kind gets the whole part of n times its share. The briefs left over go one
  each to section, then region, then track, in that fixed order. Example under thirds: n = 100 gives 34 section, 33
  region and 33 track; n = 110 gives 37, 37 and 36. The continuity split divides every multiple of 10 exactly.
- **Brief cap.** n is capped at the largest multiple of 10 for which every kind's included count on P07 covers its
  per-kind count. Below 60, the paid block is not run. F1 runs on every brief included on P07.

## 3. Arms, priority and order

### 3.1 Arms

| Arm | Family | Paid | Runs when |
|---|---|---|---|
| S, W | F2 (H2) | yes | the block runs at all |
| S-nolock | F2 (H3) | yes | T3 and T4 are met (sealed definitions); never dropped by cost |
| D | F1 secondary | yes | T6 is met, D's pilot failure share is at most 0.20, at least 10 charged D pilot cells, and the priority rule below |
| B, C | F1 | no | always |
| B' (rev c, NS-10-9) | F1 determinism control | no | always, beside B |
| R0, E0, Q-S, Q-W | controls, strata | no | as REV-14 |

Why T3 and T4 still gate S-nolock: without lock refusals in S (T4), S and S-nolock send the same bytes and differ only
by sampling, so H3 would measure noise; T3 shows how large that noise is. This keeps OPT Draft 2's arm rule.

### 3.2 Priority when money is short

1. **T1e is always the three-arm test.** It is computed on S, W and S-nolock together, even when S-nolock is not due
   (SEALED:82-83; 005 item 3; OPT Draft 2, OPT:485). If it fails, no block runs. There is no S and W fallback test.
2. **n on the funded arms.** When T1e is met, n is the T1e formula applied to the funded arms (SEALED:166, OPT:489).
   If S-nolock is not due (T3 or T4 not met), that n is on S and W, and can be larger than the three-arm n. This is
   the sealed rule's own behaviour, not a widening.
3. **S-nolock** is never dropped by cost (as sealed): T1e already prices it.
4. **D** is last. D has no F2 floor of its own here: the sealed rule kept D only if F2 with D still reached n 100
   (SEALED:161). Here D is added only if **n with D equals n without D, or is at least 100**, both computed on the
   funded arms. So D never pushes the main arms below 100, and when they are already below 100 it does not cut them at
   all. D runs only when the S and W block runs (OPT reading of SEALED:178).
5. **The D step guard in the pilot** uses the three-arm T1e, as amendment 004 item 5 fixed for T1 (A004:20-21).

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
| Pilot budget figures: 0.60 USD charged per S, W, S-nolock and retest cell and 0.40 per D cell, 26.80 USD planned (f = 1.5 in section 5.3; not "planning prices", see section 5.1) | A002:10-11 | **kept** |
| T3 retest on the first 8 pilot briefs, scored blind by the engineering lead (two numbers only) | SEALED T3, amendment 002 | **kept**: T3 still gates S-nolock |
| Cost stop after step 1 | A002:14-16 | **kept in form, re-based**: reads T1e, not T1 (amendment 005 item 4) |
| D step guard, bound u, 28.00 USD fallback, no `real_validation fullsong --dry-run` | A003:12-19, A004:13-15 | **kept in form, re-based**: reads the three-arm T1e (005 item 4) |
| At least 10 charged D cells; T6 not changed by the guard | A004:8-12 | **kept** |
| T1-T4 and T6 computed and recorded as sealed | SEALED section 4 | **kept**, plus T1e beside T1 |
| T5 | SEALED section 4 | **lapses**: no certificate; T5 is unknown, so the sealed table gives Release |
| "Only then is the withheld set opened" | SEALED section 2 step 7 | **lapses**: there is no withheld set |
| Sealed "Analysis under H2 alone", alpha 0.025 | SEALED:169-171 | **lapses in effect**: it governs a confirmatory F2, which will not exist |

**When the re-based stops matter.** They matter only if the largest charged price per S, W or S-nolock pilot cell (m)
is between about 0.49 and 0.72 USD (`revb_t1e.py`):
- The sealed cost stop (step-1 spend plus 4.80 USD) ends the pilot when m is above 0.494. The T1e stop ends it only
  when m is above 0.723. The D guard moves from 0.482 to 0.700 (u = 0.78).
- At planning prices (m = 0.40, section 5.1) the sealed T1 holds at n = 120. The pilot runs to the end under either
  rule, and 005 item 4 changes nothing.
- In the band, the old stops end the pilot after step 1: no retest and no D cells. T3 is then unknown and D has no
  cells, so a later block could only be S and W. Under T1e the retest and the D step run. At m = 0.60 that adds
  8 x 0.60 + 10 x 0.40 = 8.80 USD of pilot spend. Above about m = 0.63 the 28 USD cap cuts D cells first, and with
  fewer than 10 charged D cells D is not added (A004:11-12).
- Above the band, neither rule lets the pilot finish.

## 5. Budget within 400 USD

### 5.1 Cell-cost basis (REV-14 section 13) and "planning prices"

- **Planning prices, defined once.** In this file "planning prices" means f = 1.0 in section 5.3: 0.40 USD charged per
  S, W and S-nolock cell and about 0.27 USD charged per D cell, so priced costs of 0.60 and 0.40 USD (REV-14:532). This
  is the T1 planning case. Amendment 002's 0.60 USD charged per cell is a different figure, the pilot budget figure
  (f = 1.5). Elsewhere this file names the charged price per cell with its value.
- A cell is one request plus at most one repair; each carries the base plan and returns a full revised plan. B, C,
  R0, E0, Q: 0 USD. D at 0.60 USD priced is a sensitivity.
- Priced cost per arm: c_a = 1.5 x the largest charged USD among that arm's pilot cells.
- In-flight reservation per cell: r_a = the largest reserved USD in the pilot (planning 0.78, the RC1 dry-run ratio).
- Only W has an RC1 analogue, and an imperfect one. The pilot measures the real cost.
- **Follow-up for the protocol (not edited here).** REV-14 has the same split: REV-14:532 ("At planning prices (0.60
  priced, so m = 0.40 charged)") against REV-14:608 ("At planning prices exactly (0.60 charged), T1 fails") and the
  pilot lines at REV-14:648. The protocol should take this section's definition at its next revision.

### 5.2 T1e (fixed now)

T1e is the sealed T1 (SEALED:64-85) with one change: it is met if n_fit is at least 60, in place of 100 (SEALED:81).
- It is always computed on S, W and S-nolock together (SEALED:82-83): B = c_S + c_W + c_Snl; R = 30 x (c_S + c_W);
  K = 10 x (r_S + r_W + r_Snl); P = the pilot's actual spend.
- Room = 390 - 80 - P - R - K.
- n_fit = the largest multiple of 10 in [60, 150] with n_fit x B <= Room. Met if n_fit exists.
- Once T1e is met, n is the same formula on the funded arms (with D's c_D and 10 x r_D added if D is added), then
  capped by section 2.6.
- The 60 floor is a widening against SEALED:81. It is admissible only through the owner's route (ii) choice (section
  7) or a route (i) amendment.

### 5.3 Split: pilot, main, reserve

Planning view at a common price factor f: m = 0.4f for S, W and S-nolock; d = (2/3)m for D; r = max(0.78, m); P = 38m
+ 10d, capped at 28. Exact fractions on hypothetical values (`revb_t1e.py`). It reproduces REV-14's sealed row at
f = 1.0 (n = 100 with D). "Ceiling" = P + n x B + R + 80, the most the block can commit. "Default X" = n x B + R + 80,
the route (ii) figure that reproduces T1e (section 7.5).

| f | Largest charge m | Pilot P | T1e n (three arms) | Sealed T1 | D added? | n on funded arms if S-nolock is not due | Ceiling | Default X |
|---|---|---|---|---|---|---|---|---|
| 0.50 | 0.20 | 8.93 | 150 | 150 | yes, n 150 | 150 with D | 271.93 | 263.00 |
| 0.75 | 0.30 | 13.40 | 150 | 150 | yes, n 140 | 150 with D | 351.40 | 338.00 |
| 1.00 | 0.40 | 17.87 | 120 | 120 | yes, n 100 | 140 with D | 353.87 | 336.00 |
| 1.10 | 0.44 | 19.65 | 110 | 110 | no (n 90 with D) | 120 with D | 357.05 | 337.40 |
| 1.25 | 0.50 | 22.33 | 90 | Release | no (n 70) | 100 with D | 349.83 | 327.50 |
| 1.50 | 0.60 | 26.80 | 70 | Release | no (n 60) | 110, no D (n 80 with D) | 349.80 | 323.00 |
| 1.75 | 0.70 | 28.00 (cap) | 60 | Release | no (fewer than 10 D cells) | 90, no D | 360.00 | 332.00 |
| 2.00 | 0.80 | 28.00 (cap) | none | Release | no | **no block** (T1e fails on three arms) | none | none |

The "Sealed T1" column is the recorded T1 value. The sealed table still gives Release in every row, because T5 is
unknown.

**Worked line for the default (blocker B1).** At f = 1.0 with D: P = 17.87, B = 3 x 0.60 + 0.40 = 2.20, R = 30 x 1.20
= 36.00, K = 10 x (3 x 0.78 + 0.78) = 31.20.
- T1e: Room = 390 - 80 - 17.87 - 36.00 - 31.20 = 224.93. 100 x 2.20 = 220.00 fits; 110 x 2.20 = 242.00 does not. So
  n = 100 with D (without D: B = 1.80, K = 23.40, n = 120; D is added because n with D is at least 100).
- Default X = n x B + R + 80 = 220.00 + 36.00 + 80.00 = 336.00.
- Block Room = X - 80 - R = 336.00 - 80.00 - 36.00 = 220.00. 220.00 / 2.20 = 100, so n = 100 with D, as T1e gives.
- Separate condition: P + X + K = 17.87 + 336.00 + 31.20 = 385.07, at most 390. Met.

In general the default X gives Room = n x B exactly, so it returns T1e's n and arm set at every price. And P + X + K
= P + n x B + R + 80 + K is at most 390 exactly when n x B fits T1e's Room, which T1e guarantees.

Lines of the budget (at f = 1.0, planning prices):

| Line | USD |
|---|---|
| Paid pilot and retest (cap 28; pilot budget figure 26.80) | 17.87 actual at m = 0.40 |
| Main block: 100 briefs x (S, W, S-nolock, D) at priced cost | 220.00 |
| Replicates: 30 briefs, second S and W sample (R) | 36.00 |
| Reserve (section 7.5); never raises n | 80.00 |
| **Ceiling** | **353.87** |
| Default X (ceiling minus P) | 336.00 |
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
  are "not run (cap)". If a contrast has fewer than 60 complete pairs, its estimate is reported with that n and the
  shortfall is stated first.
- **Refusal share.** There is no stop on the lock-refusal share. Lock refusals are part of E and P; stopping on them
  would be a look at the outcome. They are reported (REV-14 section 4.3). A request-guard (cost) refusal share above
  0.20 in a block of 10 pauses the run: the price table or the worst-case bound is wrong.
- **Provider and transport failures.** A definite transport failure with no response and no charge is retried once,
  as a new logged attempt, from the reserve (REV-14:324-325). An uncertain request is never resent; it is scored as
  its end state. If more than half of the cells of a block of 10, all arms together, end in a non-outcome failure
  (a definite transport failure, `uncertain`, `provider_error` or a request-guard refusal), the run pauses.
- **Never on an export status.** No stop or pause ever reads `invalid_export`, a lock refusal or any other export
  status or score. Those are outcomes.
- **Resuming.** Every pause ends only by a dated deviation entry. At resume no template, prompt, arm, route or model
  setting may change; the entry may fix only the transport, the price table or the worst-case bound.
- A changed or unknown served model id is refused, never substituted, and pauses the run. No switch of provider or
  model, ever.
- **Time.** The study profile's end date (set at P08; proposed 21 days after the decision record) stops all sends.
  Briefs not run by then are "not run (time)".
- **Safety.** A privacy or key-safety incident stops the run. It resumes only after a dated deviation entry.
- No interim look at P or E. The per-block checks read transport status codes and cost fields only.

## 7. The sealed triggers and the money

### 7.1 T1-T6 in one line each

| Trigger | Status |
|---|---|
| T1 (cost, floor 100) | **Kept as a recorded value**; the block uses **T1e** (floor 60, three arms) instead |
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
   T1-T6 (and T1e) are recorded. It quotes SEALED:207-208, says it funds more than the table gives, lists the
   departures, and is a dated deviation.

No spending decision may be given between A5 start and the decision moment. Under route (ii) the owner sees T1-T4
before choosing. That is acceptable only because every result is exploratory, and the paper says so. Route (ii)
also means the pilot may be spent for nothing, if the owner then names no figure.

### 7.3 Why amendment 005 is still sealed before A5

005 is not the money route. It sets no figure and funds no block. It is a third kind of amendment: a pre-A5 widening
of the pilot stops. It is needed for one thing: the pilot's cost stop and D guard must read T1e, or in the band of
section 4.2 the pilot stops before the retest and D. A change to the pilot stops after A5 has started would widen
against SEALED:226-227 and A004:18-19, so it must be sealed before A5, with the owner's approval, as amendment 003
was.

Its items 1 and 2 follow OPT's 005-e record note (OPT 5A.5 Draft 1). Items 3 and 4 are new. 005-e's own item 3 ("This
note changes no threshold ... and funds nothing") no longer holds, and 005 states its effect in item 7 instead. If 005
is not sealed before A5, the design still works by route (ii), but the block can then only be S and W whenever the
largest pilot charge falls in the band of section 4.2.

If the owner prefers to fix the figure before any pilot record exists, the decision-record text of section 7.5 goes
into 005 as standing text, and 005 then is route (i).

### 7.4 Draft: amendment 005 ("exploratory redesign")

File to create on the owner's approval: `study400-funding-triggers-amendment-005.md`, committed before A5 starts.

> # Amendment 005 to the sealed funding-trigger rule (study400-funding-triggers.md): exploratory redesign
>
> Date: [date] (EST). Sealed before A5 and before any study call, with no outcome seen. Owner decision, relayed
> verbatim by the PM session on 2026-12-09: "Exploratory, dev briefs". Owner approval of this amendment, relayed
> verbatim by the PM session: "[owner's words]", [time]. This is a widening of the pilot stops made before A5 under
> sealed section 9 (SEALED:224-227), as amendment 003 was. It does not edit the sealed rule (aa9786350) or
> amendments 001 (35c4038c3), 002 (cee7b2dd0), 003 (d85fcbb1f) or 004 (1bda1bbfc). Where it differs from them, it
> governs. Line numbers refer to those files at those commits.
>
> 1. **No withheld set.** No withheld brief set will be made, sealed or certified. T5 input (a) will not exist. T5 is
>    therefore unknown, and the decision table gives Release at step 1 (SEALED:154). F2 and D are "not run" as
>    confirmatory families. The 80 USD reserve is not committed under the sealed rule.
> 2. **Pilot.** The paid pilot runs as amendments 001-004 order, on 10 research-written dev briefs, within 28 USD,
>    after X06 and the owner's budget activation. T1-T4 and T6 are computed and recorded as sealed. T1e (item 3) is
>    recorded beside T1.
> 3. **T1e defined.** T1e is the sealed T1 (SEALED:64-85) with one change: it is met if n_fit is at least 60, in
>    place of "Met if n_fit is at least 100" (SEALED:81). Like T1, it "is always evaluated on S, W and S-nolock
>    together, even when a later step drops S-nolock. It is not recomputed on a smaller arm set" (SEALED:82-83). It is
>    a recorded value. It funds nothing by itself.
> 4. **Pilot stops read T1e.** In amendment 002's cost stop ("compute T1 from the step-1 spend plus 4.80 USD; if T1
>    cannot be met, stop with outcome Release", A002:15-16), T1 is replaced by T1e. In amendment 003's guard ("compute
>    T1 with P equal to the spend so far plus 10 x u", A003:13; "If T1 would then fail, the D step is not run",
>    A003:16), as corrected by amendment 004 items 1-3 (A004:8-15), T1 is replaced by T1e. The guard keeps the
>    three-arm test, as amendment 004 item 5 fixed for T1 ("The guard uses the three-arm T1", A004:20). The bound u,
>    the 28.00 USD fallback, the ban on `real_validation fullsong --dry-run`, the minimum of 10 charged D cells and the
>    rule that T6 keeps its A5 value are unchanged.
> 5. **Exploratory label.** Every result of this study is exploratory. The sealed sentence "H2 (W - S on E) is
>    analysed by Wilcoxon on E, as registered, at two-sided alpha 0.025" (SEALED:169) governs a confirmatory F2 that
>    will not exist; no alpha is used.
> 6. **Money.** This amendment commits no USD beyond the 28 USD pilot cap. A paid block beyond the pilot widens funding
>    and is allowed only by the owner's choice in the decision record at the decision moment (sealed section 7), or by
>    a separate widening amendment sealed before A5. No spending decision is given between A5 start and the decision
>    moment. The block's arithmetic is fixed now, in study400-exploratory-design.md at [sha256] sections 3.2, 5.2 and
>    7.5: X is the owner's cap in USD beyond the pilot; Room = X - 80 - R; P + X + K is at most 390; n is the largest
>    multiple of 10 in [60, 150] with n x B at most Room, on the funded arms; the default X is n x B + R + 80, with n
>    and the arm set as T1e gives them, so the default reproduces T1e exactly.
> 7. **Departures of this amendment, and what item 4 widens.** Item 4 departs from the cost stop of A002:15-16 and
>    the guard of A003:13 and A003:16 (as corrected by A004:8-15). It also departs from amendment 002's statement that
>    "no change widens the funding outcomes" (A002:16-17). Item 4 does widen, in one band only, as amendment 004 item 4
>    said of amendment 003 ("Amendment 003 does widen F2 against amendment 002, in one band only", A004:16). Where the
>    largest charged S, W or S-nolock pilot cell costs between about 0.49 and 0.72 USD, the old stops end the pilot
>    before the retest and the D cells, and item 4 lets them run. That is pilot spend only: about 8.80 USD at 0.60
>    per main cell and 0.40 per D cell, and never beyond the 28 USD cap of amendment 001. But in that band it also
>    gives T3 and D's pilot figures a value, so S-nolock and D become eligible for a later block. Only item 6's routes
>    can fund that block. Item 4 funds no main-block cell by itself. Items 1, 2, 3, 5 and 6 change no threshold,
>    formula, input rule or step of the sealed decision table.
> 8. **Departures of a later block (named now; made only by item 6's routes).** SEALED:28 ("all held money is
>    released"); SEALED:29 ("D never runs under outcome 3"); SEALED:30 ("The arm set and n follow from the triggers by
>    arithmetic. Nobody chooses them by judgment": the owner chooses whether to fund, and may name a smaller X);
>    SEALED:81 ("Met if n_fit is at least 100"); SEALED:161 (D's floor: "n_fit computed with D's cost added is at
>    least 100"); SEALED:166-167 (final n "capped by T5's brief cap"); SEALED:178 ("never funds D without F2"; the S
>    and W block counts as F2); SEALED:207 ("The owner either accepts the outcome the table gives or releases the
>    money"); SEALED:208 ("The owner may not fund more arms or a larger n than the table gives"). Kept, not departed
>    from: SEALED:82-83 (the three-arm rule) applies to T1e unchanged, and SEALED:166's "the T1 formula applied to the
>    funded arms" sets the block's n once T1e is met.
> 9. **Sealing.** Valid only if committed before A5 starts (SEALED:224, 228). The commit SHA and this file's sha256
>    go into the PM tracker.

### 7.5 The owner's choice at the decision moment (route (ii) text)

Proposed text for the decision record. It follows OPT Draft 2, with one narrowing (the D rule, section 3.2) and the
arithmetic of section 5.3.

> Exploratory block, owner decision of [date], relayed verbatim by the PM: "[owner's words]". This is the owner's
> section 7 choice, in the decision record, after T1-T6 and T1e were recorded. Sealed section 7 says "The owner either
> accepts the outcome the table gives or releases the money. The owner may not fund more arms or a larger n than the
> table gives." (SEALED:207-208). This choice funds more than the table gives (the table gives Release). It is a
> dated deviation. Every result of this block is exploratory.
> - Cap: up to [X] USD beyond the pilot. X is the spend cap of the block, replicates and reserve. P + X + K must be at
>   most 390, where K is the in-flight term of the funded arms. Default: X = n x B + R + 80, with n, B and the arms as
>   T1e gives them on the funded arms; this reproduces T1e. [The record states the default X in USD.]
> - The block runs only if T1e (three arms) and T2 are met, MG-1078, MG-1079 and MG-1109 are recorded pass on the
>   qualified release, and at least 60 briefs of the frozen list pass inclusion on the P07 engine.
> - Arms: S and W. S-nolock if T3 and T4 are met. D if T6 is met, D's pilot failure share is at most 0.20, at least
>   10 D pilot cells were charged, and n with D equals n without D or is at least 100.
> - n: Room = X - 80 - R. n is the largest multiple of 10 in [60, 150] with n x B at most Room, on the funded arms,
>   then capped by section 2.6 of the design. With a smaller X, the D rule is applied again at that X; if n is then
>   below 60, no block runs.
> - Briefs: the main list at sha256 [hash], committed [commit], in the design's list order.
> - Departures: SEALED:28, 29, 30, 81, 161, 166-167, 178 (the block counts as F2 for D), 207 and 208. This widens
>   funding.
> - The 80 USD reserve is used only for one retry of a definite transport failure (REV-14:324-325), and for the cost
>   of cells already in flight when a guard or the cap stops the run, or a price overrun on committed cells. It never
>   raises n and funds no new cell. Replicates are paid from R, not from the reserve.

The owner may also name no figure. Then F2 and D are "not run", F1 runs alone at 0 USD, and the pilot's T1-T4 values
are reported as cost and validity data for a later design.

### 7.6 Deviation rows (text for the lead)

| Date (EST) | Rule changed | Change | Widens or narrows | Approval | A5 started? | Commit |
|---|---|---|---|---|---|---|
| [date] | Sealed rule via amendment 005 | No withheld set (T5 unknown, Release recorded); T1e defined (three arms); pilot cost stop and D guard read T1e; exploratory label | **Widens pilot spend** within the 28 USD cap, in one band (largest pilot charge about 0.49-0.72 USD per cell); there it makes S-nolock and D eligible for a later block; funds no block; departs from A002:15-17, A003:13, A003:16 | Owner, verbatim via PM: "Exploratory, dev briefs" (2026-12-09) and "[words]", [time] | No | [SHA] |
| [date of decision record] | Sealed section 7, owner's "other choice" | Exploratory block: arms [ ], n [ ], cap [X] USD | **Widens funding**; departs from SEALED:28, 29, 30, 81, 161, 166-167, 178, 207, 208 | Owner, verbatim via PM: "[words]", [time]; made after T1-T6 and T1e were recorded | Yes | [SHA] |

If the owner instead fixes the figure in 005 (route (i)), the second row is dropped and the first row reads "widens
funding; departs from the same sentences".

## 8. Engineering impact

| Item | Under the withheld design | Now |
|---|---|---|
| Generator id (option (a)) | 16-30 h, never created | **Not created** |
| `mg_evidence beacon-verify`, BLS12-381 library, licence review | part of the generator id | **Not built** |
| Custodian tooling: encrypted archive, keyed HMAC audit log, counts-only reports to research | in MG-1110 and the kit | **Dropped.** Research is author and auditor |
| Commit-reveal for the listening answer key | planned with the key holder | **No tooling.** The key holder commits the key's sha256 before the first rating and reveals it after; a plain hash commit. Dropped if listening is dropped (section 11) |
| MG-1110 overlap-audit tool | custodian tool, counts only, holdout class, corpus fingerprints | **Changed (section 8.1).** Against the tuning sources, brief against brief, and against the A5 and pilot sets. Drops HMAC keying and the `rc1_holdout` class. Adds a per-brief report for research. Must pass before the list freeze. The corpus input (M2-corpus) is optional: with no THEME in main-list briefs it has nothing to compare, and R16 (corpus copy) is not needed |
| MG-1109 (scoped paid request builder) | reads the sealed brief manifest | **One added check and one wording change (section 8.1).** The frozen list in canonical form is the brief manifest (design-gap-routes.md section 2.3). No separate brief-list loader id |
| MG-1044 (typed `refusal_code`, closed status set) | needed for T2 and T4 | **Unchanged.** T2, T4 and the lock-cost counts still read it |
| MG-1079 (budget profile) | needed for the 400 cap | **Unchanged.** The main share opens only by an appended ledger entry quoting the owner's decision-record choice |
| MG-1078 (dry-run, consent, spy) | T5 input | **Unchanged**; a block condition |
| MG-1102 (pair-count mode for T3) | T3 | **Unchanged** |
| Inclusion script | the custodian's script | **Still needed, now with an owner to name (section 8.1).** Run by research before the freeze and again on P07 (section 2.6) |
| Arm-D planner path, continuity oracle (MG-1111) | held until A5 | **Unchanged**: held until A5 |

### 8.1 Proposed hand-off changes (to engineering, through the PM; R8A and READY are not edited here)

Rev a said the Round 8 hand-off "needs no change beyond the MG-1109 hash check". That was wrong. The changes are:
1. **MG-1110 (R8A; READY E17, READY:75).**
   - (a) Output. Add a per-brief report for research: flag code, value, matched source class and matched item id, no
     brief text. This adds output. READY E17's acceptance "counts only, never brief text" becomes "counts in the
     freeze commit; a per-brief flag report to research; no brief text in either".
   - (b) Narrowing. Drop HMAC keying and the `rc1_holdout` class. r14-audit-rules.md sections 6.2-6.3 (lines 488-527)
     change with it, under R15.
   - (c) Timing. MG-1110 must pass its goldens before the list freeze, which is before A5 if ready (P03). E17's
     "Needed by" moves from "P05 (before sealing)" two stages earlier. The lead decides at the amendment window
     whether Round 8 can deliver it then.
   - (d) Fallback if MG-1110 is not passed by A5. The list is not frozen. A5 may still run. Engineering keeps the A5
     record, and research does not read any A5 output (so R06 waits) until MG-1110 passes and the list is frozen. The
     paper states that the freeze came after A5 ran. The paid pilot waits for the freeze.
2. **MG-1109 (R8A section 3).**
   - (a) Add one pre-send check: the manifest sha256 equals the frozen list hash (about 0-2 h, inside MG-1109).
   - (b) Funding link. R8A:264-265 (item 7) reads "T5 of the adopted funding note needs MG-1109 recorded pass on the
     qualified release". Under this design T5 is unknown. Proposed wording: "MG-1109 recorded pass on the qualified
     release is a block condition of the owner's exploratory choice (design section 7.5, kept from T5 input (b)),
     with the allocated id named in the decision record."
   - (c) Template check (rev c, NS-10-4, research ruling; engineering proposal). Before each send, the sha256 of the
     T_S, T_W and S-nolock template text used to build the request equals the hash in the list-freeze commit
     (section 2.4). A mismatch refuses the send (`template_mismatch`). About 1 h, inside MG-1109. Acceptance: a
     planted changed template is refused before dispatch; the normal path passes. Needed by: the paid pilot.
3. **Inclusion script (new READY row).** Owner: engineering, inside the kit verify step (MG-1045), if engineering
   confirms at specify; otherwise research, as a research tool. Acceptance: rules 1-4 at each brief's seed, offline,
   with a per-brief log, and the same result on two runs. Needed by: the list freeze (before A5 if ready), and again
   at P07.

Added in rev c (research rulings of 2026-12-09; each engineering part stays a proposal to engineering through the PM;
R8A, the Round 8 plan and its files are not edited):
4. **Stats oracle methods (NS-10-1; MG-1047 or a new id).** Name the methods of section 1.2 for `mg_oracle_stats`
   and the product side in `mg_evidence`: Newcombe hybrid score interval for paired proportions (Newcombe 1998,
   method 10, continuity-corrected phi, with method 8 as a sensitivity row; rulings §36); BCa bootstrap, index-based, with the fixed percentile fallback when fewer
   than 20 paired differences are non-zero; Hodges-Lehmann shift with the Wilcoxon-inverted interval from
   normal-approximation ranks, zeros kept; Wilcoxon with zeros dropped and with Pratt's zero handling. Today
   `mg_oracle_stats` has exact Wilcoxon, rank-biserial r and Holm only, and MG-1047 adds McNemar. Effort about 4 h
   engineering, 2 h research (hand values). Acceptance: hand-computed goldens for each method, including an all-ties
   case, cases with exactly 19 and 20 non-zero differences (the fallback edge) and a Hodges-Lehmann [0, 0] case; both
   sides agree; a planted wrong value is caught. Needed by: P06.
5. **Seed checker (NS-10-5; MG-1043/MG-1044).** The checker uses the order seed of section 2.5. About 1 h.
   Acceptance as in section 2.5. Needed by: the paid pilot.
6. **Context control C-x (NS-10-9 (b); proposal only).** C given the declared context of another brief, deranged by
   the order seed, reported beside C vs B. Needs an S9-5 mechanism row (M7 with `context_sha256` equal to another
   brief's declared hash), an MG-1044 rule and an MG-1103 generator change, with a planted pass and fail record.
   About 2 h research, 2 h engineering. Not adopted until engineering accepts it; until then the paper states that a
   C advantage cannot be tied to the brief's own context.
7. **Reproduction (NS-13-2, NS-13-3).** MG-1097's acceptance (READY C12) names the decision list of
   rev13-status-2026-12-09.md section 4.2 (signs, interval excludes 0, fallback applies, T1-T6, T1e, n and arms), not
   Holm rejections; the second host is the macOS A-ind host unless a second Windows host exists. If MG-1012 (READY
   C11) passes on the qualified release, step W adds a second clean build of the release SHA in another folder, with
   a byte-equal release manifest; if not, the report says "binary identity rests on the stored release folder".
8. **Output paths (NS-15-5).** The operator adopts the path pattern of rev15-artifact-manifest.md section N3
   (`MidiGenesis-out/study400/<stage>/...`), or records a different one once in the protocol, before the first study
   output.

### 8.2 Readiness tracker changes (proposals; READY is not edited here)

- E17: acceptance and stage as in section 8.1 item 1; "no brief sealed" becomes "list not frozen" until MG-1110
  passes.
- R06 (READY:92): acceptance "earlier than any fresh brief is opened" becomes "the A5 note is dated after the list
  freeze commit; research reads no A5 output before that commit" (section 2.4).
- R14 (custodian hand-off) closed as not needed; R15 continues (its section 6 loses the custodian roles); R16 not
  needed unless a THEME is used; O03 and O10 moot; O18 decided.
- New rows: the list freeze, the inclusion script (section 8.1 item 3), the P07 re-check and amendment 005.
- Rev c (applied in READY rev e): rows for section 8.1 items 2 (c) and 4-8; the KIT A15 attestation (NS-15-1); the
  study command list (NS-13-4); open rows for NS-10-3 (O12), NS-15-3 (terms review) and NS-15-4 (consent default,
  O07).

## 9. Order of events

1. Amendment 005 sealed (before A5).
2. Research writes and checks the main list; MG-1110 must pass its goldens first; list frozen (before A5 if ready,
   else before research reads any A5 output; section 8.1 item 1 (d) if MG-1110 is late).
3. A5 (0 USD). T6 recorded. F1 endpoint named; the O11 split follows.
4. Registration, P06, P07, owner activation of the budget and keys (O17).
5. Inclusion re-run on the P07 engine (0 USD); the included counts per kind are recorded.
6. Paid pilot (up to 28 USD), with the T1e cost stop and D guard. T1-T4, T1e and D's figures recorded.
7. **Decision moment.** The PM puts one record to the owner: the sealed table's outcome (Release), T1-T6, T1e, the
   arms and n the design's arithmetic gives, the default X, the ceiling, and the included counts. The owner accepts
   that block, names a smaller figure, or names none (route (ii)).
8. Main block in blocks of 10, under section 5.4 and section 6.
9. Analysis as section 1, blind until the analysis script is committed. Reproduction as REV-14 section 15 (rev g):
   step W (same host, Windows), the Linux step, then A-ind (independent macOS host, same project team), all at
   0 USD, after the main block and before the study report (NS-13-1). Rev b text: "Tracks A and B as REV-14 section
   15."

## 10. Owner time

- Now: about 15 minutes for the two questions below.
- At the decision moment: about 15 minutes to read one record and give one choice.
- Listening, if kept: about 1-2 h if the owner rates up to 40 items.
- Still open from REV-14 and not new here: O06 (model and effort), O07, O08, O09, O12, O16 and O17.
- Open owner or PM rows named by the rev c sources (not decided by research): O12, with research's NS-10-3 proposal
  (the acceptance rule reads the sign of each estimate, whether each 95% interval excludes 0 and whether the mean-E
  fallback applies; oracle values primary, product values beside them); NS-15-3, the Anthropic terms version per
  study key and an LM Studio terms review before the paid pilot (PM with the owner); NS-15-4, whether per-rater coded
  choices may be published (default: aggregates only; owner, with O07); O08 registration venue; C01 strong or weaker
  R2 key case; C15 anonymisation of the owner's handle.

## 11. Owner questions (two)

**Question 1. When do you decide the money for the paid part, and may we change the pilot's early-stop rule now?**
The study is now exploratory, on test cases that research writes. With no hidden test set, the sealed funding rule
cancels the paid part unless you choose to fund it. The paid pilot (up to 28 USD) runs either way.
- **Decide at the funding decision, and approve the pilot change now (Recommended).** We seal one short note
  (amendment 005) before the free first run (A5). It records that the study is exploratory. It also loosens a sealed
  rule: the pilot's early stop asks whether a paid study of at least 60 test cases would fit the money, not 100. So
  the smallest paid study you could fund drops from 100 to 60 test cases. If each pilot test costs between about
  0.49 and 0.72 USD, this lets the pilot also run its repeat sample (8 test cases run twice, to see how much results
  vary by chance) and the arranger version (a paid model plans the edit before the music engine writes it). That
  adds about 9 USD to the pilot, within the 28 USD cap. That money buys nothing if you later fund no paid study.
  After the pilot you get one record with the cost, the error rates and the size the fixed arithmetic allows. You
  then accept that size, name a smaller dollar figure, or fund nothing. If each test costs what we planned (0.40
  USD), that is 100 test cases with the arranger version, at most about 354 USD in all. If each costs 0.60 USD, it is
  about 70 test cases, at most about 350 USD. Both totals include the pilot and an 80 USD reserve that is normally
  not spent. Cost: you see the pilot's cost and error figures before choosing, and the paper says so; the smallest
  paid study is 60 test cases, not 100; about 9 USD of pilot money may buy only cost data.
- **Fix the dollar figure now.** The same note plus your figure, sealed before A5. You choose before any pilot result
  exists. Cost: the figure cannot react to the pilot's real prices; if prices are high, fewer test cases run. The
  60-case floor and the extra pilot spend apply here too.
- **No note now; decide at the funding decision.** Nothing is sealed now. Cost: if each pilot test costs between
  about 0.49 and 0.72 USD, the pilot stops early under the old rule. Then any paid study you choose could only compare
  editing one part of a song with regenerating the whole song. It could not test whether the locks themselves
  matter, and it could not include the arranger version. Below about 0.49 USD per test the old rule lets the pilot
  finish, so nothing is lost. Above about 0.72 USD the pilot stops early under either rule.

**Question 2. Keep the small listening test?**
Up to 40 test cases, where a listener hears the original and two edited versions in random order and says which to
keep. It never changes the measured results. Someone who does not rate must hold the answer key.
- **Keep it; the engineering lead session holds the answer key (Recommended).** You rate if you wish (about 1-2
  hours); volunteers are optional. The key holder records a fingerprint of the key before the first rating. Cost: the
  engineering lead holds the key and records its fingerprint; research prepares up to 40 sets of audio renders and a
  short consent text for any volunteer (REV-14 section 16); up to 1-2 hours of your time if you rate.
- **Drop it.** No key holder and no listening time. Cost: the study has no human listening at all, which departs
  from your earlier decision on human evaluation; the paper says so.

## 12. Paper wording

### 12.1 Manuscript (docs/lab/paper/manuscript.md; not edited here)

**Status paragraph (MS:12-13).** Replace "That study is staged: a paid pilot of up to 28 USD, then outcome-blind
funding triggers decide whether its paid family runs." with:

> It is planned as a pre-specified exploratory study on development briefs written by the project's research session
> (an AI agent), not on a withheld set, so it will make no confirmatory claim. A paid pilot of up to 28 USD comes first; any
> further paid spending is a separate, dated owner decision on fixed arithmetic.

**Section 10.3, design paragraph.** Replace the text from "The owner approved a staged plan with two families on one
sealed set of fresh briefs." (MS:1166-1167) to "F1 keeps its full brief count in every outcome." (MS:1178) with:

> The owner approved a staged plan with two families on one set of fresh briefs, then chose to run it as a
> pre-specified exploratory study on development briefs (2026-12-09). There is no withheld set. Every brief is
> written by the project's research session, an AI agent session (Claude Code) that also wrote the request templates.
> That agent is of the same model family as the model under test, so briefs and answers may share wording habits; the
> direction of any effect is unknown. The same session wrote this report and knows the planned Round 8 changes, and
> will write the briefs knowing both; the direction of that bias is unknown. Before the freeze the briefs will be
> checked for overlap with RC1's tuning prompts, the product's prompt kit and the request templates, but not with
> RC1's holdout prompts, which nobody handles before its runs of record allow it. The session freezes the list by its sha256 before the free pilot A5 if the list is ready, and in any case before
> it reads any A5 output and before the first paid pilot call; the report gives the freeze date against A5. The list
> order comes from a hash of the frozen list. The author could compute that hash before freezing, so it could in
> principle have reworded briefs to change the order or which briefs fall inside n; nothing prevents this. F1 (CS-11)
> compares engine-only (no model) basic regeneration (B) with the same generator given declared context (C), at 0 USD;
> its endpoint is chosen after A5, a free nine-brief engine-only pilot. F2 (CS-1 with CS-2) is the paid family:
> scoped regeneration under locks (S) against whole-song regeneration (W) and against the same scoped request without
> locks (S-nolock), on the note edits needed to reach an acceptable export (E). Each contrast is reported as a paired
> difference with a 95% interval, led by the difference in the share of acceptable exports; p values are descriptive,
> with no multiplicity family. A paid planner arm D for F1 is held until A5. A paid pilot runs on 10 development
> briefs, within 28 USD. The sealed funding rule then gives "Release": under it no paid family runs and its held
> money is released, because no withheld set exists. A paid block runs only if the owner chooses it in the one decision record, on arithmetic fixed before A5, at 60 to
> 150 briefs. Results will hold for this list of research-written briefs only.

**Section 10.3, table.** CS-1 status (MS:1184): "Family F2 (paid), exploratory. Paired differences with 95% intervals,
led by the acceptable-export share; runs only if the owner funds a block at the decision moment". CS-2 (MS:1185):
"Family F2, exploratory (S vs S-nolock on E); run only if pilot triggers T3 and T4 hold". CS-11 (MS:1194): "Family F1
(0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules". CS-1
question (rev c, rev17-tonight-recheck.md W5): drop "(H2, primary)" and "(H1, tested secondary)". The design has no
primary test and no tested secondary.

**Section 10.3, rejected designs (MS:1196-1202).** Replace "any confirmatory design under 60 briefs;" with "any design
under 60 briefs;". Replace "and using any outcome of the study itself to decide whether to fund its paid family. The
paid family is funded only at n of at least 100." with "and using any outcome of the study itself to decide whether
to fund its paid family, beyond the pilot's trigger values (cost, technical failure, the within-arm noise count T3 and
the lock-refusal share T4; none is a contrast between arms). The paid block, if funded, runs at 60 to 150 briefs."

**Section 10.3, "What RC1 may inform" (MS:1204-1214).** Replace the whole paragraph with:

> **What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell,
> the share of cells the request guard refused (a cost refusal, not a lock refusal) and within-arm test-retest may
> appear only as labelled sensitivity rows beside the funding triggers. They never change a trigger value and never
> set n. No contrast between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no matched W or
> S-nolock arm. The study reports intervals, not tests. Under the protocol's assumptions (not data; the true values
> are unknown), at n = 100 the 95% interval for the difference in the share of acceptable exports would be about 0.09
> to 0.25 wide in all (about plus or minus 0.05 to 0.13), depending on how often the arms differ. A modest share of
> refused scoped plans can move the H2 estimate to zero or past it. An interval that includes zero will be reported as
> compatible with no difference and with differences up to its ends, never as equivalence. The free F1 contrast is
> limited by how few briefs differ between arms, not by money: at n = 100 its interval would be about 0.05 to 0.14
> wide under the same assumptions. RC1 data are never a test set for the 400 USD study (Section 9, item 20).

**Power and alpha sentences that go (all inside the replaced text above).**
- MS:1171-1172: "Its primary family is H2 (S vs W) and H3 (S vs S-nolock) ... Holm m = 2. Locked-material
  preservation (H1, S vs W) is a tested secondary."
- MS:1184: CS-1 "Primary H2 on E" and "runs only if triggers T1, T2 and T5 hold".
- MS:1185: CS-2 "else 'not run' and H2 is tested alone at two-sided α 0.025".
- MS:1194: CS-11 "0 USD primary, exact McNemar".
- MS:1200: "any confirmatory design under 60 briefs".
- MS:1201-1202: "The paid family is funded only at n of at least 100."
- MS:1207-1209: "For planning, a paired two-sided test at α = 0.025 with power 0.80 needs about 40 briefs for d_z 0.5
  and about 111 for d_z 0.3."
- MS:1209-1211: "both paid primaries are underpowered at any n the cap allows: H2 about 0.26 ... (each at two-sided
  α 0.025, the first Holm step)."
- MS:1212-1213: "(central power 0.35 at n = 100, exact McNemar at α 0.05)".

### 12.2 Candidate register (CAND; not edited here)

- Section 1, Data: "Fresh briefs, written by the project's research session (an AI agent of the same model family as
  the model tested) and frozen by hash before A5 if ready, and in any case before any A5 output is read and before the
  paid pilot; no withheld set. RC1 tuning or holdout prompts are never evaluation data."
- Section 9, D1, first sentence (CAND:753-756). Replace "none compares, on fresh withheld briefs and at a matched
  provider budget," with "none compares, at a matched provider budget,". Then add after that sentence: "The planned
  study does not close the withheld-brief gap either: its briefs are written by the project's own research session."
- Section 9, D1 (c) (CAND:761): withdrawn. Add: "Under the exploratory design (owner, 2026-12-09, "Exploratory, dev
  briefs"), D1 (a) and (b) remain as exploratory evidence only. Like SeraEdit's, this study's tasks are author-written
  development tasks, so the fresh-brief gap stays open."
- Section 10: a dated entry quoting "Exploratory, dev briefs" and pointing here.

## 13. Differences from OPT section 5A and from REV-14, with reasons

1. **No Holm family.** OPT 5A.4 keeps REV-14 section 11's tests and Holm structure for comparison. This design drops
   Holm and alpha: with every result exploratory, a family adjustment suggests a claim the study does not make. The
   unadjusted p values are still reported, so a reader can apply any adjustment.
2. **D rule narrowed.** OPT Draft 2 adds D when n with D is at least 60 (T1e-D). That lets D cut the main arms from
   150 to 60. Here D is added only if n with D equals n without D or is at least 100 (section 3.2). This narrows
   Draft 2.
3. **Amendment 005 adds items 3 and 4.** OPT's 005-e changes nothing. This design's 005 keeps 005-e's items 1 and 2,
   defines T1e (item 3) and re-bases the pilot stops on it (item 4), which must be sealed before A5 (section 7.3).
   Item 4 widens pilot spend in one band and makes S-nolock and D eligible for a later block (005 item 7). The money
   stays route (ii), as OPT recommends.
4. **No THEME, so no corpus check.** OPT keeps MG-1110's melody measures as written. This design removes the need by a
   reversible research ruling (section 2.2).
5. **Kind counts.** OPT asks for at least 173 included. This design fixes 69 / 69 / 58 (196) so both O11 splits keep
   the 1.15 margin for every kind from a list frozen before A5.
6. **Headline estimate (change from REV-14:289-290).** REV-14 names the Hodges-Lehmann shift as the main estimate and
   the BCa mean as "also". Here the acceptable-export share difference (Newcombe) is the headline, the mean E with
   BCa (and a fixed fallback) is second, and Hodges-Lehmann is third. Reason: under the POWER assumptions the
   Hodges-Lehmann interval is [0, 0] in about 55-100% of samples at low and central discordance, and the BCa mean is
   unstable with few non-zero differences (section 1.2).
7. **Block cap.** OPT Draft 2 says X is "at most 400 minus the pilot's actual spend" (OPT:483). This design uses
   P + X + K at most 390, because the run cap is 390 (SEALED:79, `--cap 390`) and K is held while a block runs. The
   default X reproduces T1e (section 5.3).
8. **Reserve use.** OPT Draft 2 says the reserve "may be used only for replicates and in-flight stops" (OPT:494).
   Here replicates are paid from R (SEALED:76), so the reserve covers one retry of a definite transport failure, cells
   in flight at a stop, and a price overrun on committed cells (section 7.5). It never raises n in either text.
9. **Stop rule (change from REV-14:684-695).** The main block pauses only on non-outcome failures pooled over all
   arms, never on an export status (section 6). REV-14's pilot stop on technical failure per arm stays for the pilot.

## 14. Disposition of the red team (study400-exploratory-design-redteam.md)

| Finding | Disposition | Where in rev b |
|---|---|---|
| B1 route (ii) default gives n 80, not 100 | Fixed. X is the spend cap beyond the pilot; Room = X - 80 - R; separate condition P + X + K at most 390. Default X = n x B + R + 80 with T1e's n and arms. Worked line at f = 1.0: X = 336.00, Room 220.00, n = 100 with D, P + X + K = 385.07. General proof that the default reproduces T1e. The arithmetic is written into 005 item 6, so sealing locks the corrected form | 5.3, 7.4 item 6, 7.5 |
| M1 T1e arm set conflicts | Fixed per research ruling. T1e is always the three-arm test (SEALED:82-83, 005 item 3, OPT:485). The S and W-only T1e test is removed; no widening added. When S-nolock is not due, T1e is still priced on three arms and n is then the formula on the funded arms (SEALED:166, OPT:489). At f = 2.0 there is now no block. The D guard uses the three-arm T1e (A004:20-21) | 3.2, 5.2, 5.3 table, 7.4 items 3, 4, 8 |
| M2 005 item 4 is not "pilot only" | Fixed. Item 7 and the deviation row now say, in the style of A004 item 4, that item 4 widens pilot spend in one band (about 0.49-0.72 USD per cell; 8.80 USD at m = 0.60, d = 0.40; within 28) and there makes S-nolock and D eligible for a later block. Recomputed: sealed stop 0.494, T1e stop 0.723, guard 0.482 to 0.700, cap cuts D above about 0.63 | 0, 4.2, 7.4 item 7, 7.6, 13 item 3 |
| M3 departures list incomplete | Fixed. Added SEALED:30, 207, A002:16-17 and the A004 item 5 carry-over; SEALED:82-83 named as kept and applied to T1e (under ruling M1 the block follows it). Line numbers on every quote in 005 (A002:15-16, 16-17; A003:13, 16; A004:8-15, 16, 20; SEALED:64-85, 81, 82-83, 154, 161, 166-167, 169, 178, 207, 208, 224-228) | 7.4 items 3, 4, 7, 8, 9; 7.5; 7.6 |
| M4 "planning prices" has two meanings | Fixed. Defined once as f = 1.0 (0.40 USD charged, 0.60 priced; REV-14:532). Amendment 002's 0.60 charged is called the pilot budget figure (f = 1.5). Used this way in 4.2, 5.3, the summary and Question 1. Question 1 now gives costs per charged price (100 test cases at 0.40, about 70 at 0.60) and the third option's cost only for the 0.49-0.72 band. REV-14:532 / 608 / 648 split noted as a protocol follow-up; REV-14 not edited | 0, 4.2, 5.1, 5.3, 11 |
| M5 BCa headline fragile | Fixed per research ruling. Headline is the Newcombe share difference. Mean E with BCa second, with a fixed fallback: fewer than 20 non-zero differences gives the percentile bootstrap interval, labelled, with sign counts. Fallback chance tabled per cell. Mean E stated as mostly the failure share times song size. Change from REV-14:289-290 listed | 1.2, 1.3, 13 item 6 |
| M6 main-block pause reads `invalid_export` | Fixed. The pause reads only non-outcome failures (definite transport failure, `uncertain`, `provider_error`, request-guard refusal), pooled over all arms in a block. No stop ever reads an export status. At resume no template, prompt, arm, route or model setting may change | 6, 13 item 9 |
| M7 kind counts lose the 1.15 margin | Fixed. 69 section, 69 region, 58 track, 196 included; about 200-220 written; agent hours rescaled to about 20-75 | 0, 2.2, 13 item 5 |
| M8 paper text drops the stated limits | Fixed. 10.3 text says "AI agent session (Claude Code)"; states the same-family risk, that the author read RC1 results and knows Round 8, the skipped holdout check and its reason, the freeze rule and date, and the order-grinding limit. "Before the pilots" replaced by the actual rule. Power and alpha sentences to remove listed with MS line numbers. CAND D1 first sentence fixed. RC1 and Round 8 exposure added to 2.1 as a bias source of unknown direction | 2.1, 2.3 item 3, 12.1, 12.2 |
| M9 Round 8 hand-off statement untrue | Fixed. Statement withdrawn. Hand-off list: MG-1110 (per-brief report vs E17 "counts only"; no HMAC, no holdout class; timing before A5 vs E17 "P05"; fallback if late), MG-1109 (manifest hash check; R8A:264-265 funding-link wording), a new READY row for the inclusion script. Proposals only; R8A and READY not edited | 0, 8, 8.1, 8.2, 9 |
| m1 HL [0, 0] share | Fixed. "About 55-100%", method named (normal-approximation interval ranks); recomputed, lowest 0.56 (H2 central, n = 60) | 1.2, 1.3 |
| m2 tie split | Fixed. "Up to about 0.02 at n = 100 and 0.03 at n = 60 in the low cases; 0.01 or less central" (recomputed) | 1.3 |
| m3 d = 0.267f | Fixed: d = (2/3)m | 5.3 |
| m4 H3 low mean-E row | Fixed: "not meaningful", with the expected 3-8 non-zero differences; H2 low marked rough | 1.3 |
| m5 "What RC1 may inform" partial | Fixed. Whole paragraph replaced; width and half-width both stated; section 1.2 wording used | 12.1 |
| m6 CAND D1 lead sentence | Fixed with replacement text | 12.2 |
| m7 "items 1-3 are 005-e" | Fixed: items 1-2 follow 005-e; items 3 and 4 are new | 7.3 |
| m8 cap and reserve differences unlisted | Fixed. Both listed with reasons; cap now P + X + K at most 390 | 7.5, 13 items 7-8 |
| m9 no remainder rule under thirds | Fixed: whole parts, then one each to section, region, track in that order; cap defined per kind | 2.6 |
| m10 analysis set drops briefs missing only D | Fixed: complete pairs per contrast; all-arms set as a sensitivity | 1.2 |
| m11 R06 citation and E17 stage | Fixed. The freeze-before-reading rule is stated as new; R06 and E17 changes added to the readiness proposals | 2.4, 8.2 |
| m12 Question 1 jargon and missing costs | Fixed. Plain words ("the arranger version", "repeat sample" explained, "test whether the locks themselves matter"); the drop from 100 to 60, the loosened sealed rule and the about 9 USD at risk stated. Question 2's recommended option has a Cost line | 11 |
| m13 HL keeps zeros, Wilcoxon drops them | Fixed: stated; the report flags a disagreement and gives the Pratt p value beside it | 1.2 |
| m14 MS:1201-1202 and route (ii) | Fixed. The rejected-designs sentence now names the pilot trigger values the owner sees (including T3 and T4) and says none is a contrast | 12.1 |

## Change log

- 2026-12-09: first version, after the owner's "Exploratory, dev briefs" and the coordinator's alignment note on OPT
  rev d (9f33bd536).
- 2026-12-09, rev b: answers the red team at study400-exploratory-design-redteam.md (B1, M1-M9, m1-m14; section 14),
  with the research rulings on B1, M1, M2, M5 and M6. Route (ii) arithmetic corrected (Room = X - 80 - R; P + X + K at
  most 390; default X reproduces T1e, worked line at f = 1.0). T1e always three-arm; S and W-only test removed. 005
  items 3, 4, 6, 7, 8 and 9 rewritten (three-arm T1e, band widening stated, departures completed with line numbers,
  arithmetic written in). Planning prices defined once. Headline estimate is now the Newcombe share difference, with a
  fixed mean-E fallback. Main-block pause reads non-outcome failures only. Kind counts 69 / 69 / 58. Paper and CAND
  text completed. Hand-off and readiness proposals listed. Question 1 rewritten in plain words. New scratch scripts
  `revb_t1e.py` and `revb_stats.py` (hashes above).
- 2026-12-09, rev c (research). Folds in the new-study proposals adopted as research rulings: NS-10-1 and NS-10-4 to
  NS-10-9 (rev10-fidelity-and-oracles.md section 6.5), NS-13-1 to NS-13-7 (rev13-status-2026-12-09.md section 4.3),
  NS-15-1, NS-15-2 and NS-15-5 (rev15-artifact-manifest.md section N5). Fixes the four section 12.1 errors of
  rev17-tonight-recheck.md (coordinator's request). No hypothesis, method, arm funding, trigger, n, budget or
  amendment 005 text changed. No run output read. Old values:
  1. Header: "rev b". New: rev c, with a paragraph naming the folded proposals.
  2. Section 1.2: new paragraphs "Fidelity failures" (NS-10-6; the 5% naming rule of rev10 3.3, absent in rev b),
     "Blind analysis" (NS-10-7; absent in rev b), "Within-arm null" (NS-10-8; rev b had the replicate block but no
     S vs S' or W vs W' row) and "F1 determinism control" (NS-10-9, B' only; C-x a proposal). Old: no such text.
  3. Section 2.1: new bullet on the A15 attestation (NS-15-1). Old: none.
  4. Section 2.5: new bullet, the seed checker uses the order seed (NS-10-5). Old: none.
  5. Section 3.1 arms table: new row B' (0 USD). Old: no B' row.
  6. Section 8.1: new item 2 (c), the template-hash pre-send check in MG-1109 (NS-10-4). New items 4-8: stats oracle
     methods (NS-10-1), seed checker (NS-10-5), C-x as a proposal only (NS-10-9 (b)), MG-1097 decision list and the
     step W rebuild check (NS-13-2, NS-13-3), output path pattern (NS-15-5). Old: items 1-3 only, and MG-1109 with
     items (a) and (b) only.
  7. Section 8.2: new bullet naming the rev c readiness rows. Old: none.
  8. Section 9, step 9. Old: "Analysis as section 1. Tracks A and B as REV-14 section 15." New: blind analysis; step
     W, Linux step, A-ind (NS-13-1).
  9. Section 10: new bullet listing the open owner or PM rows (O12 with NS-10-3, NS-15-3, NS-15-4, O08, C01, C15).
     Old: none.
  10. Section 12.1 status paragraph (W1). Old: "on test briefs written by the project's research session". New: "on
      development briefs written by ...".
  11. Section 12.1 design paragraph (W2, W3). Old: "The same session had read RC1's results and knew the planned
      Round 8 changes when it wrote the briefs. The briefs were checked for overlap with ...". New: "The same session
      wrote this report and knows the planned Round 8 changes, and will write the briefs knowing both; the direction
      of that bias is unknown. Before the freeze the briefs will be checked for overlap with ...".
  12. Section 12.1 design paragraph (W4). Old: "The sealed funding rule then releases the paid family, because no
      withheld set exists; a paid block runs only ...". New: "The sealed funding rule then gives "Release": under it
      no paid family runs and its held money is released, because no withheld set exists. A paid block runs only
      ...".
  13. Section 12.1 table (W5). New instruction: drop "(H2, primary)" and "(H1, tested secondary)" from the CS-1
      question. Old: no instruction for the CS-1 question.
- 2026-12-10 (research, rulings §36): sections 1.2 (item 1) and 8.1 (item 4) now say Newcombe method 10 uses the
  continuity-corrected phi, with method 8 as a sensitivity row. Old: "method 10, no continuity correction" (twice).
