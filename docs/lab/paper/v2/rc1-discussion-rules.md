# RC1 exploratory runs: Discussion reading rules (fixed before any result is seen)

**Label: exploratory, not evidence.** This file fixes, before any RC1 result is read, how the Discussion section of the
RC1 write-up may word each pattern the filled reports could show. It holds no result, no count of rows run, no money
spent and no expected direction. It adds no analysis and changes no rule: where this file and a cited file differ, the
cited file governs, and the Discussion follows the cited file.

Status: draft, research, 2026-12-11 (EST), written on research/paper. Doc-only: nothing was built, run or sent; no
token; 0 USD. Companion to `docs/lab/paper/v2/rc1-methods-draft.md` and `docs/lab/paper/v2/rc1-limitations-draft.md`.

How to read the citations: each rule ends with the committed files it rests on, as paths from the repository root.
"Section" means a heading inside that file. `lanes/` means `docs/lab/research-review-audit/lanes/`; `b95/` means
`docs/lab/research-review-audit/agents-1210b/b95/`. Terms such as lane, segment, ITT, PP, HL, MDE and rc are defined once,
in the glossary (section 8) of `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`. The operational rules (pauses,
reboot-cancelled cells, spend refusals, never-sent cells, the record attempt, segments and the ITT line) are stated
only in `docs/lab/paper/v2/rc1-operational-rules.md`; section 5 below cites it and does not restate it.

## 0. Exposure statement

- Not opened by the writer: `rulings-2026-12-10.md`, anything under `docs/lab/research-review-audit/steer13/`, any cells
  file, any result.json, MidiGenesis-out, any lane log, room.log, `t1-report.md`, any run folder or output, any git log
  subject, and any held-out path (every search pruned it).
- Seen while reading the cited plans, and not used here: `b95/rr-plan.md` section 3 quotes T1's estimate and intervals
  as the result RR-1 replicates; `b95/t1b-plan.md` and `b95/o-plan.md` say they saw earlier aggregate figures;
  `docs/lab/paper/v2/rp031-report-v2.md` section 9 item 3 states one stage 1 process fact about arm B. None of these
  figures is stated, used or summarised below, and no rule below was chosen because of them. The session's opening
  context showed the subject lines of the five latest research/paper commits; none names a result value.

## 1. How to use this file

1. Find the lane and the comparison (section 4). Find the row whose pattern matches the filled report.
2. Use that row's sentence template, filling only the angle-bracket slots from the filled report, with the report's
   rounding (`lanes/exploratory-closeouts-deviation-001.md` section 1.1). Do not add adjectives, causes or mechanisms.
3. Check the sentence against that row's "never" column, the global rules (section 2) and the forbidden word list
   (section 6).
4. If no row fits, the Discussion states the reported figures without interpretation and adds "no reading rule was
   fixed for this pattern before results were seen". No new reading rule is written after results are read.
   Source for 4: the same principle as `lanes/t1-t2-analysis-plan-deviation-001.md` 210-1 (no rule text replaced after
   outcomes could be known).
5. Several patterns can hold at once (for example "interval excludes 0" and "funds truncation left an arm short"). Then
   every matching sentence is used, the caveat sentences after the result sentence.

## 2. Global rules

