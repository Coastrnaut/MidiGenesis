# A8: plan to finish the 400 USD study (open rows, S3 anchors, cost sketch, order to preregistration)

Date: 2026-12-10 (EST). Author: research agent A8 for the research lead. Doc-only. It registers nothing, allocates no
MG id, edits no frozen or sealed file and spends nothing. Nothing was built or run. No RC1 arm contrast or outcome
value was read; the only process figures used are the four the research lead supplied (section 3). out/, the holdout,
its backup and MidiGenesis-out were not opened or searched.

Read (research/paper at 9fb36c46a): study400-readiness.md (rev 2026-12-09e plus row R26, 205e4ffe1),
study400-exploratory-design.md rev c ("DESIGN"), option3-400-proposal.md ("OPT3"), option3-400-redteam.md (headings),
h2-h3-power-check.md ("POWER"), r8-oracle-protocol-review-2.md ("ORV2"), ../paper/candidate-studies.md ("CAND"),
and the sealed study400-funding-triggers.md ("SEALED", aa9786350; not edited).

**Naming.** "The study" is the 400 USD study. Since the owner's 2026-12-09 answer "Exploratory, dev briefs" it is a
pre-specified exploratory comparison (DESIGN section 0): intervals, no alpha, no confirmatory claim. "Peer-reviewed"
here means a frozen protocol (P06), an outside reviewer at P08 (O09) and a registration venue (O08), not a
confirmatory test. Two ids collide: **research's T6** (the experiments-done verdict, X06 closeout) is not **SEALED
T6** (arm D's A5 trigger). This file says "T6 (verdict)" or "SEALED T6".

## 1. Open readiness rows and what closes each

State as of readiness rev e plus R26; engineering progress after that is noted where ORV2 shows it. "Closes when"
is the acceptance test, shortened.

### 1.1 Engineering and joint (open)

| Id | What | Closes when | Who acts |
|---|---|---|---|
| E15 | Plan entries MG-1102..1110 take the folds; scope amendments to MG-1037/1044/1045/1047/1049/1050/1079/1109 | Each amended entry names its S-item; MG-1109 deps read 1043, 1044, 1078-1081; `mg_ledger validate` passes on round8/integ | Engineering lead, at the amendment window |
| E18 | Stats oracle methods of DESIGN 1.2 | Partly met at 90fe769c0/6000b4aa0 (ORV2): paired Newcombe (`newcombe_paired_score`) and the large-sample HL interval (`hodges_lehmann_ci`, 0.95) are in; S5 coverage list closed. **Left:** BCa and the percentile fallback below 20 non-zero differences (MG-1048 `bca_ci`), Wilcoxon with Pratt's zero handling (not shown in ORV2; confirm), the HL-zeros wording minor, and the S3 published anchors (section 2) | Engineering (code); research (R25 hand values, S3 anchors) |
| E19 | Output path pattern in MidiGenesis-out | One pattern recorded before the first study output | Engineering operator, PM |
| J01 | X06 closeout (XC-01..XC-31, sign-off XC-29) | Research and PM verdicts on named commits; owner sign-off quoted with time | Owner; research; PM |
| E01-E14, E16, E17 | Placed, not passed (oracles, kit, fidelity, order seed, controls, scoped regeneration, dry-run, budget profile, release, request builder, overlap audit) | Each passes its acceptance test on round8 branches; E01-E03, E09 (N1, N3, P1), E10 before A5; E17 before the list freeze; E12-E14, E16 on the qualified release | Engineering |

### 1.2 Research (open)

| Id | What | Closes when | Waits on |
|---|---|---|---|
| R01 | G21d as a computed S-6 case, by specify amendment | Derivation line; "computed, no published example"; amendment sha256 in the fold register | R11 |
| R02 | Six dated R7 spec reviews (MG-1037, 1102, 1049, 1050, 1047, 1103) | One dated note per target before its implement commit. MG-1047..1050 have a second review (ORV2); the stats one reads "NOT YET" until the minors and S3 | E15 |
| R03 | S-10 control expected values; P2 edits | Expected-value file committed before the first generator run | R04 |
| R04 | Nine A5 briefs and 10 pilot briefs | Both sets committed with hashes; >= 16 locked notes, 2-4 checks each; no RC1 prompt overlap | nothing |
| R06 | A5 analysis and F1 endpoint choice | Dated note after the list-freeze commit | A5 run; R20 |
| R07 | RC1 design rationale in CAND (XC-24) | Each candidate has an RC1 cost per unit or "no RC1 measure"; no RC1 outcome used as confirmatory | XC-13, XC-14; T6 (verdict) |
| R08 | Remaining literature reads, novelty text | Every novelty claim names its closest alternative | nothing |
| R09 | P06 cost and power text | Arms fit their worst case; total <= 400; precision stated at the minimum n | R06, R07; RC1 variance inputs (section 3.4) |
| R11 | Confirm the four S-6 rulings with A1, A2 | Dated ruling note before E02 pins fixtures | nothing |
| R12 | P06 protocol assembly as its own frozen file | No `<P06>` left; S9/S11 clauses present; analysis names MG-1047/MG-1102 commits; sha256 recorded. Also replace section 11's Holm text with DESIGN 1.2 | R06, R08, R09, R11, R15, R26; E06, E07; open O-slots |
| R13 | Gates A, B, C readiness note | sha256 of the three gate logs, dated before the first wire-log line | E01-E17 on the release SHA; P07 |
| R15 | Audit rules revision after its red team | Every finding disposed; rules sha256 in the list-freeze commit | in progress |
| R19 | Inclusion script (rules 1-4), unless MG-1045 takes it | Offline per-brief log; same result twice | owner named at MG-1045 specify |
| R20 | Main list: >= 196 included briefs (69/69/58), frozen | One commit with list sha256, order rule, template sha256s, MG-1110 report, inclusion log; cross-set duplicates 0 | R15, R19, E17 |
| R21 | Inclusion re-check on the P07 engine | Per-kind counts recorded before the first main-block call | R19, R20, P07 |
| R22 | Amendment 005 (T1e, floor 60, pilot stops re-based) | Sealed with sha256 before A5, or the owner's other choice recorded | O19 |
| R24 | Study command list (steps W, Linux, A-ind) | Frozen by sha256 before the main block | nothing |
| R25 | Hand values for the E18 goldens | One golden file, derivation line per case (all-ties, 19/20 non-zero edge, HL [0, 0]), committed before E18 implements | nothing |
| **R26** | **HL interval: product function and level** | See 1.4 | research (design) + engineering (function) |

### 1.3 Owner and PM (open)

| Id | What | Needed by |
|---|---|---|
| O19 | When the money is decided; seal amendment 005 now? (Rec.: decide at the funding decision; approve 005 now) | A5 (R22 waits) |
| O20 | Keep the listening test (up to 40 items); key holder | P06 |
| O06 | Model and effort (pinned model id) | P06 |
| O07 | Listening volunteers, consent text; NS-15-4 publication rule (default aggregates only) | P06 |
| O08 | Private timestamped commit or public registry | P06 (this is the preregistration venue) |
| O09 | Independent research and statistical reviewer (P08) | P06 |
| O12 | Oracle or product values primary (NS-10-3 proposal) | P06 |
| O16 | Secondary Holm rule under "measurement not agreed". Under DESIGN (no Holm, no alpha) this is probably moot; research should propose "moot" in R12 | P06 |
| O17 | Owner activation of the budget and keys | Paid pilot |
| O21 | Terms version per key; LM Studio terms review (PM with owner) | Paid pilot |
| C01, C03, C15 | Strong or weak R2 key case; metric-validity scope; anonymisation (release only) | conditional |
| C16, C17, C18 | Machine paths in the package (research); arm-D planner path and continuity oracle (after A5); C-x context control (proposal) | conditional |

### 1.4 R26 in detail

- **Problem (ORV2 section 6).** DESIGN 1.2 item 3 says the HL interval is Wilcoxon-inverted with ranks from the normal
  approximation, at 95%. The product's `hlExactInterval` is exact with default level 0.90 (experiment_stats.h:167).
  The oracle's `hodges_lehmann_ci` is the large-sample interval at 0.95. No product function is named for the study.
- **Two ways to close it (research picks, before the funding decision):**
  - (a) **Exact interval at 0.95.** Amend DESIGN 1.2 to the exact Wilcoxon-inverted interval, call `hlExactInterval`
    with level 0.95 passed explicitly (a planted test must show that a call at the 0.90 default is caught). Engineering
    adds an exact HL interval to the oracle; the oracle already has the exact signed-rank distribution up to 500
    non-zero differences, so the extra work is small. Research reruns `revb_stats.py`'s [0, 0] share with exact ranks
    and updates DESIGN 1.3.
  - (b) **Keep the normal approximation.** Engineering names the product function that computes the large-sample
    interval (or adds one), covered by `hodges_lehmann_ci`. The study text names it and the rounding rule for the
    order-statistic index C (floor, ceiling or nearest; implementations differ here, so the golden must pin it).
- **Research's lean: (a).** At n >= 60 both give nearly the same interval, but (a) has a published exact anchor family
  (section 2, row HL) and removes the rounding ambiguity. Either way the acceptance is the same: the study amendment
  names the function and the level, and the oracle covers that interval or the gap is stated.

### 1.5 New items found while writing this (proposed rows, not added to the tracker)

- **N1 (proposed R27). Newcombe method number versus wording.** DESIGN 1.2 says "method 10, no continuity
  correction". In Newcombe 1998 (Stat Med 17:2635-2650, p. 2639) method 8 is the score method with no continuity
  correction at all; method 10 uses uncorrected score limits but a continuity-corrected phi (numerator max(eh - fg -
  n/2, 0) when eh > fg). The two differ on published rows (section 2, row 1). The oracle names method 10
  (`newcombe_paired_score`). Fix: the protocol states "method 10 (score limits without continuity correction,
  continuity-corrected phi)" and the goldens include a row where 8 and 10 differ.
