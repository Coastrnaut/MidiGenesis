# Candidate studies for the 400 USD study

Status: DRAFT for the REV-16 consolidation. Research lead, 2026-12-09. This is file 9 of the 11 final research
documents planned in
[../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md)
(section 6.1, row 9). It is a question register, not a protocol. Nothing in it is registered, approved or funded.

Merged from:
- [rev14-candidate-studies.md](../research-review-audit/rev14-candidate-studies.md) (candidates, ranking, rejected
  designs);
- [rev14-new-study-protocol-draft.md](../research-review-audit/rev14-new-study-protocol-draft.md) (the CS-1 design
  and the owner's 11 questions);
- [rev10-fidelity-and-oracles.md](../research-review-audit/rev10-fidelity-and-oracles.md) and
  [rev10-round8-handoff.md](../research-review-audit/rev10-round8-handoff.md) (oracles, fidelity, controls,
  S-1..S-12, the pre-pilot list);
- [rev12-metric-validity.md](../research-review-audit/rev12-metric-validity.md) (metric gaps, section 7).

**About RC1.** RC1 means the exploratory runs on the release-candidate build. No RC1 result is stated or predicted
here. There are none yet. Where a candidate says "what RC1 contributes", it means design rationale only: feasibility,
mechanics, cost per cell and variance inputs for sensitivity rows. RC1 is never pooled with the new study, never used
as confirmatory evidence, and never used to pick a question by its p value or by attractive songs.

## 1. Rules for every candidate

- **Unit.** One brief (or one album). Seeds, repairs, replicates, tracks and MIDI files are nested inside it. 400 run
  slots do not mean n = 400.
- **Data.** Fresh briefs, written and sealed outside engineering and research. RC1 tuning or holdout prompts are
  never evaluation data.
- **Endpoints.** Measured on realised notes by an independent oracle (Round 8 oracle rules R1-R7), never by the
  product checker alone and never on declarations.
- **Cap.** One hard cap of 400 USD covers every paid call: pilots, retries and replicates. Local Qwen and offline arms
  cost 0 USD.
- **Power.** Paired, two-sided alpha 0.025 (Holm first step of 2), power 0.80, Wilcoxon efficiency 0.955. d_z 0.5
  needs about 40 briefs, d_z 0.4 about 63, d_z 0.3 about 111, d_z 0.2 about 249. No confirmatory design runs below
  60 briefs.
- **Human listening.** Volunteers and the owner only, unpaid, exploratory. Never a confirmatory primary.

**Planning prices** (recorded price x 2, USD per cell):

| Cell type | Recorded | Planning |
|---|---|---|
| One-shot MGL plan or scoped edit, at most 1 repair | 0.15 | 0.30 |
| Whole-song plan (writes every part) | about 0.30 | 0.60 |
| Plan with read-only MGL tools | 0.30 | 0.60 |
| Product `aisong` route (multi-role) | 0.53-1.60 | 3.20 |
| Direct notes (LLM writes every note; no recorded price) | none | 0.60-1.20 |

Worst-case reservation can be far above actual spend (the tools arm reserves about 12.8 USD per prompt). Every paid
study must fit its worst case, or run in blocks that each fit. The pilot of each paid study measures the real worst
case before n is fixed.

## 2. Oracle and fidelity prerequisites (S-1..S-12)

Owner placements (2026-12-09, relayed by the PM): MG-1102 = S-2 + S-7; MG-1103 = S-10; S-1 → MG-1037; S-3 → MG-1045;
S-4 → MG-1049 and MG-1050 (chord-at-bar check dropped); S-5 → MG-1047; S-8 → MG-1044 with MG-1078; S-6, S-9 and S-11 stay
with research. See rev10-round8-handoff.md.

The S-items come from the REV-10 handoff. They were designed for CS-1 (and CS-2, which shares its briefs). All are
0 USD. Engineering total about 27 h, research about 10 h. Round 8 rows are proposals; no MG id is allocated here.

| Item | What | Round 8 home | Owner |
|---|---|---|---|
| S-1 | O1 note-tuple layer on the SMF oracle: (track, pitch, onset, duration, velocity) at 480 PPQ; integer PPQ scaling with a defect flag; unclosed notes flagged; region by onset, half-open; channel not in the tuple | MG-1037, by amendment | engineering, separate author |
| S-2 | O2/O3 lock and edit-cost oracle: L, O, P, D_lock, R_scope, E, E_max, acceptable flag | new; consumer MG-1045 | engineering, separate author |
| S-3 | Product-side P, D_lock, E and round trip, same JSON fields, field-by-field compare | MG-1045, by amendment | engineering |
| S-4 | O5 scope-check oracle: key by a third documented profile method; range, density, program, bar count by counting; chord at bar only with an independent labeller | MG-1049 for key; rest new | engineering |
| S-5 | Exact McNemar in the stats oracle | MG-1047, if its spec names McNemar | engineering |
| S-6 | Hand-computed goldens (G01-G21, T1-T8, K1-K5, C1, McNemar cases) and the oracle spec review | none | research |
| S-7 | Goldens as pinned fixtures plus a mutation log (one planted wrong value per case) | new; SMF cases fit MG-1037 | engineering |
| S-8 | Per-arm fidelity fields (lock-table hash, request-template hash, endpoint host, provider-call count, output and base hashes, requested/pinned/served model) and a rules-file checker | MG-1044, by amendment | engineering |
| S-9 | Fidelity pass rules written into the protocol | none (P04-P06) | research |
| S-10 | Controls N1-N4 (negative) and P1-P3 (positive), expected values written first | new; consumer MG-1045; P1 needs MG-1059 | engineering + research |
| S-11 | Oracle-product acceptance rule written into the protocol; owner or P08 reviewer decides whether the primary uses oracle values | none | research; owner/P08 |
| S-12 | Chord-symbol decision: DECIDED option B by the owner (2026-12-09): no export change; the locked-chord count is product-only and labelled "not independently checked"; option A stays open only if research asks for the 400 USD study | decided | owner |

Known fixes before S-6 is handed over: G10 must use a division that does not divide 480 (for example 384), and G08
must state P = 1/2 beside D_lock = 1. The owner chose S-12 option B on 2026-12-09 (earlier provisional wording follows): option B, unless A lands as a versioned
export before P06.

**Acceptance rule (S-11, before any paid call).** Product and oracle reproduce every golden and control exactly.
Both catch every planted wrong value. `governance.oracle_independence` passes. On study data, integers agree exactly
and P is compared as numerator and denominator. Any disagreement is a finding, classed as product defect, oracle
defect or spec ambiguity. If it could change a primary result, the primary is reported both ways as "measurement not
agreed". Thresholds are never widened after a failure.

**Fidelity rule.** A fidelity failure never removes a cell from the intention-to-treat set. It is reported per arm,
and a per-protocol view drops it. A failure rate above 5% in any arm is named in the summary.

### 2.1 Pre-pilot list

Before the **paid pilot** (10 research-written dev briefs, after registration):
- S-1, S-2, S-3, S-4 (key and counting checks), S-6, S-7, S-8, S-10, and the S-12 decision must land;
- S-9 and S-11 must be in the registered protocol;
- S-5 must land before P06 freezes the analysis version. The pilot reads no P or E, so S-5 does not change pilot
  behaviour.

Before the **free native pilot** (master plan A5, nine-brief dev panel, before registration):
- S-1, S-2, S-3, S-6, S-7, and controls N1, N3 and P1 from S-10. P1 depends on MG-1059.
- S-8 and S-12 can follow: no provider is called and no chord secondary is scored there.

### 2.2 Arm names

The REV-14 protocol names arms S, W, S-nolock, R0, E0 and Q. The Round 8 master plan section 7.3 names B (basic
lock-and-replace), C (contextual), A (whole-song technical control) and optional D. The oracles do not depend on arm
names. The fidelity fields and controls do, so they are keyed on mechanisms (lock table, request template, endpoint,
provider-call count). The arm-to-rule map is fixed at P03/P06.

### 2.3 Metric gaps that bear on every candidate (REV-12 section 7)

1. Construct sensitivity is untested for about 116 of 124 metrics.
2. No outside reference material: every metric check so far used the system's own output.
3. Format dependence: chord-map, motif, planned-energy and role-dependent metrics lose or change input in SMF.
4. Declared-relation errors in the invariance table (for example accent_alignment's velocity tolerance).
5. Two melody-line rules in different metric families.
6. Gaming under strong optimisation is untested (only a weak random-mutation search so far).
7. Confidence is a sample-size ramp, not reliability.
8. No metric has listener evidence. Every metric stays diagnostic.

This is why the primary endpoints of the paid candidates are exact note-tuple counts and closed scope checks, not
product quality metrics.

## 3. The candidates

For S-items, CS-1 and CS-2 use the REV-10 handoff directly. For CS-3..CS-10 the S-items listed are this draft's
reading of which layers each design reuses. They need confirmation when a candidate is activated.

### CS-1. Scoped vs whole-song regeneration

**Status: PRIMARY (owner's choice, 2026-12-09).** Protocol drafted, not registered.

- **Question.** When a user asks to change one part of a song, does scoped regeneration keep the rest intact (Q1) and
  need fewer edits to reach an acceptable export (Q2) than regenerating the whole song?
- **Why.** It tests the product's distinct capability, scoped revision under locks (claims C06, C07). C07 is among the
  weakest claims by direct evidence.
- **Arms.** S (scoped plan; locks applied in the workspace; a plan touching locked material is refused with
  `ws.service.locked`; at most 1 repair). W (whole-song plan with "keep everything else the same"; no locks; at most
  1 repair). Controls R0 (base song unchanged) and E0 (engine regenerates only the scope, locks applied, no model),
  both 0 USD. Q-S and Q-W on local Qwen as a 0 USD secondary stratum. S-nolock is CS-2.
- **Unit and pairing.** One brief: description, base song realised offline at the brief seed, a change request for one
  scope (track, section or region), a lock set, and 2-4 closed scope checks. Every arm shares the base song, request
  text, seeds, model id and effort.
- **Endpoints.** P = |L ∩ O| / |L| (locked-material preservation, multiset of note tuples). E = D_lock + R_scope
  (edits needed), where D_lock = |L \ O| + |O \ L|, R_scope = 0 if all scope checks pass, else N_scope, and
  E_max = N_base + N_scope for an invalid or missing export. Acceptable export exactly when E = 0. Primary family:
  H1 on P and H2 on E, Holm m = 2, exact Wilcoxon on paired W - S, Hodges-Lehmann shifts with exact CIs.
- **n.** Target 100 briefs (MDE d_z about 0.32); range 60-150 by the final-n rule fixed before the pilot. 130 briefs
  written to allow for exclusions.
- **Cost.** Without S-nolock: 0.90 USD per brief; about 126 USD planned (main 90, pilot 9, replicates 27). With CS-2:
  159 planned, 239 committed with the 80 USD reserve, 161 USD headroom under the cap.
- **Oracle and fidelity prerequisites.** O1-O6 (all). S-1, S-2, S-3, S-4, S-6, S-7, S-8, S-10, S-12 before the paid
  pilot; S-9 and S-11 in the registered protocol; S-5 before P06.
- **What RC1 contributes (design rationale only).** Whether lock refusal and repair mechanics work as designed; how
  much whole-song plans can vary between samples, as a sensitivity row; cost per cell. RC1 had no matched W arm, so it
  says nothing about the direction or size of S - W.
- **Risks.** Ceiling: P under S is near 1 by construction, so H1 mostly measures W's loss; H2 carries the substantive
  question. E is zero-inflated and ties cut power. E is a crude repair price, not editor effort. Scope checks may be
  too easy or too hard; inclusion rule 4 guards only one side.

### CS-2. Lock enforcement vs scope instruction only

**Status: CANDIDATE, nested in CS-1 as its secondary H3.** First arm dropped under the final-n rule.

- **Question.** Is any S benefit due to the workspace locks, or only to telling the model the scope?
- **Why.** Separates an engineering guarantee from a prompting effect (C07).
- **Arms.** S vs S-nolock: the same scoped request bytes, locks not applied. Paired difference in E.
- **n.** Shares CS-1's briefs; at least 60.
- **Cost.** Marginal 0.30 USD per brief: 18-45 USD at n 60-150 (30 at n = 100), plus 3 in the pilot.
- **Oracle and fidelity prerequisites.** As CS-1. S-8 is the key check: the request-template hash must equal S's and
  the lock table must be empty, so only lock application differs.
- **What RC1 contributes.** Refusal rates and repair use under locks, as feasibility. Not how often an unlocked
  scoped plan drifts into locked material.
- **Risks.** If the model rarely touches locked material, S = S-nolock and the arm is uninformative.

### CS-3. Plan-first (MGL + engines) vs direct notes

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60, instead of raising CS-1's n.

- **Question.** Do briefs meet more independent explicit constraints when the LLM writes an MGL plan that the engines
  realise than when it writes notes directly?
- **Why.** The core hybrid claim (C01, C03). C03 is among the weakest claims. No earlier arm tests direct notes.
- **Arms.** (a) direct notes (note JSON or ABC with its own validator); (b) MGL plan realised offline; (c) engines only
  from the parsed brief (0 USD). Equal repair allowance (1). Paired difference (b) - (a) in the share of brief
  constraints met on realised notes, intention to treat.
- **n.** 60 (d_z about 0.4); 100 for d_z 0.3 at reduced power.
- **Cost.** 1.20-1.80 USD per brief: 72-180 USD at n 60-100, plus a 12-18 USD pilot (85-200 total).
- **Oracle and fidelity prerequisites.** S-1 (tuples for both representations), S-4 (constraint checks), S-5 and the
  stats oracle, S-6/S-7 style goldens for the direct-notes validator, S-8 (per-arm request and model fields). New
  engineering: the direct-notes arm and its validator.
- **What RC1 contributes.** Cost and failure classes of whole-song MGL plans; plan-to-plan variance. Nothing about
  direct notes, which RC1 did not run.
- **Risks.** Output length, truncation and token limits differ between representations; the matching policy must be
  fixed in advance. The constraint set may favour what the engines encode.

### CS-4. Plan vs seed vs engine contribution

**Status: CANDIDATE, 0 USD option recommended.** Ranked second by value per dollar.

- **Question.** How much note-level variation comes from the plan, the seed and the engine family? Do meaningful plan
  changes move the targeted notes and leave the rest unchanged?
- **Why.** Breaks the C01/C03/C20 circularity. Earlier offline audits recorded inert constructs, engines that ignore
  chord context and parser fallback.
- **Arms.** Factorial per brief: one plan at N seeds; semantic and inert plan variants at the same seeds; engine-family
  strata. Estimands: variance share of note-event distance by source (precision target, no test); target response
  and off-target invariance per variant.
- **n.** 40 briefs for a precision target. Seed-independent engines form their own stratum.
- **Cost.** 0 USD with grammar-written plans; about 0.60 USD per brief (24-36 USD) if an LLM writes the base plan and
  one variant. Open owner choice.
- **Oracle and fidelity prerequisites.** S-1 (note tuples and region rule for target vs off-target), S-6/S-7 style
  goldens for the distance measure, S-10 style null controls (same plan, same seed). The distance measure itself
  needs CS-8.
- **What RC1 contributes.** Which engines are seed-independent; fallback rates; duplicate realisations. Not variance
  shares on fresh briefs.
- **Risks.** Grammar-written plans may not look like model plans. Seeds must not be counted as songs.

### CS-5. Located repair vs equal-budget resampling

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60.

- **Question.** After a failed plan, does one located repair fix more hidden-oracle constraints than a generic repair
  or a fresh sample at equal cost?
- **Why.** Claim C06; the follow-up to E29, whose seed-independent ties may leave its registered contrast
  uninformative.
- **Arms.** From the same failed initial plan: located repair, generic repair, best-of-2 resample (matched USD), no
  revision. Paired difference located - resample in the share of oracle constraints met, intention to treat. The
  oracle is hidden from the reviser.
- **n.** 60 eligible briefs (initial plan fails at least one check), screened by a rule fixed in advance.
- **Cost.** 0.30 USD screening per brief plus 0.90 per eligible brief. At 30-60% eligibility: 84-114 USD, plus a
  10 USD pilot (95-125 total).
- **Oracle and fidelity prerequisites.** S-1, S-4 (hidden constraint checks), S-5 (exact McNemar, since ties are
  likely), S-6/S-7, S-8 (provider-call count and USD to prove equal budget). New engineering: best-of-N at equal
  budget.
- **What RC1 contributes.** Initial failure rates, repair use, tie rates and cost per repair, as feasibility. Not
  whether located repair beats resampling.
- **Risks.** Eligibility depends on the initial plan, so attrition is uncertain. High tie rates make it McNemar-like
  (discordant 0.20/0.10 needs about 180 briefs). Generic and located prompts differ in length.

### CS-6. Tool grounding: no tools vs supplied facts vs interactive tools

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60; worst-case reservation forces blocks.

- **Question.** Do read-only tools help the model locate planted musical faults better than no tools, or than the
  same facts pasted into the prompt?
- **Why.** Claim C05. The contribution is measured fault localisation, not "tools make better music".
- **Arms.** No tools, facts supplied, interactive tools; random and heuristic locators offline (0 USD). Unit is
  brief x planted fault, clustered by brief. Paired difference tools - no tools in correct located diagnoses against
  planted truth, with valid twins for false flags.
- **n.** 60 briefs.
- **Cost.** About 1.20-1.35 USD per brief: 72-81 USD at n = 60, 120-135 at n = 100, plus a 12 USD pilot (85-150
  total).
- **Oracle and fidelity prerequisites.** S-1, S-8 (tool-call count per cell, so the tools arm really offered and used
  tools), S-10 style planted faults with valid twins. New engineering: a fault-planting harness outside the agent's
  reach.
- **What RC1 contributes.** Tool-call counts, cost per tools cell, reservation vs spend. Not localisation accuracy on
  planted faults (RC1's E47 used a deterministic checker, not a live model).
- **Risks.** "Facts supplied" may match tools, leaving only an information effect. Planted faults may be
  unrealistic. Call counts differ between arms; they must be matched or disclosed.

### CS-7. Roles vs single agent at matched budget

**Status: CANDIDATE as a precision study only. Rejected as confirmatory** (over the cap).

- **Question.** Do coordinated role agents reduce cross-track constraint errors compared with one agent following the
  same role partition at the same token budget?
- **Why.** Claim C04; the review calls it the missing key comparison.
- **Arms.** Single generalist, coordinated roles, independent serial roles. Paired difference in cross-track errors
  per song, matched on tokens.
- **n.** 60 for a confirmatory test; 15-20 for precision only.
- **Cost.** About 7-8 USD per brief on the `aisong` route. n = 60 costs 420-480 USD (over the cap). Precision-only at
  n = 15-20 costs 110-160 USD.
- **Oracle and fidelity prerequisites.** S-1, S-4 (cross-track checks), S-8 (per-role provider calls and tokens). New
  engineering: matched per-role budget accounting.
- **What RC1 contributes.** `aisong` cost per song and failure modes. No matched single-agent comparison.
- **Risks.** Token matching is not compute matching. Over the cap at a useful n.

### CS-8. Metric validity with an independent oracle

**Status: CANDIDATE, 0 USD, prerequisite.** Ranked first by value per dollar. Must finish before any paid study scores
outcomes.

- **Question.** Which metrics respond to their stated construct, stay invariant where declared, and agree with an
  independent oracle on material the system did not write?
- **Why.** Every other study depends on it. It addresses REV-12 gaps 1-3, 5 and 6.
- **Arms.** Known-answer single-factor perturbations, null controls and valid twins; SMF round trip with role
  inference fixed; a stronger offline optimiser for gaming. Per metric: sensitivity, specificity, invariance,
  product/oracle agreement. Precision only.
- **n.** Per metric, enough planted cases for a stated interval half-width (for example 0.10 on agreement). Outside
  material only public-domain or independently written.
- **Cost.** 0 USD.
- **Oracle and fidelity prerequisites.** S-1 (format-independent tuples), S-4 (independent key and counting checks),
  S-6/S-7 (hand goldens and mutation log as the pattern for per-metric cases), S-12 (chord symbols, for chord-map
  metrics). New engineering: a fault-planting harness.
- **What RC1 contributes.** Which metrics often return unknown; format-loss counts (E64). Not validity on outside
  material; graded per-metric verdicts will not exist (E43 is held).
- **Risks.** Licensing of outside material (no copied music). Planted perturbations may be too broad. No listener
  link: every metric stays diagnostic.

### CS-9. MIDI interoperability and round trip with named tools

**Status: CANDIDATE, 0 USD.**

- **Question.** Do exports read back identically through independent parsers and named applications, and which
  events are lost?
- **Why.** Claim C08 is among the weakest; REV-12 gap 3.
- **Arms.** Product export; independent oracle parser; automated import in named tools and versions. Share of songs
  with exact note-tuple round trip, with a full loss list.
- **n.** 100 songs for a 95% half-width near 0.10.
- **Cost.** 0 USD.
- **Oracle and fidelity prerequisites.** S-1 (O1 tuples) and O4 (round-trip oracle); S-7 corrupt-file fixtures; S-12
  if chord symbols are exported.
- **What RC1 contributes.** Earlier exact-round-trip counts and overlap-class losses (X5) as rationale. Nothing about
  named third-party applications.
- **Risks.** Automating a DAW import may need licences. Results are tool-version specific.

### CS-10. Workspace integrity under injected faults

**Status: CANDIDATE, 0 USD.**

- **Question.** Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should, accept
  legal edits, and recover every committed revision?
- **Why.** C07 and C09 are the two weakest claims. The review asks for lock geometry, bypass routes and false
  refusals.
- **Arms.** Fault-injection matrix: crash before and after commit, stale revision, lock bypass via each command route,
  legal unlocked edits. Full false-refusal and false-acceptance table; recovery rate.
- **n.** Every cell of the fault matrix at least 30 times; precision target.
- **Cost.** 0 USD.
- **Oracle and fidelity prerequisites.** S-1 and S-2 (independent check that locked notes survived), S-8 (lock-table
  hash per attempt), S-10 style negative controls (planted lock violations).
- **What RC1 contributes.** Which refusals fired in real runs. Nothing about faults that never occurred.
- **Risks.** Mostly an engineering test with limited scientific novelty. Not a security boundary (actor identity is
  host-derived).

## 4. Summary table and ranking

Value weighs the claim or gap closed, whether others depend on it, construct validity and feasibility at the cap.
Paid USD is planning cost with pilot, without reserve.

| Rank | Candidate | Status | n | Paid USD | Main S-items |
|---|---|---|---|---|---|
| 1 | CS-8 metric validity | candidate, prerequisite | per metric | 0 | S-1, S-4, S-6, S-7, S-12 |
| 2 | CS-4 plan vs seed vs engine | candidate | 40 | 0-40 | S-1, S-6, S-7, S-10 |
| 3 | CS-1 scoped vs whole-song | **primary** | 100 (60-150) | about 126 (159 with CS-2) | all S-1..S-12 |
| 4 | CS-10 workspace integrity | candidate | 30 per cell | 0 | S-1, S-2, S-8, S-10 |
| 5 | CS-2 lock ablation | candidate, inside CS-1 | CS-1's | +18-45 | as CS-1; S-8 key |
| 6 | CS-9 MIDI interoperability | candidate | 100 songs | 0 | S-1, S-7, S-12 |
| 7 | CS-3 plan-first vs direct notes | candidate | 60-100 | 85-200 | S-1, S-4, S-5, S-8 |
| 8 | CS-5 located repair vs resampling | candidate | 60 eligible | 95-125 | S-1, S-4, S-5, S-8 |
| 9 | CS-6 tool grounding | candidate | 60 | 85-150 | S-1, S-8, S-10 |
| 10 | CS-7 roles vs single agent | precision only | 15-20 | 110-160 | S-1, S-4, S-8 |

**Budget fit.** CS-1 with CS-2 commits 239 USD (80 reserve), leaving about 161 USD. That headroom can do one of two
things: raise CS-1's n under its final-n rule, or fund one second paid study at n about 60 (CS-3, CS-5 or CS-6). It
cannot do both, and it cannot fund two second studies. This is an owner choice before registration. A second study
gets its own Holm family and its own pilot stop. CS-8, CS-4 (grammar plans), CS-9 and CS-10 cost 0 USD and fit beside
any choice.

**Engineering before activation.** The direct-notes arm and validator (CS-3); a fault-planting harness outside the
agent's reach (CS-6, CS-8); matched per-role accounting (CS-7); best-of-N at equal budget (CS-5).

## 5. Rejected designs

| Design | Reason |
|---|---|
| Pooling RC1 with the new study, or using RC1 effects as confirmatory | Owner decision 2026-12-09 and Round 8 §2.3. RC1 is design rationale only. |
| Choosing questions by RC1 p values or attractive songs | Selection bias; forbidden by Round 8 §2.3. |
| Reusing RC1 tuning or holdout prompts as evaluation briefs | Exposed, not fresh; the overlap audit would fail. |
| Seeds, MIDI files or repair turns as independent units | Pseudo-replication; 400 files do not give n = 400. |
| Product metrics as primary endpoints without an independent oracle | Circular (oracle rules R1-R7). |
| An LLM judge as the primary endpoint | Agreement is not truth; the judge can be gamed. |
| Human listening as a confirmatory primary | Volunteers and owner only, unpaid, likely underpowered; exploratory only. |
| Product `aisong` route as CS-1's W arm | 3-5x cost, n falls to 40-60, and route is confounded with scope. Kept as owner question 2. |
| CS-7 roles vs single agent as a confirmatory study | About 420-480 USD at n = 60; over the cap. Precision only at best. |
| Album study, shared plan vs independent song plans | Unit is the album; about 45 USD per album pair on `aisong`, so 10 albums already exceed the cap. Deferred. |
| A trained symbolic music model as comparator | Neural music models, training and distillation are out of scope; licensing. |
| Designs that need d_z 0.2 to show anything | About 250 briefs; not affordable. Report precise intervals instead. |
| Any confirmatory design under 60 briefs | Below the floor; narrow the scope or re-approve instead. |
| Comparison with commercial products or named artists' styles | No artist imitation; terms of service; not the product's question. |

## 6. Reproduction principles (from the CS-1 draft)

- Track A (independent Windows host) recomputes every metric and test from stored outputs and reruns the offline arms
  and base songs. Paid calls are not repeated.
- Track B (Linux, same commit) does the same under the tolerances of `v2/reproduction-rules.md`.
- A reproduction outcome never re-grades the run of record.
- Deviations are dated rows with the original analysis kept. Any change after an outcome is seen is exploratory.

## 7. Open questions for the owner (verbatim from the CS-1 protocol draft, section 17)

1. Primary endpoints: keep P and E as co-primaries (draft), or make E the single primary, since P under S is near 1
   by construction?
2. W route: the one-shot whole-song plan (draft; isolates scope, cheap), or the product's `aisong` route (more
   realistic, about 3-5x the cost, n would fall to about 40-60)?
3. Who writes the withheld briefs, and who is custodian? Can the owner be custodian, or must it be someone outside
   the project?
4. n = 100 with a range of 60-150 by the final-n rule, and an 80 USD reserve: acceptable?
5. Keep the S-nolock mechanism arm (about 30-60 USD), or drop it to raise n?
6. Model and effort: newest Opus at registration, effort medium, as in the RC1 supplement?
7. Listening: target number of volunteers, the consent text, and whether owner ratings are shown only separately.
8. Registration: private timestamped commit, or a public registry?
9. Who is the independent research and statistical reviewer (P08)?
10. May the custodian access the RC1 holdout prompts for the overlap audit, or should that source be skipped and
    the gap stated?
11. Scope kinds: are track, section and region the right three, or should chord-only edits be a stratum?
