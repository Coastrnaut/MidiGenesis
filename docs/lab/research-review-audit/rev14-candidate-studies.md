# REV-14: candidate-studies register for the 400 USD study

Status: DRAFT register, research lead, 2026-12-09. It closes the REV-14 register item in
[rev18-reconciliation.md](rev18-reconciliation.md) (row REV-14; section 9, priorities 7-1 to 7-7). It is a question
register, not a protocol. The protocol for the owner's primary is
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md). Nothing here is registered, approved or
funded. No RC1 outcome was read to write it.

Inputs: the Round 8 plan §2.3 and §8 (P01-P04)
([round8-master-plan.md](../engineering/rounds/round8/round8-master-plan.md)); the review's priorities and REV-14
row ([../research-review.md](../research-review.md) §7, C03-C06, C13); metric gaps
([rev12-metric-validity.md](rev12-metric-validity.md) §7); weak claims
([rev09-evidence-separation.md](rev09-evidence-separation.md) §3); the Round 7 sketches S1-S10
([../round7/study-draft.md](../round7/study-draft.md)). In the internal paper plan this file feeds
`paper/candidate-studies.md` ([rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md), row 9).

## 0. Rules for every candidate

- **Unit.** One brief (or one album). Seeds, repairs, replicates, tracks and MIDI files are nested. 400 run slots
  do not mean n = 400.
- **Data.** Fresh briefs, written and sealed outside engineering and research. RC1 tuning or holdout prompts are
  never evaluation data.
- **Endpoints.** Measured on realised notes by an independent oracle (Round 8 rules R1-R7), never by the product
  checker alone and never on declarations.
- **RC1.** Design rationale and conservative cost or variance inputs only. Never pooled. Never used to pick a
  question by its p value or by attractive songs.
- **Cap.** One hard cap of 400 USD covers every paid call. Local Qwen and offline arms cost 0 USD.
- **Power.** Paired, two-sided alpha 0.025 (Holm first step of 2), power 0.80, Wilcoxon efficiency 0.955
  (protocol draft §12): d_z 0.5 needs about 40 briefs, d_z 0.4 about 63, d_z 0.3 about 111. No confirmatory design
  runs below 60 briefs.

**Planning prices** (protocol draft §13; [../paper/v2/paid-supplement-draft.md](../paper/v2/paid-supplement-draft.md)
§3), recorded price x 2:

| Cell type | Recorded | Planning |
|---|---|---|
| One-shot MGL plan or scoped edit, at most 1 repair | 0.15 | 0.30 |
| Whole-song plan (writes every part) | about 0.30 | 0.60 |
| Plan with read-only MGL tools | 0.30 | 0.60 |
| Product `aisong` route (multi-role) | 0.53-1.60 | 3.20 |
| Direct notes (LLM writes every note; assumption, no recorded price) | none | 0.60-1.20 |

Worst-case reservation can be far above actual spend (tools arm: about 12.8 USD reserved per prompt, deviations.md
item 25). Every paid study must fit its worst case, or run in blocks that each fit.

## 1. Candidates

### CS-1. Scoped vs whole-song regeneration (OWNER'S CHOSEN PRIMARY)

- **Question.** When a user asks to change one part of a song, does scoped regeneration keep the rest intact and
  need fewer edits to reach an acceptable export than regenerating the whole song?
- **Why it matters.** It tests the product's distinct capability, scoped revision under locks (C06, C07). C07 is the
  weakest claim by direct evidence (rev09 §3). Review C06-R2 asks for exact note preservation, separate from proxy
  acceptance.
- **Arms and estimand.** S (scoped, locks enforced) vs W (whole-song, "keep everything else"); controls R0 and E0
  offline. Paired difference W - S in locked-material preservation P and edits needed E per brief (protocol §4-5).
- **Minimum n.** 60; target 100 (MDE d_z about 0.32); range 60-150 by the final-n rule.
- **Cost.** Without S-nolock: 0.90 per brief; n = 100 main 90 USD, pilot 9, replicates 27, so about 126 planned.
  With S-nolock (CS-2), 159 planned and 239 committed with the 80 USD reserve.
- **What RC1 can tell us.** That the workspace refuses plans touching locked material, the refusal and repair
  mechanics, and how much whole-song plans vary between samples. Cost per cell.
- **What RC1 cannot tell us.** The direction or size of S - W on fresh briefs. RC1 had no matched W arm.
- **Risks.** Ceiling: P under S is near 1 by construction, so H1 mostly measures W's loss (protocol §11). E is
  zero-inflated; ties cut power. E is a crude repair price, not editor effort. Scope checks may be too easy or too
  hard; inclusion rule 4 guards only one side.

### CS-2. Lock enforcement vs scope instruction only (mechanism ablation inside CS-1)