- **N2 (proposed). Level is a parameter.** The T1b and RR protocols use paired Newcombe at 90%; the study uses 95%.
  The oracle's Newcombe method and the anchors should be checked at both levels, or the study text must state that only
  0.95 is covered.
- **N3 (proposed). SEALED section 6 does not name a per-arm SD.** It allows "one share or one ICC per arm" from the
  RC1 test-retest and the variance block. A per-brief SD per arm (section 3.4) is a new field. It must be named in a
  dated note before it is read; it is used for sizing and sensitivity only, never in the decision.

## 2. S3 published anchors, one or more per method group

Status words: **verified** = read by this agent in the primary text on 2026-12-10, page given; **derived** = computed
by hand from verified published numbers; **secondary** = seen only in a secondary source, primary not read;
**unverified** = primary not read, so no value is written here (ORV2's rule: none is used before the text is read).

| # | Group | Citation | Where | Input | Published result | Status |
|---|---|---|---|---|---|---|
| 1 | Paired Newcombe (methods 8, 9, 10) | Newcombe RG. Improved confidence intervals for the difference between binomial proportions based on paired data. Stat Med 1998;17:2635-2650 | Table III, p. 2641 (definitions p. 2639) | 95%; cells e, f, g, h; difference (f - g)/n | (36, 12, 2, 0): m8 0.0569, 0.3404; m9 0.0407, 0.3522; m10 0.0569, 0.3404. (20, 12, 2, 16): m8 0.0618, 0.3242; m10 **0.0562, 0.3292**. (18, 12, 2, 18): m8 0.0618, 0.3239; m10 0.0562, 0.3290. (35, 14, 0, 1): m10 0.1461, 0.4175. (2, 97, 1, 0): m10 0.8721, 0.9854. (0, 30, 0, 0): m8 and m10 0.8395, 1.0. (54, 0, 0, 0): m10 -0.0664, 0.0664 | **verified** |
| 1b | Paired, other methods (Wald, exact conditional, mid-p, profile) | same paper | Table II, p. 2640 | e + h, f, g | e.g. e+h 36, f 12, g 2: method 1 (Wald) 0.0642, 0.3358; method 7 (profile likelihood) 0.0645, 0.3418 | **verified** (only if any of these is coded) |
| 2 | Wilson score, single proportion | Newcombe 1998 Stat Med 17:2635-2650 (as row 1) | Table III row (0, 30, 0, 0), p. 2641 | x = 0 of n = 30 | Wilson upper for 0/30 = z^2/(n + z^2) = 3.8415/33.8415 = 0.11352, and Wilson lower for 30/30 = 0.88648. Method 8 then gives 1 - sqrt(0.11352^2 + 0.11352^2) = 0.8395, the published value | **derived** from a verified table |
| 2b | Wilson and Clopper-Pearson, single proportion, direct rows | Newcombe RG. Two-sided confidence intervals for the single proportion: comparison of seven methods. Stat Med 1998;17:857-872 | worked-example table (not read) | - | - | **unverified** (no open copy reached). Clopper CJ, Pearson ES, Biometrika 1934;26:404-413 likewise unverified |
| 2c | Independent-proportions Newcombe (method 10 of the eleven) | Newcombe RG. Stat Med 1998;17:873-890 | not read | - | - | **unverified** (only needed if an unpaired difference is reported) |
| 3 | Permutation, exact sign-flip enumeration | Fisher RA. The Design of Experiments, 8th ed. Oliver and Boyd, 1966 | section 17 Table 3, p. 37; section 21 Table 4, pp. 46-47 | Darwin's 15 paired differences in eighths of an inch: 49, -67, 8, 16, 6, 23, 28, 41, 14, 29, 56, 24, 75, 60, -48 (sum 314) | Of 2^15 = 32,768 sign assignments, 835 exceed 314 and 28 equal it: 863 as great or greater; two-sided 1,726 / 32,768 = 5.267% | **verified** |
| 3b | Paired t (bonus, same data) | same | section 17, pp. 37-38 | as row 3 | sum of squares 26,518; deviations 19,945; variance of mean 94.976; SE 9.746; mean 20.933; t = 2.148 on 14 df | **verified** |
| 4 | Wilcoxon signed-rank, exact | Darwin data of row 3 | derived | ranks of the absolute values; all distinct | T- = 14 + 10 = 24, T+ = 96, n = 15. Use the same enumeration code as row 3 with ranks in place of values; the tail count is hand-computed in R25 | **derived** (statistic); tail probability to be hand-computed |
| 4b | Wilcoxon signed-rank, exact, textbook | Hollander M, Wolfe DA, Chicken E. Nonparametric Statistical Methods, 3rd ed. Wiley, 2014, Example 3.1 (Hamilton depression, n = 9) | section 3.1 | x = 1.83, 0.50, 1.62, 2.48, 1.68, 1.88, 1.55, 3.06, 1.30; y = 0.878, 0.647, 0.598, 2.05, 1.06, 1.29, 1.06, 3.14, 1.29 | T+ = 40 (x - y); one-sided exact P = 10/512 = 0.01953 | **secondary** (R output on a course page, sdsu.edu); primary page not read |
| 5 | Hodges-Lehmann estimate and exact interval | Hollander, Wolfe and Chicken 2014, Examples 3.3-3.4 (same data) | section 3.2 | as row 4b | HL estimate 0.46 (x - y); exact interval (0.010, 0.786), achieved level 96.09% | **secondary** (Geyer, umn.edu course page); primary not read. Exact interval only; the normal-approximation variant needs its own hand value (R25, R26) |
| 6 | ICC (all six Shrout-Fleiss forms) | Shrout PE, Fleiss JL. Intraclass correlations: uses in assessing rater reliability. Psychol Bull 1979;86:420-428 | Table 2 and Table 3, p. 423; Table 4, p. 424 | 6 targets x 4 judges: (9, 2, 5, 8), (6, 1, 3, 2), (8, 4, 6, 8), (7, 1, 2, 6), (10, 5, 6, 9), (6, 2, 4, 7) | BMS 11.24, WMS 6.26, JMS 32.49, EMS 1.02; ICC(1,1) .17, ICC(2,1) .29, ICC(3,1) .71, ICC(1,4) .44, ICC(2,4) .62, ICC(3,4) .91 | **verified** |
| 7 | Cohen's kappa | Cohen J. A coefficient of agreement for nominal scales. Educ Psychol Meas 1960;20:37-46 (worked example); Fleiss JL, Cohen J, Everitt BS. Psychol Bull 1969;72:323-327 (SE) | not read | - | - | **unverified** (no open copy reached) |
| 8 | Spearman with Fisher z interval | Fieller EC, Hartley HO, Pearson ES. Tests for rank correlation coefficients I. Biometrika 1957;44:470-481 (variance 1.06/(n - 3)) | not read | - | - | **unverified**. Meanwhile a hand golden: tanh(atanh(r) +/- 1.96 sqrt(1.06/(n - 3))), with the +/-0.999999 clamp of ruling PD-03 |
| 9 | TOST | Schuirmann DJ. A comparison of the two one-sided tests procedure and the power approach. J Pharmacokinet Biopharm 1987;15:657-680 | not read | - | - | **unverified** |
| 10 | Bootstrap percentile and BCa | Efron B, Tibshirani RJ. An Introduction to the Bootstrap. Chapman and Hall, 1993, ch. 13-14; Efron B, Tibshirani R. Stat Sci 1986;1:54-75 | not read (fetch failed) | - | - | **unverified**. Note: published bootstrap endpoints are Monte Carlo and cannot be matched exactly. The parity anchors that can be exact are the jackknife acceleration a-hat (deterministic), z0-hat and the BCa endpoints computed from a fixed, committed list of bootstrap replicates |

What this gives the oracle now:
- **Paired Newcombe (the headline):** fully anchored from the primary text, including a row where methods 8 and 10
  differ (finding N1). This closes the most exposed item of ORV2 section 1 minor 2.
- **Permutation and exact enumeration:** anchored (Fisher). The Wilcoxon enumeration can reuse that harness.
- **ICC:** anchored, if the listening test (O20) uses ICC.
- **Still open for S3:** Wilcoxon and HL from the primary HWC pages, kappa, Spearman-Fisher z, TOST, bootstrap. Each
  needs a library or publisher copy read by page before its value is used. For the study's own estimates only the HL
  and BCa rows remain; kappa, TOST and Spearman matter only if the listening test or metric-validity rows use them.

## 3. Cost and sample-size sketch under 400 USD

### 3.1 Inputs

Supplied process figures (not outcomes): aisong full pipeline about 0.56 USD per brief at medium; bench direct about
0.11 USD per cell; bench tools at 6 iterations about 0.35 USD per cell; T1 exploratory accepted 54/60 (tools) vs
35/60 (direct).

Mapping to the study's arms (DESIGN 5.1): S, W and S-nolock are one request plus at most one repair, carrying the base
plan and returning a full revised plan (O02: W is one request, as S). The nearest supplied figure is bench direct; a
cell that needs its repair roughly doubles it; a tool-using variant would be near bench tools; aisong is the upper
bound O02 ruled out. So four price levels for m (the largest charged USD per S, W or S-nolock cell) are sketched:
0.11, 0.22, 0.35, 0.56. D is taken at d = 2m/3 (DESIGN 5.3). In-flight reservation r = 0.78 per cell (DESIGN, RC1
dry-run ratio).

### 3.2 T1e at these prices (SEALED T1 formula, floor 60 per amendment 005 draft)

Short forms (DESIGN 5.3, OPT3 T1 grid): P = 38m + 10d; Room = 286.6 - 134.67m; B = 4.5m; Room with D = 278.8 -
134.67m; B_D = 5.5m. "Ceiling" = P + n x B + R + 80 (most the study can commit). "Expected spend" = charged cost at m
for every cell actually run (pilot + main + replicates), reserve unspent.

| m (charged, largest per cell) | Pilot P | T1e n, three arms | Sealed T1 | D added? final n | Ceiling USD | Expected spend USD |
|---|---|---|---|---|---|---|
| 0.11 (direct-like) | 4.91 | 150 (ceiling of the rule) | met | yes, 150 | 185.6 | about 72 |
| 0.22 (direct + repair) | 9.83 | 150 | met | yes, 150 | 291.1 | about 144 |
| 0.35 (tools@6-like) | 15.63 | 150 | met | yes, but n falls to 120 (D's rule: n with D >= 100) | 358.1 | about 191 |
| 0.56 (aisong-like) | 25.01 | 80 | not met (< 100) | no (60 with D, < 100 and not equal to 80) | 357.0 | about 193 |

Worked line, m = 0.35: c = 0.525, B = 1.575, R = 30 x 1.05 = 31.50, K = 23.40, d = 0.233, P = 13.30 + 2.33 = 15.63.
Room = 390 - 80 - 15.63 - 31.50 - 23.40 = 239.47; 150 x 1.575 = 236.25 fits, so n = 150 without D. With D: B_D =
1.925, K_D = 31.20, Room_D = 231.67; 120 x 1.925 = 231.00 fits, 130 does not; n = 120 with D, and D is added because
120 >= 100. Ceiling = 15.63 + 231.00 + 31.50 + 80 = 358.13.

What the sketch shows:
- **At direct-like prices money does not bind; briefs and the n ceiling of 150 do.** Expected spend is 70-150 USD of
  400. The rest is unspent under the rules as written; any other use needs the owner (route (ii)) or an amendment
  before A5 (DESIGN 7).
- **At tools-like prices D costs 30 briefs** (n 150 without D, 120 with). The P06 text should show this trade so the
  owner sees it before the decision moment.
- **At aisong-like prices the sealed T1 fails and only T1e (floor 60) funds a block,** at n = 80 without D.
- The planning price of DESIGN (m = 0.40) gives n = 120 without D, 100 with D (DESIGN 5.3), between rows 3 and 4.

### 3.3 Precision at these n (headline, Newcombe paired share difference)

Half-width is about 1.96 sqrt((d - g^2)/n), with d the discordant share and g the true difference (it reproduces
DESIGN 1.3: central H2, d 0.30, g 0.10, n = 100 gives full width 0.21). So n = 3.84 (d - g^2)/h^2 for half-width h:

| d - g^2 | h = 0.10 | h = 0.075 | h = 0.05 |
|---|---|---|---|
| 0.10 | 39 | 69 | 154 |
| 0.20 | 77 | 137 | 308 |
| 0.30 | 116 | 205 | 461 |
| 0.42 | 162 | 287 | 646 |

At n = 150 the half-width is about 0.05-0.10 for d - g^2 from 0.10 to 0.42. At n = 100 it is above 0.10 for every
central case. The design's n range is therefore about right for "plus or minus 0.10"; reaching 0.05 is out of reach at
any brief count research can write.

**Sensitivity only, from the supplied T1 figure (not an input to any decision).** 54/60 vs 35/60 is a marginal
difference of 0.317. A paired split is not given; the discordant share lies between 0.317 (every tools failure is also
a direct failure) and 0.517. Then d - g^2 is 0.22 to 0.42, so a tools-vs-direct contrast at half-width 0.10 needs
about 83-160 pairs, at about 0.46 USD per pair (0.35 + 0.11), 38-74 USD. If the study's planning were to use this
figure, two cautions apply: (1) a first exploratory estimate is usually inflated (winner's curse); halving g roughly
quadruples n for a test-style target, though not for a width target; (2) CAND section 9 bars picking a question by an
RC1 effect, and SEALED section 6 forbids RC1 arm contrasts in the funding decision. T1 is a separate exploratory
bench study, but the same caution applies: it may justify a width target, never the choice of contrast or a funding
verdict. The RR replication supplement (frozen, cap 150) already re-measures T1, so the study should not duplicate it.

### 3.4 Inputs still needed from RC1's variance results (after T6 (verdict))

Read only as allowed-field sensitivity rows (SEALED section 6), and only after research's T6 (verdict) closes the
evidence lane:
1. **Per-cell charged and reserved USD per arm: mean, SD and maximum.** T1e prices each arm at 1.5 x its largest pilot
   cell from only 10 cells. The RC1 max/mean ratio and SD per arm show whether 1.5x covers the tail, and whether
   r = 0.78 is a fair in-flight bound.
2. **Within-arm test-retest per arm** (second C sample and the variance block): one discordance share (acceptable or
   not, twice) and one ICC per arm. The share is the floor on d for any contrast (two samples of one arm already
   disagree that often), so it sets which row of 3.3 applies. It also scales T3 (threshold 0.25) and the within-arm
   null on the 30 replicate briefs.
3. **Per-brief SD per arm of the continuous endpoint** (E-like: note edits or the RC1 equivalent), split into
   between-brief and within-brief parts. It sets the width of the mean-E BCa interval (DESIGN 1.3 uses a stand-in) and
   tells whether 30 replicate briefs are enough. **This field is not in SEALED section 6's list (N3);** name it in a
   dated note before reading.
4. **Request-guard refusal share per arm,** to check the 0.20 pause rule of DESIGN 6.
5. **Repair rate per arm** (process field: share of cells that used their one repair). It decides between rows 1 and 2
   of 3.2.

Not to be read: any RC1 arm contrast, p value, interval or effect sign; any per-brief outcome (SEALED section 6).

## 4. Order of steps from now to preregistration (P06 freeze and O08 registration)

Steps on one line can run in parallel. Research items need no money and no build.

1. **Now, research, 0 USD:** R15 (audit rules) to completion; R11 then R01; R25 hand values plus the verified S3
   anchors of section 2 (rows 1, 2, 3, 3b, 6) handed to engineering as cited goldens by amendment; R26 choice (lean
   (a)); N1 wording fix and N2/N3 notes into the next protocol revision; R04 (A5 and pilot briefs), then R03; R08
   reads; R24 command list. Also read the HWC pages for rows 4b-5 and a copy of Cohen 1960, Schuirmann 1987 and
   Efron-Tibshirani 1993 when one is available, and mark each verified or drop it.
2. **Owner, through the PM:** O19 (and so R22, amendment 005) before A5. O06, O07, O08, O09, O12, O20 can be asked in
   the same packet, since P06 needs all of them; O16 proposed as moot.
3. **Amendment window (engineering lead):** E15 folds; E18 remainder (BCa and fallback via MG-1048, Pratt, HL zeros
   wording, the S3 goldens, the R26 function and level); proposals NS-10-4/5, C18.
4. **Round 8 waves 2-3 (engineering):** E01-E03, E09 (N1, N3, P1), E10 for A5; E17 (MG-1110) for the list freeze;
   E06, E07 for P06. R02 reviews land before each implement step.
5. **List freeze (R20),** after R15, R19 and E17. Before A5 if ready; in any case before any A5 output is read.
6. **A5 free native pilot (engineering runs) -> R06** (F1 endpoint; SEALED T6 recorded).
7. **T6 (verdict) and RC1 closeout (XC-13, XC-14) -> R07,** then read the allowed RC1 variance fields of 3.4 (after
   the N3 note) **-> R09** cost and precision text, redoing 3.2-3.3 with real numbers.
8. **R12 protocol assembly** as its own frozen file: every O-slot answered, analysis version naming the MG-1047 and
   MG-1102 commits, R26 closed, no `<P06>` left.
9. **P06: freeze and preregister** (sha256 recorded; venue per O08). This is the preregistration.

After P06 (for reference, not part of this plan's end point): X06 sign-off (J01) -> Round 8 merges -> MG-1078, 1079,
1109 -> qualified release (P07) and R21 -> P08 reviewer and O17, O21 -> R13 -> paid pilot (cap 28) -> decision moment.

## Summary

- **Open rows:** engineering E15, E18 (part met: paired Newcombe and the large-sample HL interval are in the oracle;
  BCa, the fallback and Pratt are left), E19, J01, plus 16 placed engineering rows not yet passed; research R01-R04,
  R06-R09, R11-R13, R15, R19-R22, R24, R25, R26; owner O06-O09, O12, O16, O17, O19-O21. **R26:** choose the exact HL
  interval at 0.95 via `hlExactInterval` with an explicit level plus an exact oracle method (lean), or name a
  normal-approximation product function and pin its rounding.
- **New findings:** "method 10, no continuity correction" is ambiguous; Newcombe's method 8 and 10 differ on published
  rows (N1). The level must be a tested parameter (90% in T1b/RR, 95% in the study) (N2). A per-arm SD is not an
  allowed SEALED field yet (N3).
- **S3 anchors verified from the primary text:** Newcombe 1998 paired Tables II-III (pp. 2640-2641); Fisher 1966
  permutation (863 of 32,768; 5.267%; pp. 46-47) and t = 2.148 (p. 38); Shrout-Fleiss ICC (pp. 423-424). Wilson is
  derived from a verified row. HWC Wilcoxon and HL values are secondary only; kappa, Spearman-Fisher z, TOST and
  bootstrap are unverified, with no value written.
- **Cost:** at direct-like prices (0.11-0.22 USD per cell) the study reaches the n = 150 ceiling with D and spends
  about 70-150 USD; at tools-like prices (0.35) n is 150 without D or 120 with D (about 190 USD); at aisong-like prices
  (0.56) only T1e funds n = 80. Briefs and the n ceiling bind before money below about 0.35 USD per cell. Precision at
  n = 100-150 is about plus or minus 0.05-0.13 on the headline share, depending on discordance.
- **Needed from RC1 after T6 (verdict):** per-arm cost mean, SD and max; within-arm discordance and ICC; per-brief
  between- and within-brief SD of the continuous endpoint (needs a dated note first); guard-refusal and repair rates.
- **Order to preregistration:** research groundwork and anchors -> O19 and the owner packet -> amendment window ->
  waves 2-3 -> list freeze -> A5 -> T6 (verdict), R07, RC1 variance read -> R09 -> R12 -> P06 freeze and registration.

Sources read on the web (primary texts, read page by page; no PDF committed):
[Newcombe 1998, Stat Med 17:2635-2650](https://www.site.uottawa.ca/~nat/Courses/csi5388/Newcombe.1998.pdf);
[Shrout and Fleiss 1979](https://communities.sas.com/kntur85557/attachments/kntur85557/programming/365622/1/Intraclass%20correlations%20uses%20in%20assessing%20rater%20reliability%EF%BC%8E.pdf);
[Fisher, The Design of Experiments, ch. III](https://jhanley.biostat.mcgill.ca/bios601/Mean-Quantile/DesignofExperimentsCh-III.pdf).
Secondary only: [Geyer, signed rank examples](https://www.stat.umn.edu/geyer/5601/examp/signrank.html);
[SDSU wilcox example output](https://edoras.sdsu.edu/~babailey/stat672/wilcox.ex1.out).