| # | Rule | Source |
|---|---|---|
| G1 | Every Discussion sentence about an RC1 figure starts "Exploratory, not evidence: ". No RC1 figure moves a claim grade, enters any study's n, or is called a finding. | `lanes/exploratory-closeouts-deviation-001.md` X-3; `docs/lab/paper/v2/rp031-report-v2.md` section 1; `docs/lab/paper/v2/how-to-read-the-rc1-reports.md` section 1 |
| G2 | Allowed verbs for a reading: "suggests", "is compatible with", "points to (for planning)", "was observed in these rows", "did not meet the registered threshold". Never "shows", "proves", "demonstrates", "establishes", "confirms" (except RR-1's registered word "replicated" quoted exactly, G9). | task brief; `lanes/exploratory-closeouts.md` common forbidden wording |
| G3 | No claim beyond the seven row classes. Every count, rate or interval is about class 1 (finished) cells, or about the classes it names. Classes 3-7 are never imputed, replaced, guessed at or pooled with class 1 (RP-031's registered ITT line: `docs/lab/paper/v2/rc1-operational-rules.md` §7), and nothing is said about what a not-run or stopped cell "would have" shown. Class 2 is an attempt class, never a cell's outcome. | `lanes/exploratory-closeouts-deviation-001.md` section 1.2; `docs/lab/paper/v2/how-to-read-the-rc1-reports.md` section 2 |
| G4 | Every lane paragraph carries its balance line by reference ("planned n = finished + not run (funds) + not run (cap) + not run (time) + stopped mid-cell + provider-side"). A gap is "unreconciled, under review", never 0. | `lanes/exploratory-closeouts-deviation-001.md` L-6 |
| G5 | No pooling across builds, lanes, studies or segments. The only cross-build contrasts are those a protocol defines: lane O's F vs O (frozen M3 against the optimised build) and the descriptive production-batch halves. The only pooled closeout figure is the O + P2 sensitivity row (counts and USD only, and only when the five settings agree). RR-1's pooled T1 + RR-1 view and P3's pooled view are each one labelled descriptive sensitivity row in their own analysis, never a verdict. Nothing else is pooled, averaged or compared across lanes. | `lanes/exploratory-closeouts-deviation-001.md` L-1, L-2, L-3; `lanes/exploratory-closeouts-deviation-002.md` section 1.5; `b95/o-plan.md` section 1; `docs/lab/research-review-audit/midi-lane-studies-protocol.md` section 4; `docs/lab/research-review-audit/rr-replication-protocol.md` section 4 and amendment C2; `b95/rr-plan.md` section 3; `docs/lab/research-review-audit/surplus-options/p3-rr-more-seeds.md`, "Reported"; `docs/lab/paper/v2/rc1-methods-draft.md` sections 4.2 and 5 |
| G6 | Multiplicity. Error control exists only inside RP-031's registered Holm family (m = 3). T1, T1b, T2, RR-1, O, the O-min pilot and P2 each have their own interval and rules, with no correction across them. The Discussion never counts how many contrasts across lanes crossed a threshold, never presents such a count as support ("k of m comparisons favoured ..."), and adds once: "Many contrasts were run across lanes with no error control spanning them; some may cross a threshold by chance alone." | `docs/lab/paper/v2/rc1-limitations-draft.md` L1; `docs/lab/paper/v2/rp031-report-v2.md` sections 2 and 5 step 13 |
| G7 | Metrics are guards, not quality. Brief adherence (E63 rule on realised notes), acceptance (`status == "ok"`), completion and role-loop failure are process or checkable-attribute outcomes. Offline diagnostics catch broken output; they never rank, pick a winner or stand for musical merit. Allowed: "follows more of the brief's checkable attributes on this rule". Never: "better music", "higher quality", "sounds", "musical", "more creative". | `docs/lab/paper/v2/rc1-limitations-draft.md` L3; `docs/lab/paper/v2/rp031-report-v2.md` section 9 items 8 and 11; `lanes/t1-t2-analysis-plan.md` T1-R14, T2-R12, RT-9; `b95/o-plan.md` section 3; `docs/lab/paper/counterarguments.md` C13, C17 |
| G8 | No listening claims. No one listened for these reports; the owner's optional blind pairs, if any, are outside them. No sentence says or implies how anything sounds, and no adherence or completion figure is read as a listener judgement. | `lanes/t1-t2-analysis-plan.md` T2-R16; `docs/lab/paper/v2/rp031-report-v2.md` section 9 item 8; `docs/lab/research-review-audit/midi-lane-studies-protocol.md` section 3 |
| G9 | Pre-registered verdict sentences (T1-R10, T2-R17, t1b section 6, RR-1's criterion) are quoted word for word, in quotation marks, with their rule id, and never paraphrased, strengthened or merged. The Discussion's own sentence around a verdict follows G2. | `lanes/t1-t2-analysis-plan.md` T1-R10, RT-6; `lanes/t1-t2-analysis-plan-deviation-001.md` 210-5; `docs/lab/research-review-audit/t1b-protocol.md` section 6; `docs/lab/research-review-audit/rr-replication-protocol.md` section 4 |
| G10 | Null wording. An interval that includes 0, or a test that does not meet its threshold, is written "not distinguishable at this n" with n (and the achieved MDE where reported). Never "no difference", "no effect", "equivalent", "does not help", "the model cannot". | `docs/lab/paper/v2/rp031-report-v2.md` section 1; `docs/lab/paper/v2/how-to-read-the-rc1-reports.md` section 5 |
| G11 | Scope. Every reading is "on these briefs, with claude-opus-5-5 at this lane's effort, on this build, in this provider window". No sentence generalises to other models, Claude in general, other effort levels, other briefs or the product as shipped. | `docs/lab/paper/v2/rc1-limitations-draft.md` L2, L4, L5 |
| G12 | No causal or counterfactual wording: no "caused", "because of the tools", "with higher limits it would", "the raise reduced failures by". Fixed arm order confounds arm with provider drift. | `lanes/exploratory-closeouts.md` common rules and section 2 "Forbidden"; `lanes/p1-scale-reference-fields.md` "Excluded"; `docs/lab/paper/v2/rp031-report-v2.md` section 9 item 2 |
| G13 | Decisions use the unrounded value; a shown value that rounds onto a threshold is shown with more decimals. The Discussion never re-decides a threshold from a rounded figure. | `lanes/exploratory-closeouts-deviation-001.md` section 1.1 items 1 and 4 |
| G14 | Segments. If a line's segments differ on any of the five settings (binary sha256, model id, effort, protocol or driver version, key), or one is unknown, the Discussion uses per-segment figures only and forms no line-level mean, median, maximum or rate; plain sums appear only as "line total (sum of segments)". A segment difference is never read as a key or build effect. | `lanes/exploratory-closeouts-deviation-002.md` section 1.5; `lanes/exploratory-closeouts-deviation-003.md` n-1; `docs/lab/paper/v2/rc1-limitations-draft.md` L8 |
| G15 | Cost and time. Billed USD is the figure, booked beside it and labelled. Costs from unfrozen or optimised builds are never called frozen-build costs. Wall time includes network, handshake, local work and host contention; it never stands for model speed. | `lanes/exploratory-closeouts.md` common rules; `lanes/p5-check.md` section 1; `docs/lab/paper/v2/rc1-limitations-draft.md` L9 |
| G16 | Nothing about the sealed holdout, and no RC1 figure is mixed with the next (400 USD) study. RC1 figures are pointers for planning only. | `docs/lab/paper/v2/rp031-report-v2.md` section 10; `docs/lab/paper/v2/how-to-read-the-rc1-reports.md` section 7 |
| G17 | Every figure the Discussion repeats must already be in a filled report, with its trace. The Discussion adds no new figure, test, interval, subgroup or ratio. | `lanes/t1-t2-analysis-plan.md` section 7; `lanes/exploratory-closeouts-deviation-001.md` L-3 |

## 3. Common patterns (used by every lane table below)

These rows apply to any comparison unless its lane table overrides them. `<X>` and `<Y>` are the two arms or levels as
the lane's plan names them, in the plan's order of subtraction.

| Pattern | Sentence template | Never |
|---|---|---|
| P-a. Interval excludes 0 in favour of `<X>` | "Exploratory, not evidence: on these <n> complete <pairs or blocks>, the <estimand> of <X> minus <Y> was <est> (<level>% <method> interval <lo> to <hi>), which suggests a difference in favour of <X> on this outcome, on these briefs and settings; it is a pointer for a pre-specified study, not a finding." | "shows", "proves", "<X> is better", "<X> improves", "significant(ly)", any cause or mechanism, any generalisation beyond G11 |
| P-b. Interval excludes 0 in favour of `<Y>` | Same template with "in favour of <Y>". The direction is reported as found; it is not explained. | "unexpected", "surprisingly", "harms", "hurts", any explanation of why |
| P-c. Interval includes 0 | "Exploratory, not evidence: on these <n> complete <pairs or blocks>, the <estimand> was <est> (<level>% <method> interval <lo> to <hi>); the two are not distinguishable at this n." | "no difference", "no effect", "equivalent", "the same", "does not help", "<X> is unnecessary" |
| P-d. Interval touches 0 at one end (a bound equals 0 at full precision) | Treated as P-c ("[0, 0] does not exclude 0"; a strict inequality is needed). | "borderline significant", "trend", "almost", "nearly" |
| P-e. Too few complete units (below the protocol's planned n; no protocol names a separate minimum) | "Exploratory, not evidence: only <n> of <planned> planned <pairs or blocks> were complete (<reasons by class>); the interval is wide and the units that ran may not be a random sample of those planned." Then the P-a/P-b/P-c sentence. If n = 0 or the estimand is undefined: "Exploratory, not evidence: <estimand> could not be estimated (<reason>)." | inventing a minimum n after the fact, "underpowered so the true effect is ...", any estimate for an undefined estimand |
| P-f. Funds or cap truncation left an arm or level short | "Exploratory, not evidence: <k> planned cells of <arm> were not run (funds), <k> not run (cap), <k> not run (time) and <k> stopped mid-cell; these were not spread at random (<where they fall>), so the complete-pair figures describe the rows that ran." | treating the short arm's missing cells as failures or successes outside the registered rule, "the arm ran out of money because it is expensive" (a cause), any imputed value |
| P-g. Segments of a line differ on a setting | "Exploratory, not evidence: <line> ran in <k> segments that differ in <settings>; its figures are given per segment, and the segment difference is not attributed to <setting> alone, since time and order changed with it." | a line-level mean, median, maximum or rate; "key 5 was slower/cheaper", any key or build effect |
| P-h. Primary and sensitivity rows disagree in pattern (for example one includes 0 and one does not) | "Exploratory, not evidence: the primary analysis <pattern> while the registered sensitivity row <pattern>; the difference comes from <the cells the sensitivity rule touches>, and the registered primary alone carries the verdict." | choosing the sensitivity row as the result, "the real effect is" |
| P-i. Wrong-model (provenance) cells present | "Exploratory, not evidence: <k> cells were answered by a model other than the pinned one; their <pairs or blocks> are excluded and listed." | counting them as model outcomes of the pinned model |
| P-j. All planned units complete, no class 3-7 cells | "Exploratory, not evidence: all <n> planned <units> finished; no cell fell in classes 3-7." | reading completeness as evidence for any arm |

Sources: P-a to P-d `lanes/t1-t2-analysis-plan.md` T2-R8 ("[0, 0] does not exclude 0") and `docs/lab/paper/v2/rp031-report-v2.md`
section 1; P-e `lanes/t1-t2-analysis-plan.md` T1-R13, `docs/lab/research-review-audit/t1b-protocol.md` section 7, `b95/rr-plan.md`
section 4 (no minimum n is named in any of them); P-f `docs/lab/paper/v2/rc1-limitations-draft.md` L6,
`docs/lab/research-review-audit/rp-031/fill-record-deviation-001.md` R-2; P-g `lanes/exploratory-closeouts-deviation-002.md`
section 1.5; P-h `lanes/t1-t2-analysis-plan-deviation-001.md` 210-1 and `lanes/t1-t2-analysis-plan-deviation-002.md` 002-1;
P-i `lanes/t1-t2-analysis-plan-deviation-003.md` 003-1; P-j `lanes/exploratory-closeouts-deviation-001.md` L-6.

## 4. Lane tables

### 4.1 RP-031 and the paid evidence supplement (stage 2): registered contrasts C vs A, C vs B, C vs D (T4)

Registered: one-sided exact Wilcoxon, alternative "C greater", Holm over m = 3 on the ITT rows; HL shift with a 95%
two-sided bootstrap interval; achieved MDE; per-protocol (PP) as sensitivity with no Holm. Reported as exploratory.
Source: `docs/lab/paper/v2/rp031-report-v2.md` sections 1, 2 and 5 steps 12-13, table T4.

| Pattern | Sentence template | Never |
|---|---|---|
| Holm-adjusted p < 0.05 (ITT) for C vs `<X>` | "Exploratory, not evidence: applied as registered, the test of arm C against arm <X> met the registered Holm threshold (Holm-adjusted one-sided p = <p>; HL shift <s>, 95% bootstrap interval <lo> to <hi>; <n> pairs, ITT). This suggests that, on these 30 development briefs and on the E63 rule, arm C's realised songs met more of the brief's checkable attributes than arm <X>'s; it moves no claim grade." | "significant" without the label, "the plan-first route is better/works", "better music", "C causes higher adherence", any claim for briefs outside P001-P030 |
| Holm-adjusted p >= 0.05 (ITT) | "Exploratory, not evidence: the test of arm C against arm <X> did not meet the registered Holm threshold (Holm-adjusted p = <p>; HL shift <s>, interval <lo> to <hi>; achieved MDE d = <d>; <n> pairs); the arms are not distinguishable at this n." | "no difference", "C does not help", "equivalent", "C fails" |
| HL interval lies wholly below 0 (comparator higher) | "Exploratory, not evidence: the HL shift of C minus <X> and its interval lie below 0 (<s>; <lo> to <hi>), which is compatible with arm <X>'s per-brief adherence exceeding arm C's on these briefs. The registered one-sided test does not test this direction, and no p value is given for it." | a p value for the reverse direction, "C is worse", "harms" |
| ITT and PP rows differ in pattern | P-h, plus: "Table T4b lists <k> pairs holding a zero that is not a model outcome; under the registered ITT rule they count 0, and the PP row is the only view without them. The blocks were planned A+B, D, C, then C2 and the variance block; if stops fell near the end they fell on arm C first, which would bias ITT against C (unless operational reruns under `docs/lab/paper/v2/rc1-operational-rules.md` §2-§4 changed the order; Limitations L7)." | treating PP as the result; "after correcting for missing cells, C wins" |
| Funds or cap truncation left arm C (or any arm) short | P-f, citing T2b and T4b by count. | imputing the missing cells, any "true" adherence for arm C |
| Fewer than 30 pairs in a contrast | P-e with planned n = 30. | inventing a minimum |
| Many ties (W statistic and MDE) | "Exploratory, not evidence: adherence takes few values, so ties lower the test's power; the achieved MDE is d = <d>." | reading a tie-driven null as "no difference" |
| Arm B's cells end at its registered tool limit | "Exploratory, not evidence: arm B measures the registered limit `--tool-iterations 2`, not tool use in general." | any statement about tool use in general from arm B |

Other RP-031 tables (descriptive, no tests):

| Table and pattern | Sentence template | Never | Source |
|---|---|---|---|
| T3b recount differs from the primary | "Exploratory, not evidence: with the key verdict set to not met on empty or flat realised notes, <arm>'s adherence was <v> against <v> on the registered rule (<k> such cells); the gap is the size of the empty-notes issue in that arm. The registered rule stays primary." | replacing the primary with T3b | `docs/lab/paper/v2/rp031-report-v2.md` section 5 step 9 and section 9 item 11; `docs/lab/paper/v2/rc1-limitations-draft.md` L3 |
| T5 (C2 - C) | "Exploratory, not evidence: a second arm C sample differed from the first by a median of <m> (range <min> to <max>) over <n> briefs; validity differed on <k> briefs." This describes run-to-run spread on the same route. | a test, a p value, "C is (un)stable", "reliable" | section 5 step 14 |
| T6 (variance block) | "Exploratory, not evidence: across four arm A samples, the median per-brief range was <r> and the median per-brief SD <sd>." | an ICC, a test, "test-retest reliability is high/low" | section 5 step 15, ruling c0727899d |
| T7 per brief, effect on some briefs only | "Exploratory, not evidence: the per-brief table shows the pattern brief by brief; it belongs to these 30 briefs." | naming brief types or genres where the route "works", any subgroup test | `docs/lab/paper/v2/rc1-limitations-draft.md` L4 |
| T7 truncated role answers | "Exploratory, not evidence: <k> arm C role results stopped at max_tokens; the cell keeps what the route produced (ruling fcb838c67)." | excluding or re-scoring those cells | section 5 step 9 |
| Cost per arm (T1 table, section 7) | "Exploratory, not evidence: median billed cost per cell for arm <X> was <c> USD (range <min> to <max>), on the frozen build, as a design input for the next study." | cost-effectiveness claims, "C is worth the money" | section 5 step 16 |

### 4.2 RR-1 (replication of T1, seeds 31 and 32)

Registered: tools minus direct, 90% paired Newcombe method 10 (method 8 beside it); the only verdict is "T1 replicated"
when the 90% lower bound is above 0, otherwise "not replicated". RR-1 deliberately repeats a seen result.
Source: `docs/lab/research-review-audit/rr-replication-protocol.md` section 4; `b95/rr-plan.md` sections 3-4.

| Pattern | Sentence template | Never |
|---|---|---|
| Lower bound > 0 | "Exploratory, not evidence: RR-1's verdict is \"T1 replicated\" (<est>, 90% method 10 interval <lo> to <hi>, <n> pairs). This means the T1 contrast repeated on new seed labels on the same host, model, briefs and team; it is not independent replication." | "independently replicated", "confirmed", "proven", any p value, any entry into the Holm family |
| Lower bound <= 0 | "Exploratory, not evidence: RR-1's verdict is \"not replicated\" (<est>, interval <lo> to <hi>, <n> pairs); on these new seed labels the contrast is not distinguishable from 0 at this n by the registered criterion." | "T1 was wrong", "refuted", "the earlier result was a fluke" |
| Methods 10 and 8 differ on the criterion | "Exploratory, not evidence: the registered method 10 gives <verdict>; method 8, shown as sensitivity, gives <other>. Method 10 decides." | choosing method 8 |
| Cut inside RR-1b, or RR-1a only | P-e: "the criterion is applied over <n> complete pairs, with the cut reported". | extrapolating to the 60 planned pairs |
| Pooled T1 + RR-1 view | "Exploratory, not evidence: a pooled view over seeds 2, 3, 31 and 32, descriptive only and without a verdict, gives <est> (<lo> to <hi>)." | a verdict from the pooled row, calling the pooled row the result |

### 4.3 RR-2..RR-5 (arm samples) and P3 (RR-6+)

Registered: sensitivity rows beside RC1's own; the variance statistic with and without the RR samples; RC1's arm
contrasts recomputed descriptively; no tests, no p values, nothing in the Holm family. P3 is "RR-6+, added after RR
started", never pooled into RR's criterion; a pooled view only as one labelled sensitivity row.
Source: `docs/lab/research-review-audit/rr-replication-protocol.md` section 4; `b95/rr-plan.md` section 3;
`docs/lab/research-review-audit/surplus-options/p3-rr-more-seeds.md`.

| Pattern | Sentence template | Never |
|---|---|---|
| Recomputed contrast agrees in sign with RC1's | "Exploratory, not evidence: with the RR samples added, the descriptive contrast <C minus X> was <est>, beside RC1's registered <est>; the added samples were balanced and outcome-blind, but added after the registered study, and drift over time is confounded with sample number." | "RR confirms RC1", a test or p value, replacing RC1's row |
| Recomputed contrast differs in sign or size | Same template; add "The registered RC1 row stays the reported result." | "RC1 was wrong", choosing the RR row |
| Variance statistic changes with RR samples | "Exploratory, not evidence: the median per-brief SD was <a> without and <b> with the RR samples." | reliability judgements |
| P3 rows | Same as RR-2..RR-5, labelled "RR-6+, added after RR started". | pooling P3 into RR-1's criterion |

### 4.4 T1b (tool-iteration limit 12 vs 6, frozen build)

Registered: medium pairs (L1-L4) decide; @12 minus @6 acceptance, 90% Newcombe method 10; rules (a) loop limit, (b) not
worse (lower bound > -0.05), (c) cost (<= 1.25 x); verdict sentences fixed; high pairs (L5-L6) a replicate only.
Source: `docs/lab/research-review-audit/t1b-protocol.md` sections 5-7; `b95/t1b-plan.md` sections 3-6;
`lanes/exploratory-closeouts.md` section 1b.

| Pattern | Sentence template | Never |
|---|---|---|
| All three rules hold | "Exploratory, not evidence: by the frozen rules, T1b's verdict is \"12 supports a default change\" (<est>, interval <lo> to <hi>, <n> medium pairs)." Add, if the high replicate's point estimate is < 0: "and \"not supported at high effort\"; the default stays 6." | "12 is better", "the product should switch to 12" beyond the verdict, any reading of the high pairs as a rule |
| (a) fails | "Exploratory, not evidence: T1b's verdict is \"12 still binding\" (<k> of <n> medium @12 cells ended in `tool.loop_limit`)." | "more iterations would fix it", any limit above 12 |
| (a) holds, (b) or (c) fails | "Exploratory, not evidence: T1b's verdict is \"no gain per USD shown at 12\"." If only (c) fails: "\"12 not cost-effective; 9 untested\"." | any statement about limit 9 |
| Not estimable | "Exploratory, not evidence: T1b's verdict is \"not estimable at 12\" (<reason>)." | an estimate |
| Interval includes 0 / excludes 0 | P-c / P-a, P-b on the medium pairs only. | pooling medium and high pairs |
| Study cut | P-e with "pairs per effort" stated. | |

### 4.5 T1 (bench tool budget, tools at 6 vs direct, frozen build)

Registered: tools minus direct acceptance over complete (prompt, seed) pairs, 90% method 10, method 8 beside; rules
(a)-(c) with the verdict sentences of T1-R10 and the zero-accepted rule 210-2; sensitivity counts class 3 and
refused-before-answer class 7 cells as not accepted. T1 had run before RR-1 was designed.
Source: `lanes/t1-t2-analysis-plan.md` section 3; `lanes/t1-t2-analysis-plan-deviation-001.md` 210-2;
`lanes/t1-t2-analysis-plan-deviation-002.md` 002-2, 002-3; `lanes/t1-t2-analysis-plan-deviation-003.md` 003-1.

| Pattern | Sentence template | Never |
|---|---|---|
| All three rules hold | "Exploratory, not evidence: T1's verdict (T1-R10) is \"the validator tool loop pays at limit 6 on this task\" (<est>, 90% interval <lo> to <hi>, <n> pairs)." | "tools work", "tool use improves plans", any claim beyond "this task" |
| (a) fails | "Exploratory, not evidence: T1's verdict is \"limit 6 still binding\"." | |
| (a) holds, (b) or (c) fails, or (c) undefined | "Exploratory, not evidence: T1's verdict is \"no benefit per USD shown at limit 6\"." | "tools do not help" |
| Primary and T1-R11 sensitivity disagree | P-h. | |
| Wrong-model cells | P-i ("wrong-model (provenance) cells: <k>"). | |
| Differences from the working note | "Exploratory, not evidence: <k> differences from the earlier working note are listed in T1.6; this report's registered rules govern." | citing the working note's figures as the result |

### 4.6 T2 (role tokens 400 vs 1500 by role turns 4 vs 8, unfrozen build 8555d5e46)

Registered: tokens estimand and two turns estimands with a 90% percentile bootstrap over complete blocks; T2-R9 and
T2-R10; the four verdict sentences of T2-R17; every sentence preceded by the T2 label.
Source: `lanes/t1-t2-analysis-plan.md` section 4; `lanes/t1-t2-analysis-plan-deviation-001.md` 210-4, 210-5.

| Pattern | Sentence template | Never |
|---|---|---|
| Any of the four verdict cells | "Exploratory, not evidence: unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence: T2's verdict (T2-R17) is \"<one of the four sentences, word for word>\"." | dropping "on this task", "the product should use 1500 / 8", applying to the frozen build |
| Tokens estimand undefined | "... \"<does-not-hold sentence>\" (tokens effect undefined)." | an estimate |
| Turns intervals split (one excludes 0, one does not) | "Exploratory, not evidence: the loop-limit interval <pattern> and the approvals interval <pattern>; T2-R10 needs both, so the turns rule does not hold." | reporting one half as "8 turns helped" |
| Fewer than 24 complete blocks | P-e with planned n = 24 blocks; state the tolerance floor(2n/24) used. | |
| A4 counts non-zero in the 400 cells | "Exploratory, not evidence: <k> `budget.tokens` refusals or reduced caps occurred in the 400 cells at session total 32768." | reading them as model failures beyond T2-R3 |

### 4.7 Lane O: F vs O (cross-build, registered primary) and O vs O-min (pilot)

Registered: paired completion over (brief, seed), O minus F and O minus O-min, 90% method 10 with method 8 beside;
two separate contrasts, never a three-way test, never pooled; no decision threshold or verdict sentence is fixed.
Source: `b95/o-plan.md` sections 1, 3, 6; `lanes/exploratory-closeouts.md` section 2.

| Pattern | Sentence template | Never |
|---|---|---|
| F vs O interval excludes 0 (either way) | "Exploratory, not evidence: on <n> brief-seed pairs, completion of the optimised build with O's settings minus the frozen M3 batch was <est> (90% interval <lo> to <hi>). Build, settings, run time and key differ together between F and O, and F ran earlier, so the difference is compatible with any of them and is not attributed to the build alone." | "the optimisation improved completion", "the new build is better", any single cause |
| F vs O interval includes 0 | P-c with the same build-settings-time caveat. | "the optimisation did nothing" |
| O vs O-min interval excludes or includes 0 | "Exploratory, not evidence (exploratory tools-off pilot on development briefs): completion with role tools minus without was <est> (<lo> to <hi>, <n> pairs)." then P-a/P-b/P-c wording. | "tools are needed/unnecessary", any reading as a confirmatory test |
| O-min short through "cap priority for O" | P-f, naming "cap priority for O" as the reason; F vs O is untouched. | reading the skipped pairs as O-min failures |
| rc 3 counts | "k of n rows sent, per arm", "as a property of O's arm settings". | a rate, a model property |
| Contention with frozen lines | "Exploratory, not evidence: lane O ran beside the frozen lines on the same host; contention is a disclosed limit." | |

### 4.8 P2 (O extension) and the O + P2 row

Source: `lanes/exploratory-closeouts.md` section 5; `lanes/p2-check-key5-release.md` A3;
`lanes/exploratory-closeouts-deviation-001.md` L-2; `lanes/exploratory-closeouts-deviation-002.md` section 1.5.

| Pattern | Sentence template | Never |
|---|---|---|
| O vs O-min within P2 | As 4.7's pilot row, labelled "O-ext, added after O started". | pooling into O's primary; "F vs O" wording (P2 has no F arm) |
| O + P2 row computed | "Exploratory, not evidence: O + P2 pooled sensitivity row: <arm> <k> of <n> rows sent ended rc 0 ...; billed <usd> USD." Counts and USD only. | a rate, percentage or test on the pooled row; more than one pooled row |
| O + P2 row not computed (settings differ) | "Exploratory, not evidence: the O + P2 row was not computed (settings differ: <names>)." | forming it by hand |
| Censored rows | "Exploratory, not evidence: <k> rows were stopped by the cap and are reported as censored, not as arm failures; their pairs are left out of the descriptive figures." | rerun estimates, imputed outcomes |

### 4.9 P5, P1 and the production batches (no comparison allowed or descriptive only)

| Lane and pattern | Sentence template | Never | Source |
|---|---|---|---|
| P5, any | "Exploratory, not evidence: P5's per-song token and cost distributions (<figures>) are pricing input for the next study only; costs from the optimised build, not frozen-build costs." | comparing the two arms, any musical metric, pooling, using P5 to tune anything | `lanes/exploratory-closeouts.md` section 4; `lanes/p5-check.md` section 1 |
| P1, any | "P1 scale reference, exploratory, not evidence, optimised build 65bcd68d7 + p1-stream patch: <field> per segment P1-a / P1-b." | a rate, mean, median or maximum across P1-a and P1-b, "the raise reduced failures", any comparison with another lane | `lanes/p1-scale-reference-fields.md`; `lanes/p1-scale-reference-fields-deviation-002.md` |
| Production-batch halves differ | "Exploratory, not evidence: the two build halves of the production batches differed descriptively (<figures>); build, time and order move together." | a test, a build effect | `docs/lab/research-review-audit/midi-lane-studies-protocol.md` section 4 |

### 4.10 Closeouts (process facts only)

| Pattern | Sentence template | Never | Source |
|---|---|---|---|
| Any closeout figure | One of the allowed descriptive sentences of the lane's closeout section, prefixed "Exploratory, not evidence: ". | a musical metric, a comparison between lanes, reading an rc 3 class as a model property | `lanes/exploratory-closeouts.md` common rules and sections 1-6 |
| Tail alarm (> 6.00 USD) | "Exploratory, not evidence: <k> cells passed the 6.00 USD tail alarm; the lane paused until GO at <time> EST; a pause is not a stop." | "runaway cost", "too expensive" | same, common rules |
| Truncated role answers | "... includes offline fallback parts where roles were truncated (<n> truncated role answers)." | reclassifying those rows | same |

## 5. Operational pauses, refusals and reruns

| Event | Sentence template | Never | Source |
|---|---|---|---|
| Spend refusal, rerun on the lane's next approved key | "Exploratory, not evidence: <k> cells were refused for spend and were rerun as the same cells (attempt 2) on key <k>; attempt 1 is listed and unscored." | "failed", "retried until it worked", counting attempt 1 as an outcome | `docs/lab/paper/v2/rc1-operational-rules.md` §3 and §5; `lanes/exploratory-closeouts.md` common rules |
| Spend refusal on the lane's last key | "<k> cells were not run (funds)." | "the model refused" | `docs/lab/paper/v2/rc1-operational-rules.md` §3; `lanes/exploratory-closeouts-deviation-001.md` section 1.2 class 3 |
| Same-key rerun without a dated fix note | As `lanes/exploratory-closeouts-deviation-003.md` n-3 rules (plan section 5 row 1 governs for T1 and T2; elsewhere class 4 "rerun without a dated fix note"). | | `lanes/exploratory-closeouts-deviation-002.md` section 1.7; deviation 003 n-3 |
| Refusal after the model answered, or uncertain dispatch | "<k> cells stopped mid-cell and were never resent." | any estimate of their outcome | deviation 001 section 1.2 class 6 (the exceptions: the operational reruns of `docs/lab/paper/v2/rc1-operational-rules.md` §2 and §3) |
| 429 rate limit | "Rate limits (429) caused pauses only; no key switch and no resend." | calling a 429 a refusal or rerun | `lanes/exploratory-closeouts.md` common rules |
| Operational pause | The closeout's own line, quoted: "operational pause: <reason> <stop> to <resume> EST". | "outage", "failure", reading the pause as a result, any time subtracted from a measure | `docs/lab/paper/v2/rc1-operational-rules.md` §1; `lanes/fill-runbook.md` section 3.4 |
| Cells cancelled by a host reboot | "<k> cells were cancelled by the host reboot; <k> were rerun as attempt 2 and ran later than planned, <k> kept attempt 1 as the record, and <k> were not run (funds)." | scoring a non-record attempt | `docs/lab/paper/v2/rc1-operational-rules.md` §2 and §5; `lanes/fill-runbook.md` section 3.4 |
| Many operational attempts in one line | "Exploratory, not evidence: <line>'s order and timing differ more from the plan than other lines; time-of-day and key effects cannot be separated from the arm." | | `docs/lab/paper/v2/rc1-limitations-draft.md` L8, L10 |
| Booked above billed | "Booked worst cases exceed billed spend by design; billed USD is the figure." Unreconciled gaps: "unreconciled, under review". | a gap written as 0 | `lanes/exploratory-closeouts.md` common rules |

## 6. Forbidden words and phrases in the Discussion (all lanes)

"shows", "proves", "demonstrates", "establishes", "confirms" (except quoting a registered verdict), "significant" or
"significantly" (use "met the registered threshold"), "better", "worse", "improved", "improves", "caused", "because of <arm or setting>" (a cause),
"reduced failures by", "the model can", "the model cannot", "effective", "works", "no difference", "no effect",
"equivalent", "trend", "borderline", "almost significant", "quality", "musical" (as a judgement), "sounds", "listeners",
"preferred", "generalises", "in general", "for all briefs", any figure pooled across lanes, segments or builds outside
G5, any figure without a trace in a filled report, and anything about the sealed holdout.
Sources: `lanes/exploratory-closeouts.md` common forbidden wording; `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`
section 6; G2, G7, G8, G10, G12 above.

Where a counterargument in `docs/lab/paper/counterarguments.md` bears on a reading (C01 plan-first against LLM-only,
C06 check-driven loops, C12 spend against completion, C13 and C17 metric validity, C20 reproducibility of model
outputs), the Discussion names it beside the reading and does not argue it away with RC1 figures.

## 7. What this file does not do

- It states no result, count, spend, time or expected direction.
- It adds no test, threshold, minimum n, subgroup or pooled figure.
- It changes no registered rule; a conflict is resolved by the cited file.

## Consistency fixes round 2 (2026-12-11)

From the "Re-check" section of `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only. The
operational rules now have one home, `docs/lab/paper/v2/rc1-operational-rules.md`; where the check proposed other
wording for them, that file governs instead.

- N-1: section 4.1 heading "RP-031 and the paid evidence supplement (stage 2)".
- R-N3: the pooled T1 + RR-1 view and P3's pooled view are kept, because the Methods-cited plans define them
  (`rr-replication-protocol.md` section 4 and amendment C2; `b95/rr-plan.md` section 3; `p3-rr-more-seeds.md`,
  "Reported"); G5 now cites those files and Methods sections 4.2 and 5, which state the same two views.
- R-N5: G3 points to the ITT line in the rules file; P-f's "(they fall late in the window)" is now the slot
  "(<where they fall>)"; the ITT and PP row's arm-order sentence is conditional and planned, not a run fact; the class 6
  row names its exceptions.
- R-N1, R-N2: section 5's reboot, pause and spend-refusal rows now cite the rules file and state no rule of their own;
  the pause template is the rules file's line; "pause time is not in any wall time" and "attempt 2, which is the record
  attempt" removed.
- R-N11: glossary pointer added to the opening, with a pointer to the rules file.
- Exposure note for this round: the writer of this round saw, in `b95/rr-plan.md` section 3, the line quoting T1's
  estimate that section 0 already discloses; it is not stated or used.