- **Question.** Is any S benefit due to the workspace locks, or only to telling the model the scope?
- **Why it matters.** Separates an engineering guarantee from a prompting effect (C07; review C04-R4, C06-R2).
- **Arms and estimand.** S vs S-nolock, same scoped request. Paired difference in E (protocol H3).
- **Minimum n.** Shares CS-1's briefs; 60.
- **Cost.** Marginal 0.30 per brief: 18-45 USD at n 60-150 (30 at n = 100), plus 3 in the pilot.
- **What RC1 can tell us.** Refusal rates and repair use under locks, as feasibility.
- **What RC1 cannot tell us.** How often an unlocked scoped plan drifts into locked material.
- **Risks.** If the model rarely touches locked material, S = S-nolock and the arm is uninformative. It is the
  first arm dropped under the final-n rule.

### CS-3. Plan-first (MGL + engines) vs direct notes

- **Question.** Do briefs meet more independent explicit constraints when the LLM writes an MGL plan that the
  engines realise than when it writes notes directly?
- **Why it matters.** The core hybrid claim (C01, C03; review §7 item 1; Round 7 S1). C03 is among the five weakest
  claims (rev09 §3). The paid supplement does not test direct notes.
- **Arms and estimand.** (a) direct notes (note JSON or ABC, own validator), (b) MGL plan realised offline,
  (c) engines only from the parsed brief (0 USD). Equal repair allowance (1). Paired difference (b) - (a) in the
  share of brief constraints met on realised notes, intention to treat.
- **Minimum n.** 60 (d_z about 0.4); 100 for d_z 0.3 at reduced power.
- **Cost.** 1.20-1.80 per brief; n 60-100 gives 72-180 USD, plus a 12-18 USD pilot.
- **What RC1 can tell us.** Cost and failure classes of whole-song MGL plans; plan-to-plan variance.
- **What RC1 cannot tell us.** Anything about direct notes. RC1 had no such arm.
- **Risks.** Needs new engineering (direct-notes arm and validator). Representation capability differs (output
  length, truncation, token limits); matching policy must be fixed in advance. The constraint set may favour the
  representation the engines encode.

### CS-4. Plan vs seed vs engine contribution

- **Question.** How much of the note-level variation comes from the plan, how much from the seed, and how much from
  the engine family? Do meaningful plan changes move the targeted notes and leave the rest unchanged?
- **Why it matters.** Breaks the C01/C03/C20 circularity (review §3 and C03-R2, R4; Round 7 S4). Earlier records
  show inert constructs (79 of 183 replayed plans), engines that ignore chord context and parser fallback.
- **Arms and estimand.** Factorial on each brief: one plan at N seeds; semantic plan variants and inert variants at
  the same seeds; engine-family strata. Estimands: variance share of note-event distance by source (precision
  target, no test); target response and off-target invariance per variant.
- **Minimum n.** 40 briefs for a precision target; seed-independent engines reported as their own stratum.
- **Cost.** 0-40 USD: 0 if plans come from the fixed brief grammar; about 0.60 per brief if an LLM writes the base
  plan and one semantic variant.
- **What RC1 can tell us.** Which engines are seed-independent; fallback rates; duplicate realisations.
- **What RC1 cannot tell us.** Variance shares on fresh briefs.
- **Risks.** The distance measure itself needs validation (CS-8). Grammar-written plans may not look like model
  plans. Seeds must not be counted as songs.

### CS-5. Located repair vs equal-budget resampling

- **Question.** After a failed plan, does one located repair fix more hidden-oracle constraints than a generic
  repair or a fresh sample at equal cost?
- **Why it matters.** C06 (review C06-R1, R3, R4; Round 7 S5). It is the E29 follow-up; E29's seed-independent ties
  may make the registered contrast uninformative.
- **Arms and estimand.** From the same failed initial plan: located repair, generic repair, best-of-2 resample
  (matched USD), no revision. Paired difference located - resample in the share of oracle constraints met, ITT.
  The oracle is hidden from the reviser.
- **Minimum n.** 60 eligible briefs (initial plan fails at least one check), screened by a rule fixed in advance.
- **Cost.** 0.30 screening per brief plus 0.90 per eligible brief. At 30-60% eligibility: 84-114 USD, plus a
  10 USD pilot.
- **What RC1 can tell us.** Initial failure rates and repair use; tie rates; cost per repair.
- **What RC1 cannot tell us.** Whether located repair beats resampling.
- **Risks.** Eligibility depends on the initial plan, so attrition is uncertain. High tie rates make it
  McNemar-like (n grows fast: discordant 0.20/0.10 needs about 180). Generic vs located prompts differ in length.

### CS-6. Tool grounding: no tools vs supplied facts vs interactive tools

- **Question.** Do read-only tools help the model locate planted musical faults better than no tools, or than the
  same facts pasted into the prompt?
- **Why it matters.** C05 (review C05-R1, R3; Round 7 S3). The contribution is measured fault localisation, not
  "tools make better music".
- **Arms and estimand.** No tools, facts supplied, interactive tools; random and heuristic locators offline.
  Unit brief x planted fault, clustered by brief. Paired difference tools - no tools in correct located diagnoses
  against planted truth, with valid twins for false flags.
- **Minimum n.** 60 briefs.
- **Cost.** About 1.20-1.35 per brief; n = 60 gives 72-81 USD, n = 100 120-135, plus a 12 USD pilot. Worst-case
  reservation forces blocks.
- **What RC1 can tell us.** Tool-call counts and cost per tools cell; reservation vs spend.
- **What RC1 cannot tell us.** Localisation accuracy on planted faults; RC1's E47 used a deterministic checker,
  not a live model.
- **Risks.** "Facts supplied" may match tools, leaving only an information effect. Planted faults may be
  unrealistic. Tool and no-tool arms differ in call count; must be matched or disclosed.

### CS-7. Roles vs single agent at matched budget

- **Question.** Do coordinated role agents reduce cross-track constraint errors compared with one agent following
  the same role partition at the same token budget?
- **Why it matters.** C04 (review §7 item 3: "the missing key comparison"; Round 7 S2). Currently grade and tested
  construct differ.
- **Arms and estimand.** Single generalist, coordinated roles, independent serial roles. Paired difference in
  cross-track errors per song, matched on tokens.
- **Minimum n.** 60 for a confirmatory test; 15-20 for precision only.
- **Cost.** About 7-8 USD per brief on the `aisong` route: n = 60 is 420-480 USD (over the cap); precision-only
  at n = 15-20 is 110-160 USD.
- **What RC1 can tell us.** `aisong` cost per song and failure modes.
- **What RC1 cannot tell us.** Any matched single-agent comparison.
- **Risks.** Over the cap at a useful n. Token matching is not compute matching (C04-R2). Needs per-role budget
  accounting.

### CS-8. Metric validity with an independent oracle (measurement study)

- **Question.** Which metrics respond to their stated construct, stay invariant where declared, and agree with an
  independent oracle on material the system did not write?
- **Why it matters.** Every other study depends on it (Round 7 S6; review §7 item 5; C13). REV-12 gaps 1-3, 5 and 6:
  about 116 of 124 metrics have no sensitivity evidence, no outside material, format dependence, two melody-line
  rules, weak gaming tests.
- **Arms and estimand.** Known-answer single-factor perturbations, null controls and valid twins; SMF round trip
  with role inference fixed; a stronger offline optimiser for gaming. Per metric: sensitivity, specificity,
  invariance, product/oracle agreement. Precision only.
- **Minimum n.** Per metric, enough planted cases for a stated interval half-width (for example 0.10 on
  agreement); outside material only public-domain or independently written.
- **Cost.** 0 USD (offline).
- **What RC1 can tell us.** Which metrics return unknown often; format-loss counts (E64).
- **What RC1 cannot tell us.** Validity on outside material; graded verdicts (E43 is held).
- **Risks.** Licensing of outside material (no copied music). Planted perturbations may be too broad (C13-R1).
  No listener link: every metric stays diagnostic.

### CS-9. MIDI interoperability and round trip with named tools

- **Question.** Do exports read back identically through independent parsers and named applications, and which
  events are lost?
- **Why it matters.** C08 is among the five weakest claims (rev09 §3); review §7 item 6 and C08-R1. REV-12 gap 3.
- **Arms and estimand.** Product export; independent oracle parser; automated import in named tools and versions.
  Share of songs with exact note-tuple round trip, with a full loss list.
- **Minimum n.** Precision target: 100 songs gives a 95% half-width near 0.10.
- **Cost.** 0 USD.
- **What RC1 can tell us.** Earlier exact-round-trip counts and overlap-class losses (X5).
- **What RC1 cannot tell us.** Behaviour in named third-party applications.
- **Risks.** Automating a DAW import may need licences; results are tool-version specific.

### CS-10. Workspace integrity under injected faults

- **Question.** Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should,
  accept legal edits, and recover every committed revision?
- **Why it matters.** C07 and C09 are the two weakest claims (rev09 §3); review C07-R3 asks for lock geometry,
  bypass routes and false refusals.
- **Arms and estimand.** Fault-injection matrix (crash before and after commit, stale revision, lock bypass via each
  command route, legal unlocked edits). Full false-refusal and false-acceptance table; recovery rate.
- **Minimum n.** Every cell of the fault matrix at least 30 times; precision target.
- **Cost.** 0 USD.
- **What RC1 can tell us.** Which refusals fired in real runs.
- **What RC1 cannot tell us.** Behaviour under faults that never occurred.
- **Risks.** Mostly an engineering test; limited scientific novelty. Not a security boundary (actor identity is
  host-derived).

## 2. Ranking by value per dollar

Value weighs: the claim or gap it closes, whether others depend on it, construct validity, and feasibility at the
cap. Paid cost is planning USD including pilot, excluding reserve. Zero-cost studies still need engineering time
and use no cap.

| Rank | Candidate | Paid USD (planning) | Value | Note |
|---|---|---|---|---|
| 1 | CS-8 metric validity, independent oracle | 0 | high | prerequisite for every endpoint |
| 2 | CS-4 plan vs seed vs engine | 0-40 | high | breaks the C01/C03 circularity cheaply |
| 3 | **CS-1 scoped vs whole-song (owner's primary)** | about 126 (159 with CS-2) | high | the paid primary; protocol drafted |
| 4 | CS-10 workspace integrity under faults | 0 | medium | weakest claims C07, C09 |
| 5 | CS-2 lock ablation (inside CS-1) | +18-45 | medium | mechanism; first to drop |
| 6 | CS-9 MIDI interoperability | 0 | medium | weak claim C08 |
| 7 | CS-3 plan-first vs direct notes | 85-200 | high | key hybrid question; needs a new arm |
| 8 | CS-5 located repair vs resampling | 95-125 | medium | tie and attrition risk |
| 9 | CS-6 tool grounding | 85-150 | medium | worst-case reservation forces blocks |
| 10 | CS-7 roles vs single agent | 110-160 (precision only) | medium | confirmatory n is over the cap |

**Budget fit.** CS-1 with CS-2 commits 239 USD (80 reserve), leaving about 161 USD. That headroom can do one of:
raise CS-1's n under its final-n rule; or fund one second paid study at n about 60 (CS-3, CS-5 or CS-6). It cannot
do both, and it cannot fund two second studies. This is an owner choice before the protocol is registered. A second
study gets its own Holm family and its own pilot stop. CS-8, CS-4 (grammar plans), CS-9 and CS-10 cost 0 USD and
fit beside any choice. CS-8 must finish before any paid study scores outcomes.

Against the §2.3 illustrative allocation (160 comparative, 100 robustness, 80 mechanism, 40 replication, 20
reserve): CS-1 alone uses about 390 paid slots. Robustness and replication slots move to the 0 USD studies
(CS-9, CS-10, Track A/B).

## 3. Rejected designs

| Design | Reason |
|---|---|
| Pooling RC1 with the new study, or using RC1 effects as confirmatory | Owner decision 2026-12-09 and Round 8 §2.3. RC1 is design rationale only. |
| Choosing questions by RC1 p values or attractive songs | Round 8 §2.3 forbids it; selection bias. |
| Reusing RC1 tuning or holdout prompts as evaluation briefs | Exposed, not fresh; overlap audit would fail. |
| Seeds, MIDI files or repair turns as independent units | Pseudo-replication; 400 files do not give n = 400. |
| Product metrics as primary endpoints without an independent oracle | Circular (review C13, R1-R7 oracle rules). |
| An LLM judge as the primary endpoint | Agreement is not truth (C06-R4); the judge can be gamed. |
| Human listening as a confirmatory primary | Volunteers and owner only, unpaid, likely underpowered; exploratory only (protocol §16). |
| Product `aisong` route as CS-1's W arm | 3-5x cost, n falls to 40-60, and route is confounded with scope. Kept as owner question 2 in the protocol. |
| CS-7 roles vs single agent as a confirmatory study | About 420-480 USD at n = 60; over the cap. Precision only at best. |
| Album study, shared plan vs independent song plans (review §7 item 7) | Unit is the album; about 45 USD per album pair on `aisong`, so n = 10 albums already exceeds the cap. Secondary, deferred. |
| A trained symbolic music model as comparator | Neural music models, training and distillation are out of scope; licensing. |
| Designs that need d_z 0.2 to show anything | About 250 briefs; not affordable. Report precise intervals instead. |
| Any confirmatory design under 60 briefs | Below the protocol floor; narrow scope or re-approve instead. |
| Comparison with commercial products or named artists' styles | No artist imitation; terms of service; not the product's question. |

## 4. Open items for P01-P04

1. Use of the 161 USD headroom: CS-1 n, or one of CS-3, CS-5, CS-6 (section 2).
2. Whether CS-4 uses grammar-written plans (0 USD) or LLM-written plans (about 24-36 USD).
3. Engineering needed before activation: the direct-notes arm and validator (CS-3), the fault-planting harness
   outside the agent's reach (CS-6, CS-8), matched per-role accounting (CS-7), best-of-N at equal budget (CS-5).
4. Recorded prices are from RC1-era routes. The pilot of each paid study measures the real worst case before n is
   fixed.
