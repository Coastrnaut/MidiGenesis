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

Updated 2026-12-09 evening with the study-design work of that day, following
[consolidation-map-addendum.md](../research-review-audit/consolidation-map-addendum.md) (ffb6df472). Merged inputs and
their pins (research/paper):
- [r05-design-memo.md](../research-review-audit/r05-design-memo.md) 394183433 (the two designs, RC1 cost per cell,
  instruments, pilots, mechanism map, recommendation, owner question O13);
- [option3-400-proposal.md](../research-review-audit/option3-400-proposal.md) f0037281d (option 3 at 400 USD: split,
  final-n rule, cap-stop rule, exact McNemar power);
- [design-gap-routes.md](../research-review-audit/design-gap-routes.md) f0037281d (scoped paid request builder, arm-D
  planner path, S-nolock route). A section 6 "Route C: W whole-song" is being added in the working tree; it was not
  committed when this update was written and is not merged here (superseded 2026-12-09: section 6 is now committed
  in design-gap-routes.md; it is still not merged here; see design-gap-routes.md section 6);
- [continuity-oracle-proposal.md](../research-review-audit/continuity-oracle-proposal.md) 0815eefd1 (summary and
  pointer only; its goldens go to the study kit);
- `r08-novelty-prep.md` (git history, 584b7a542) and
  [r08-full-reads.md](../research-review-audit/r08-full-reads.md) 5afa9a1eb (bounded novelty, with the full-reads
  section 5 wording changes applied);
- [study400-readiness.md](../research-review-audit/study400-readiness.md) 33805182e (prerequisites summary);
- [s9-s11-protocol-clauses.md](../research-review-audit/s9-s11-protocol-clauses.md) 297361a3a (mechanism map summary).

Pending: `discordance-yield.md` and `option3-400-redteam.md` were not committed when this update was written. Their
content is not in this file (section 11). (superseded 2026-12-09: both are now committed, discordance-yield.md at
4af3bc467 and option3-400-redteam.md at 315f27e97 (git history); the decisions taken from them are in the entries at the end of this
file; see section 11.)

The source files stay in place until the cut.

**About RC1.** RC1 means the exploratory runs on the release-candidate build. RC1 ended on 2026-12-12. This file cites its measured costs (section 1.1.1) and, where a dated note says so, single exploratory results. It predicts none. Where a candidate says "what RC1 contributes", it means design rationale only: feasibility,
mechanics, cost per cell and variance inputs for sensitivity rows. RC1 is never pooled with the new study, never used
as confirmatory evidence, and never used to pick a question by its p value or by attractive songs.

## 1. Rules for every candidate

- **Unit.** One brief (or one album). Seeds, repairs, replicates, tracks and MIDI files are nested inside it. 400 run
  slots do not mean n = 400.
- **Data.** Fresh briefs, written and sealed outside engineering and research. RC1 tuning or holdout prompts are never
  evaluation data. (superseded 2026-12-09, owner decision "Exploratory, dev briefs": fresh briefs, written by the
  project's research session (an AI agent of the same model family as the model tested) and frozen by hash before A5 if
  ready, and in any case before any A5 output is read and before the paid pilot; no withheld set. RC1 tuning or holdout
  prompts are never evaluation data. See study400-exploratory-design.md rev b (6f54dedb2) section 12.2.)
- **Endpoints.** Measured on realised notes by an independent oracle (the engineering backlog's oracle rules R1-R7), never by the
  product checker alone and never on declarations.
- **Cap.** One hard cap of 400 USD covers every paid call: pilots, retries and replicates. Local Qwen and offline arms
  cost 0 USD.
- **Power.** Paired, two-sided alpha 0.025 (Holm first step of 2), power 0.80, Wilcoxon efficiency 0.955. d_z 0.5
  needs about 40 briefs, d_z 0.4 about 63, d_z 0.3 about 111, d_z 0.2 about 249. No confirmatory design runs below
  60 briefs. (superseded 2026-12-09 for the paid family F2: F2 is funded only at n of at least 100, set by the
  sealed T1 rule; see study400-funding-triggers.md.) (superseded again 2026-12-09, owner decision "Exploratory, dev
  briefs": nothing is confirmatory and no power target applies. Each contrast is reported as a paired difference with a
  95% interval, led by the difference in the share of acceptable exports; p values are descriptive, with no Holm family
  and no alpha. A paid block, if the owner funds one, is planned at 60 to 150 briefs; the 60 floor depends on
  amendment 005, which is not yet sealed. No figure is decided. See study400-exploratory-design.md rev b (6f54dedb2)
  sections 1.2, 1.3 and 12.)
- **Human listening.** Volunteers and the owner only, unpaid, exploratory. Never a confirmatory primary.

**Planning prices** (recorded price x 2, USD per cell):

| Cell type | Recorded | Planning |
|---|---|---|
| One-shot MGL plan or scoped edit, at most 1 repair | 0.15 | 0.30 |
| Whole-song plan (writes every part) | about 0.30 | 0.60 |
| Plan with read-only MGL tools | 0.30 | 0.60 |
| Product `aisong` route (multi-role) | 0.53-1.60 | 3.20 |
| Direct notes (LLM writes every note; no recorded price) | none | 0.60-1.20 |
| Arm D: S request plus declared context, locks, at most 1 repair (option 3) | none | 0.40 |

Worst-case reservation can be far above actual spend (the tools arm reserves about 12.8 USD per prompt). Every paid
study must fit its worst case, or run in blocks that each fit. The pilot of each paid study measures the real worst
case before n is fixed.

### 1.1 Cost per cell against RC1 (R05 section 2, option 3 section 1.1)

RC1 had no scoped arm, no whole-song "keep everything" arm and no context arm. Its cells are whole-song MGL plans,
the nearest cost analogue only. Only committed stage 1 maxima are cited; the RP-031 median table is still empty.
(superseded 2026-12-12: the measured costs of all 30 briefs are in section 1.1.1; the two tables below stay as planned.) A
cell with no RC1 analogue says "no RC1 measure" (XR-21).

| RC1 measure (RP-031, `claude-opus-5-5`, effort medium) | USD |
|---|---|
| Arm A (one MGL plan, at most 1 repair): largest stage 1 cell | 0.164776 (2x: 0.329552) |
| Arm B (plan with read-only tools): largest stage 1 cell | 0.119724 (2x: 0.239448) |
| Arm D (10 one-shot plans, no repair): largest brief | 0.820440 (about 0.08 per plan) |
| Arm C (`aisong` route): largest brief | 0.769500 |
| Worst-case reservation, step 0: A+B 12 cells / D 60 cells / C one brief | 9.351000 / 11.218800 / 46.700890 (C refused at 40.00 room) |

| Study cell | Planning USD | RC1 analogue | Note |
|---|---|---|---|
| S, S-nolock (scoped plan) | 0.30 (superseded 2026-12-09: 0.60 per cell, as W; see study400-funding-triggers-amendment-002.md) | no RC1 measure | Scoped requests carry the base song; token size unknown |
| W (whole-song plan) | 0.60 | RC1 arm A, 2x max 0.33 | Planning price is about 3.6x the RC1 maximum |
| D (contextual scoped plan) | 0.40 | no RC1 measure; arm A 2x 0.33 as sensitivity | Set by the paid pilot before n is fixed |
| B, C, native A, R0, E0, controls | 0 | none needed | Time and compute recorded |

In-flight reservation: RC1 step 0 reserved about 0.78 USD per cell against a largest actual cell of 0.164776 (about
4.7x). A block of 10 briefs with 4 paid arms (40 cells) holds about 31 USD in flight.

#### 1.1.1 Measured RC1 cost per unit (XC-24, 2026-12-12)

Provider-billed USD of RP-031 stages 1 and 2, `claude-opus-5-5`, effort medium, 30 tuning briefs. Attempted and valid
cells are kept apart: "per attempted" is what one try costs, "per valid" is the same total divided by the valid results
only. Full table with medians and ranges: [v2/rp031-report-v2.md](v2/rp031-report-v2.md) section 7. The largest arm A cell over
all 30 briefs is 0.191884, above the stage 1 maximum of 0.164776 used in the tables above, so the 0.60 planning price
for W is about 3.1 times the measured maximum, not 3.6 times. No RC1 outcome is pooled
with a new study or used as confirmatory evidence. The planning prices above are unchanged.

| RC1 unit | total USD | attempted | valid | failed | refused | per attempted | per valid |
|---|---|---|---|---|---|---|---|
| Arm A: whole-song MGL plan, at most 1 repair | 3.567320 | 30 | 13 | 17 | 0 | 0.118911 | 0.274409 |
| Arm B: plan with read-only tools, 2 iterations | 3.035612 | 30 | 0 | 30 | 0 | 0.101187 | none (0 valid) |
| Arm C: `aisong` song | 16.954140 | 30 | 28 | 2 | 0 | 0.565138 | 0.605505 |
| Arm D: one plan, no repair | 20.593260 | 300 | 59 | 241 | 0 | 0.068644 | 0.349038 |

An analogue is a nearest cost, not a measure of the study's own cell.

| Candidate | Paid unit | RC1 cost per attempted / per valid unit (USD) | Status |
|---|---|---|---|
| CS-1 | W, whole-song plan | 0.118911 / 0.274409 (arm A) | analogue: RC1 had no "keep everything else" instruction |
| CS-1 | S, scoped plan | - | no RC1 measure |
| CS-2 | S and S-nolock | - | no RC1 measure |
| CS-3 | MGL plan, 1 repair | 0.118911 / 0.274409 (arm A) | measured on the same kind of unit |
| CS-3 | direct notes | - | no RC1 measure |
| CS-4 | LLM-written base plan | 0.118911 / 0.274409 (arm A); 0.068644 / 0.349038 (arm D, no repair) | analogue |
| CS-4 | plan variant of a base | - | no RC1 measure; grammar plans cost 0 |
| CS-5 | first plan without repair | 0.068644 / 0.349038 (arm D) | analogue |
| CS-5 | one repair request | 0.058804 per request sent (1.587716 / 27, arm A second requests) | analogue: the route's own repair, inside an arm A cell; no valid count of its own |
| CS-5 | located against generic repair; best of 2 | - | no RC1 measure: RC1 had no such arms |
| CS-6 | interactive tools | 0.101187 / none (arm B) | attempted cost only; no arm B cell was valid |
| CS-6 | no tools; supplied facts | - | no RC1 measure for a fault-locating unit |
| CS-7 | coordinated roles | 0.565138 / 0.605505 (arm C) | measured on the `aisong` route, no matched budget |
| CS-7 | single agent; serial arms | - | no RC1 measure |
| CS-8, CS-9, CS-10 | none (offline, 0 USD) | - | no RC1 measure; none needed |
| CS-11 | D, contextual scoped plan | - | no RC1 measure; arm A is a sensitivity row only |
| CS-11 | A, B, C (offline, 0 USD) | - | no RC1 measure; none needed |

Context only, never pooled with the rows above: the exploratory supplement's costs per attempted unit were R-1 (arm B)
0.094335, R-2 (arm A) low 0.084322 and high 0.136337, R-3 (arm C) 0.562244, R-4 (arm C) low 0.303777 and high 0.641334,
R-5 (arm D, per plan) 0.067318 and R-6 (arm C) 0.556967. MIDI-lane costs are not evidence and are not given here.

## 2. Oracle and fidelity prerequisites (S-1..S-12)

Owner placements (2026-12-09 evening, relayed verbatim by the PM; rev10-round8-handoff.md, owner section): "Add
MG-1102 and 1103 (Recommended)", and for S-12 "No, not checked (Recommended)". MG-1102 = S-2 + S-7; MG-1103 = S-10; S-1 → MG-1037; S-3 → MG-1045;
S-4 → MG-1049 and MG-1050 (chord-at-bar check dropped); S-5 → MG-1047; S-8 → MG-1044 with MG-1078; S-6, S-9 and S-11 stay
with research. See rev10-round8-handoff.md.

The S-items come from the REV-10 handoff. They were designed for CS-1 (and CS-2, which shares its briefs). All are
0 USD. Engineering total about 27 h, research about 10 h. Backlog rows are proposals; no MG id is allocated here.

| Item | What | Backlog home | Owner |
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

### 2.2 Arm names and the mechanism map (S9-5, revised 297361a3a)

The REV-14 protocol names arms S, W, S-nolock, R0, E0 and Q. The engineering master plan section 7.3 names B (basic
lock-and-replace), C (contextual), A (whole-song technical control) and optional D. The oracles do not depend on arm
names. The fidelity fields and controls do, so they are keyed on mechanisms. The S9-5 clause maps every arm of both
designs to exactly one mechanism. At P06 the protocol keeps the rows of the chosen design.

| Mechanism | Meaning |
|---|---|
| M1 locked | Lock set applied in the workspace before the plan is applied |
| M2 unlocked, registered template | No lock; request follows the registered whole-song template |
| M3 unlocked, same request as M1 | No lock; the M1 request for the same brief |
| M4 null | Output is the base song; no provider call |
| M5 offline locked | No provider call; locks as M1 |
| M6 loopback | Every provider call goes to a loopback host |
| M7 declared context, locked | Locks as M1, plus the brief's declared context; route none or paid per arm |
| M8 offline unlocked whole-song | No provider call, no lock; the engine regenerates the whole song |

| Design | Arm | Mechanism | Route | Rule |
|---|---|---|---|---|
| REV-14 | S / W / S-nolock | M1 / M2 / M3 | paid | S9-7 / S9-8 / S9-9 |
| REV-14 | R0 / E0 | M4 / M5 | none | S9-10 / S9-11 |
| REV-14 | Q-S, Q-W | M6 | loopback | S9-12 (plus S9-7 or S9-8) |
| master 7.3 | B | M5 | none | S9-11 |
| master 7.3 | C | M7 | none | S9-12a |
| master 7.3 | A (native) | M8 | none | S9-12b (A = M2 only if P06 makes A a paid LLM plan) |
| master 7.3 | D (optional) | M7 | paid | S9-12a |

Key facts. B and E0 are the same mechanism (MG-1059 scoped regeneration, locks, no model), also control P1. The
earlier tentative line "B and C = M1" was wrong: native arms make no provider call. New fields `route`,
`context_sha256` and `regen_scope_sha256`, and manifest fields `declared_context_sha256`, `scope_sha256` and
`whole_song_scope_sha256`, keep B and C apart. Six new failure codes (`route_mismatch`, `context_given`,
`context_mismatch`, `context_empty`, `pair_differs`, `scope_not_whole`) each get a planted record. The clause file now
has 41 clauses (S9-1..S9-17 with S9-12a and S9-12b; S11-1..S11-22), each with a Record line. Not registered.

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

### 2.4 Continuity oracle (proposal, 0815eefd1)

It closes the R05 gap: master 7.3 primary candidate (2), "an independent boundary or continuity measure", had no
oracle. The closed scope checks do not measure continuity, which is what arm C is meant to improve.

- **PCO, pitch-class overlap with the context.** Pitch-class mass of the edited span against the bars just before and
  after it, in [0, 1]; higher is closer. Suggested as the registered measure if candidate (2) is chosen.
- **SJ, seam jump.** Pitch distance in semitones at the two seams of the span; lower is smaller. Pre-declared
  secondary.
- **Copy guard.** A review flag for verbatim, reordered or octave-shifted copies of a neighbour. Not a failure.
- Binary form for exact McNemar: "kept" when the candidate is at least as good as the base song's own span. No
  threshold is needed. Base unknown: the brief is excluded from that endpoint, decided before unblinding.
- Works for every arm of both designs. Reads note tuples only; no product code; no fidelity field.
- Neither measure is a sole primary. Each is paired with requested-edit success.
- **No listening validity exists for either measure in this project.** Both are construct proxies and are always
  reported with that word. The literature check (18 works) found no edit or infill continuity measure with a reported
  correlation to listener judgments of the edited passage.
- Goldens: 8 cases (CO-1..CO-8), 12 planted wrong values. They stay in the study kit, not here.
- Not settled: whether candidate (2) is chosen (owner, after A5); the oracle's MG row (engineering, proposed
  MG-1111); a grooving-similarity companion for drum-only scopes. Under the staged plan (section 10) the continuity
  oracle is held until A5 shows it is needed.

### 2.5 Readiness to P06 and the paid pilot (summary of study400-readiness.md, 33805182e)

The tracker lists 48 prerequisites as of 33805182e: done 2 (R10 S-9/S-11 clauses, S-12), placed 14 (E01-E14, owner-approved
backlog rows not yet built), open 15 (E15, J01, R01-R09, R11-R14), owner decision 17 (O01-O17). Plus 16
conditional, release-only and not-blocking items (C01-C16). Since that pin, the R05 memo (394183433) and the R08 prep
and full reads (584b7a542, 5afa9a1eb) are committed; the tracker states are not changed here.

- **Plan file gap (E15).** MG-1102..MG-1108 are owner-approved, but `round8-plan.md` on round8/integ ended at MG-1101
  at c4b46f8aa, and the S-item amendment notes are not in the plan.
- **Critical path.** Research R11 → R01 → R02 (rulings, golden file, oracle spec reviews) gate MG-1037 and MG-1102.
  The longest engineering chain to A5 is MG-1037 → MG-1054 → MG-1059 → MG-1103 control P1. The custodian and the
  sealed brief set (O03) have the longest lead time. For the paid pilot only: X06, then wave 4 (MG-1078, MG-1079) and
  the wave 5 qualified release (MG-1097, MG-1098).
- **Order of stages.** A5 (free native pilot, nine dev briefs, before registration) → P04/P05 → P06 protocol freeze →
  P07 qualified release and zero-send rehearsal → P08 reviewer and the owner's separate budget activation (O17) → S11-7
  readiness note → paid pilot.
- Research effort to P06: about 31.5 h over 13 steps.

## 3. The candidates

For S-items, CS-1 and CS-2 use the REV-10 handoff directly. For CS-3..CS-10 the S-items listed are this draft's
reading of which layers each design reuses. They need confirmation when a candidate is activated.

### CS-1. Scoped vs whole-song regeneration

**Status: PRIMARY in the REV-14 draft** (superseded 2026-12-09: Family F2 (paid). Primary H2 on E, with H3 (CS-2) in the
same Holm family; H1 a tested secondary; protocol drafted, not registered; runs only if triggers T1, T2 and T5 hold
after the paid pilot; see manuscript-study400-consistency.md (git history, 1cfdb23bf) finding 9) (superseded again 2026-12-09, owner decision
"Exploratory, dev briefs": Family F2 (paid), exploratory. Paired differences with 95% intervals, led by the
acceptable-export share; no Holm family and no alpha; planned, subject to the owner's funding decision: runs only if the
owner funds a block at the decision moment; see study400-exploratory-design.md rev b (6f54dedb2) section 12.1) (recorded
there as the owner's primary; no owner quote for that choice is in the research files). Protocol drafted, not
registered. Owner question O13 then compared it with master 7.3 (CS-11). Under the staged plan (section 10) CS-1 is the
paid family F2, added only if the outcome-blind trigger is met. (superseded 2026-12-09, exploratory design: the sealed
rule gives Release, since no withheld set exists; a paid block runs only if the owner chooses it at the decision moment;
no figure is decided.)

- **Secondaries added after the SeraEdit re-read (r08-full-reads.md section 4).** Wrong refusal: refusals on
  executable briefs over all executable briefs, expected-refusal briefs on a separate denominator. Preservation both
  among produced outputs and over all briefs, with no output counted as a failure for E, so refusal cannot buy
  preservation unseen. A no-repair replay of S's first responses as a 0 USD offline secondary.
- **Proposed primary change (option 3 section 2.4).** F2 primary family = H2 (E, W - S) and H3 (E, S-nolock - S),
  Holm m = 2; H1 (P) moves to the secondary family, since P under S is near 1 by construction. This answers O01 and
  O05 together. Not decided. (Note 2026-12-09: O01 decided, see "O01 decided" at the end of this file. The primary
  change is adopted; the "near 1 by construction" reason no longer holds under the no-output rule.)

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
  (Note 2026-12-09: superseded by O01. Primary family H2 and H3 on E, Holm m = 2; H1 a tested secondary.)
- **n.** Target 100 briefs (MDE d_z about 0.32); range 60-150 by the final-n rule fixed before the pilot. 130 briefs
  written to allow for exclusions. (superseded 2026-12-09: n is set by the sealed T1 rule, 100-150 when F2 is
  funded, else Release; briefs are written in two tranches, slots 1-140 and 141-210, at 1.4 written per included
  brief; see study400-funding-triggers.md and rev14-new-study-protocol-draft.md section 9.1)
- **Cost.** Without S-nolock: 0.90 USD per brief; about 126 USD planned (main 90, pilot 9, replicates 27). With CS-2:
  159 planned, 239 committed with the 80 USD reserve, 161 USD headroom under the cap. (superseded 2026-12-09: no
  money is committed beyond a paid pilot of up to 28 USD (amendments 001 and 002); S, W and S-nolock are priced at
  0.60 per cell; under T1 the outcome is Release at 0.60 USD per cell, and n = 120 without D at 0.40 per cell; see
  option3-400-proposal.md, "T1 grid")
- **Oracle and fidelity prerequisites.** O1-O6 (all). S-1, S-2, S-3, S-4, S-6, S-7, S-8, S-10, S-12 before the paid
  pilot; S-9 and S-11 in the registered protocol; S-5 before P06.
- **What RC1 contributes (design rationale only).** Whether lock refusal and repair mechanics work as designed; how
  much whole-song plans can vary between samples, as a sensitivity row; cost per cell. RC1 had no matched W arm, so it
  says nothing about the direction or size of S - W.
- **Risks.** Ceiling: P under S is near 1 by construction, so H1 mostly measures W's loss; H2 carries the substantive
  question. (superseded 2026-12-09: H1 is a tested secondary; H2 and H3 are the primary family; under central
  assumptions both paid primaries are underpowered at n 100-150; see h2-h3-power-check.md (git history, f82e74039)) E is zero-inflated and ties cut power. E is a crude repair price, not editor effort. Scope checks may be
  too easy or too hard; inclusion rule 4 guards only one side.

### CS-2. Lock enforcement vs scope instruction only

**Status: CANDIDATE, nested in CS-1 as its secondary H3.** (Note 2026-12-09: H3 is now an F2 primary by O01, see "O01
decided" at the end of this file.) First arm dropped under the REV-14 final-n rule. Option 3 proposes moving H3 into
F2's primary family and dropping D first instead. (superseded 2026-12-09: Family F2, primary H3 (S vs S-nolock on E);
runs only if triggers T3 and T4 also hold, else "not run" and H2 is tested alone at two-sided alpha 0.025; no drop order
applies, since a T1 failure is Release; see manuscript-study400-consistency.md finding 10 and
study400-funding-triggers.md) (superseded again 2026-12-09, owner decision "Exploratory, dev briefs": Family F2,
exploratory (S vs S-nolock on E); run only if pilot triggers T3 and T4 hold; a paired difference with a 95% interval, no
alpha; see study400-exploratory-design.md rev b (6f54dedb2) section 12.1) R08 found the lock-on vs lock-off ablation at
an identical request template to be the new part of F2 (section 9). The S-nolock route is specified in
design-gap-routes.md section 4 (same stored request bytes as S, lock-free copy never promoted, scored against the
manifest's L).

- **Question.** Is any S benefit due to the workspace locks, or only to telling the model the scope?
- **Why.** Separates an engineering guarantee from a prompting effect (C07).
- **Arms.** S vs S-nolock: the same scoped request bytes, locks not applied. Paired difference in E.
- **n.** Shares CS-1's briefs; at least 60.
- **Cost.** Marginal 0.30 USD per brief: 18-45 USD at n 60-150 (30 at n = 100), plus 3 in the pilot. (superseded
  2026-12-09: S-nolock is priced at 0.60 per cell, as S and W; n is F2's, 100-150 by T1; see
  study400-funding-triggers-amendment-002.md and study400-funding-triggers.md)
- **Oracle and fidelity prerequisites.** As CS-1. S-8 is the key check: the request-template hash must equal S's and
  the lock table must be empty, so only lock application differs.
- **What RC1 contributes.** Refusal rates and repair use under locks, as feasibility. Not how often an unlocked
  scoped plan drifts into locked material.
- **Risks.** If the model rarely touches locked material, S = S-nolock and the arm is uninformative.

### CS-3. Plan-first (MGL + engines) vs direct notes

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60, instead of raising CS-1's n. (superseded 2026-12-09:
not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own
engineering and brief set); needs a direct-notes arm and its validator; see section 5 and
manuscript-study400-consistency.md finding 12)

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

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60. (superseded 2026-12-09: not in the 400 USD study; a
second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set); see
section 5 and manuscript-study400-consistency.md finding 12)

- **Question.** After a failed plan, does one located repair fix more hidden-oracle constraints than a generic repair
  or a fresh sample at equal cost?
- **Why.** Claim C06; the follow-up to E29, whose 24 ties (18 briefs met every check at once, 6 failed only the key check) left its registered contrast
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

**Status: CANDIDATE.** Can use the CS-1 headroom at n about 60; worst-case reservation forces blocks. (superseded
2026-12-09: not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs
its own engineering and brief set); see section 5 and manuscript-study400-consistency.md finding 12)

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

### CS-11. Native basic vs contextual regeneration (master 7.3), with optional paid arm D

**Status: CANDIDATE, the R05 memo's recommended frame.** Added 2026-12-09 from the R05 memo and option 3. Under the
staged plan (section 10) it is family F1 and the working target. Not registered. (superseded 2026-12-09: Family F1 (0
USD primary, exact McNemar, endpoint chosen after A5); paid arm D held until A5 and added only if T6 and D's own pilot
conditions hold (amendments 003 and 004); see manuscript-study400-consistency.md finding 11) (superseded again
2026-12-09, owner decision "Exploratory, dev briefs": Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm
D held until A5 and added last, by fixed rules; see study400-exploratory-design.md rev b (6f54dedb2) section 12.1)

- **Question.** With identical locks and the same generator, does contextual regeneration (declared adjacent notes,
  motif, other roles' onsets) do the requested edit better than basic lock-and-replace?
- **Why.** It follows the plan in force (master 7.3) and its fair-baseline rule, and avoids the S vs W ceiling. Its
  primary costs 0 USD, so n can reach the 60 floor. It addresses C07 (locks) only through hard gates and controls,
  not by a comparison.
- **Arms.** B (native lock-and-replace, MG-1059; = E0 = control P1); C (B plus declared context, MG-1061); native A
  (whole-song technical control, M8, never a preference competitor); optional D (paid contextual scoped plan under the
  same locks: the S request plus C's context, reply as an MG-159 transaction realised by MG-1059, so D differs from C
  only in who plans the scope).
- **Unit.** One brief; seeds nested (master example: 3 seeds).
- **Endpoints.** Primary chosen after A5 from: (1) paired requested-edit success or acceptable export (E = 0);
  (2) an independent continuity measure (section 2.4); (3) blinded keep/edit preference. Locks (D_lock = 0) and file
  validity are hard gates in every arm, scored by the MG-1102 oracle.
- **Analysis.** Binary primary: exact McNemar. At least 6 discordant briefs, all one way, are needed at alpha 0.05
  (7 at 0.025). Master's own guide: under about 10% discordance a binary endpoint is likely uninformative, and the
  study narrows to exploratory.
- **n.** At least 60 (the REV-14 floor), up to 150 under option 3. Master's "around 30 briefs" example is below the
  floor. n costs authoring time, not USD. (superseded 2026-12-09: F1 keeps its full included brief count in every
  funding outcome; F2's n is set by the sealed T1 rule, 100-150 when F2 is funded; see study400-funding-triggers.md)
- **Power (option 3 section 2.2, exact enumeration, 80/20 split of discordant briefs, alpha 0.05).** Discordance
  d = 0.20: 0.46 at n = 60, 0.74 at 100, 0.90 at 150. d = 0.10: 0.58 even at 150. More n does not rescue d = 0.10.
- **Cost.** B, C, A, controls and A5: 0 USD. D: about 20-59 USD at n = 60 (1 or 3 seeds, 0.33 per cell, R05
  sensitivity); 60 USD at n = 150 at 0.40 per brief, plus 4 in the pilot (option 3). (superseded 2026-12-09: D is
  held until A5; under Full F2, D is kept at n >= 100 only if 578m + 160d <= 278.8, where m and d are the largest
  charged USD per main and per D cell; see option3-400-proposal.md, "T1 grid", and amendments 003 and 004)
- **Oracle and fidelity prerequisites.** The REV-14 measurement stack: MG-1037, MG-1102, MG-1045, MG-1049, MG-1050,
  MG-1054, MG-1103 (N1, N3, P1 for A5), MG-1043 and MG-1044, MG-1047. Adds MG-1060, MG-1061, MG-1062 (wave 3, G14),
  the M7/M8 fidelity fields, and, only if candidate (2) is chosen, a continuity oracle (proposed MG-1111). D adds the
  arm-D planner path (proposed MG-1110; superseded 2026-12-09: MG-1110 is the brief overlap-audit tool, and no id
  for the arm-D planner path is recorded here; see rev14-new-study-protocol-draft.md section 9.3) and the paid safety chain MG-1078, MG-1079.
- **What RC1 contributes.** Arm A cost per cell as a sensitivity row for D. RC1 ran no native B or C arm.
- **Risks.** B and C may agree on nearly every brief. Candidate (2) has only proxy validity. Candidate (3) with the
  owner alone is the owner's paired judgment, not audience preference. Nine A5 briefs give an interval and a pattern,
  not a threshold. C and D depend on MG-1061 and MG-1062, late in wave 3.

## 4. Summary table and ranking

Value weighs the claim or gap closed, whether others depend on it, construct validity and feasibility at the cap.
Paid USD is planning cost with pilot, without reserve.

| Rank | Candidate | Status | n | Paid USD | Main S-items |
|---|---|---|---|---|---|
| 1 | CS-8 metric validity | candidate, prerequisite | per metric | 0 | S-1, S-4, S-6, S-7, S-12 |
| 2 | CS-4 plan vs seed vs engine | candidate | 40 | 0-40 | S-1, S-6, S-7, S-10 |
| 3 | CS-1 scoped vs whole-song | **primary** (superseded 2026-12-09: Family F2 (paid), primary H2 on E with H3, H1 a tested secondary; runs only if T1, T2 and T5 hold; see manuscript-study400-consistency.md finding 9) | 100 (60-150) (superseded 2026-12-09: set by T1, 100-150 when funded; see study400-funding-triggers.md) | about 126 (159 with CS-2) (superseded 2026-12-09: nothing committed beyond the 28 USD pilot; see option3-400-proposal.md, "T1 grid") | all S-1..S-12 |
| 4 | CS-10 workspace integrity | candidate | 30 per cell | 0 | S-1, S-2, S-8, S-10 |
| 5 | CS-2 lock ablation | candidate, inside CS-1 (superseded 2026-12-09: Family F2, primary H3 on E; runs only if T3 and T4 also hold, else H2 alone; see manuscript-study400-consistency.md finding 10) | CS-1's | +18-45 (superseded 2026-12-09: S-nolock priced at 0.60 per cell; see study400-funding-triggers-amendment-002.md) | as CS-1; S-8 key |
| 6 | CS-9 MIDI interoperability | candidate | 100 songs | 0 | S-1, S-7, S-12 |
| 7 | CS-3 plan-first vs direct notes | candidate (superseded 2026-12-09: not in the 400 USD study; second paid study rejected; needs a direct-notes arm and its validator; see manuscript-study400-consistency.md finding 12) | 60-100 | 85-200 | S-1, S-4, S-5, S-8 |
| 8 | CS-5 located repair vs resampling | candidate (superseded 2026-12-09: not in the 400 USD study; second paid study rejected; see manuscript-study400-consistency.md finding 12) | 60 eligible | 95-125 | S-1, S-4, S-5, S-8 |
| 9 | CS-6 tool grounding | candidate (superseded 2026-12-09: not in the 400 USD study; second paid study rejected; see manuscript-study400-consistency.md finding 12) | 60 | 85-150 | S-1, S-8, S-10 |
| 10 | CS-7 roles vs single agent | precision only | 15-20 | 110-160 | S-1, S-4, S-8 |
| not ranked | CS-11 native B vs C (+ optional D) | candidate; R05 recommended frame; staged-plan working target (superseded 2026-12-09: Family F1, 0 USD primary, exact McNemar, endpoint chosen after A5; D held until A5, added only if T6 and D's pilot conditions hold; see manuscript-study400-consistency.md finding 11) | 60-150 (A5 first) (superseded 2026-12-09: F1 keeps its full included brief count; see study400-funding-triggers.md) | 0 (D: 20-64) (superseded 2026-12-09: D kept only if 578m + 160d <= 278.8; see option3-400-proposal.md, "T1 grid") | S-1..S-4, S-6..S-8, S-10, M7/M8 fields |

CS-11 was added after the ranking. Its place against CS-1 is the O13 question (sections 8 and 10), not a rank.

CS-12 (tool use on full songs) was proposed after the owner's steer of 2026-12-10: with the same model, briefs, budget and
seeds, do full songs made with the product's MCP tools meet more independently checked constraints than plan-only
songs? Not ranked, not decided and not registered. It needs the tool route qualified first, and fresh briefs.

**Budget fit.** CS-1 with CS-2 commits 239 USD (80 reserve), leaving about 161 USD. That headroom can do one of two
things: raise CS-1's n under its final-n rule, or fund one second paid study at n about 60 (CS-3, CS-5 or CS-6). It
cannot do both, and it cannot fund two second studies. This is an owner choice before registration. A second study
gets its own Holm family and its own pilot stop. CS-8, CS-4 (grammar plans), CS-9 and CS-10 cost 0 USD and fit beside
any choice. (superseded 2026-12-09: there is no headroom choice; no money is committed beyond the 28 USD pilot, n is
set by T1, and a second paid study is rejected; see study400-funding-triggers.md and section 5.)

Option 3 (section 8.2) replaces this headroom view for the CS-1 + CS-11 pairing: one shared brief set, planned 283,
committed 363, margin 37, run cap 390. A second paid study (CS-3, CS-5, CS-6) is then not affordable and would need a
third brief set. (superseded 2026-12-09: the n = 150 split is not the plan; n is set by the sealed T1 rule, 100-150
when F2 is funded; Release at 0.60 USD per cell, n = 120 without D at 0.40 per cell, D kept at n >= 100 only if
578m + 160d <= 278.8; see option3-400-proposal.md, "T1 grid".)

**Engineering before activation.** The direct-notes arm and validator (CS-3); a fault-planting harness outside the
agent's reach (CS-6, CS-8); matched per-role accounting (CS-7); best-of-N at equal budget (CS-5).

## 5. Rejected designs

| Design | Reason |
|---|---|
| Pooling RC1 with the new study, or using RC1 effects as confirmatory | engineering master plan §2.3 (owner-approved plan). RC1 is design rationale only. |
| Choosing questions by RC1 p values or attractive songs | Selection bias; forbidden by engineering master plan §2.3. |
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
| Master 7.3 at "around 30 briefs" as confirmatory | Below the 60-brief floor. The native primary costs 0 USD, so n is limited by authoring, not money (R05). |
| W as a preference competitor under the master frame | Master 7.3 warns against a deliberately weakened baseline; W ("keep everything else the same", no locks) may read as one. W stays a technical control there (R05). |
| S-nolock under the master-only frame (option 1) | With locks a hard gate in every arm it tests nothing the native primary needs (R05). It stays in F2 if the paid family is added. |
| n above 150 | d = 0.10 needs 240-280 briefs: beyond authoring capacity and the REV-14 range (option 3 section 2.3). |
| A second paid study beside option 3 | Option 3 uses the headroom; CS-3, CS-5 and CS-6 need their own engineering and a third brief set (option 3 section 2.3). |
| Extra n for S vs W alone | SeraEdit already reports this contrast; more n buys a tighter replication, not a new finding (option 3 section 2.3). |
| A continuity measure as a sole primary | Proxy only, no listening validity; each is paired with edit success (continuity proposal section 6). |
| Grooving similarity, onset density, register histogram, macro overlap, motif reuse, expectation models as the continuity oracle | Grid rule issues; already covered by the density check or SJ; needs a ground truth an edit lacks; product-side ids; needs a trained model (continuity proposal section 8). |
| Using any 400 USD study primary to decide whether to add the paid family | Not outcome-blind. The trigger uses only pre-declared inputs (section 10). |

## 6. Reproduction principles (from the CS-1 draft)

> Superseded 2026-12-09 for RC1: the owner set the order Windows (step W, same-host recomputation, deviation item
> 40 (pending)), then Linux Track A (same host, alternate OS, deviation item 38), then macOS A-ind (first
> independent host, deviation item 39). Track B is retired. Plan: `docs/lab/research-review-audit/rev13-reproduction-plan.md`.
> The bullets below are the earlier CS-1 draft, kept unchanged.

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

These 11 questions are readiness rows O01-O11. None is answered in the research files. (superseded 2026-12-09: O01
is decided, F2 primary H2 and H3, H1 a tested secondary; the n in question 4 is replaced by the sealed T1 rule,
100-150 when F2 is funded; O13 and O14 are decided; see the entries at the end of this file.) Under the R05 frame O02 (W
route) and O05 (S-nolock) would fall away for the native family; they still apply to F2. The readiness tracker adds
O12-O17: O12 primary on oracle or product values (research recommends oracle); O13 study design; O14 headroom use;
O15 protocol as its own frozen file or a frozen section of this file; O16 "measurement not agreed" also for the
secondary Holm family (research recommends yes); O17 the owner's separate budget activation at P08.

## 8. Study design options for O13 (R05 memo, option 3, route specs)

### 8.1 The two designs and the R05 question

| | Option R: REV-14 (CS-1 + CS-2) | Option M: master 7.3 (CS-11) |
|---|---|---|
| Paid arms | S, W, S-nolock | D only, if justified after A5 |
| Primary | P and E, Holm m = 2, exact Wilcoxon | Chosen after A5; locks and validity are hard gates |
| n | 100 (60-150); 130 briefs written | at least 60 (R05); "around 30" in master is below the floor |
| Planned / committed USD | 159 / 239 | about 20-59 for D, else 0 |
| Extra rows | S, W and S-nolock routes; MG-1078, MG-1079 | MG-1060..MG-1062; M7/M8 fields; D planner path; continuity oracle if candidate (2) |

(superseded 2026-12-09: the owner chose neither option alone but a staged two-family design. F2 primary is H2 and H3
on E, H1 a tested secondary; n is set by T1, 100-150 when F2 is funded; no money is committed beyond the 28 USD pilot;
D is held until A5. See section 10, the entries at the end of this file and study400-funding-triggers.md.)

Both share the brief as unit, fresh sealed briefs, no RC1 pooling, oracle-scored endpoints, the 400 USD cap with
worst-case reservation, and gates P01-P12. A5 (0 USD) comes first in every option. The paid pilot (10 research-written
dev briefs) runs only if a paid arm is kept, after P06-P08, and reads only cost, validity and refusal mechanics.

R05 recommendation: master 7.3 frame with the REV-14 oracle stack, A5 first; one optional paid D arm; W only as a
technical control; S-nolock dropped; fallback to S vs W with E as single primary if A5 finds no informative endpoint.
(superseded 2026-12-09: S-nolock stays in F2 as primary H3; F2 is added only by the outcome-blind triggers; see
section 10 and study400-funding-triggers.md.)

The O13 question as sent (R05 section 8), verbatim: "For the 400 USD study, which design do you choose? The free A5
native pilot runs first in every option, before registration; a paid pilot runs only if a paid arm is kept, after
P06-P08." Options: 1 master 7.3 frame with the REV-14 oracle stack (recommended); 2 REV-14 as drafted; 3 both as
separate families; 4 master 7.3 strictly native.

### 8.2 Option 3 at 400 USD (option3-400-proposal.md)

Two registered families on one sealed brief set. **F1** (context question): native B vs C, 0 USD, with paid D as its
secondary (D vs S and D vs C, Holm m = 2). **F2** (scope and lock question): paid S vs W and S vs S-nolock. Each family
has its own Holm family and pilot stop. No correction across families; the protocol states that and that the shared
briefs make the results correlated.

Recommended split at n = 150 (superseded 2026-12-09: no split is committed; n is set by the sealed T1 rule, 100-150
when F2 is funded; Release at 0.60 USD per cell, n = 120 without D at 0.40 per cell, D kept at n >= 100 only if
578m + 160d <= 278.8; see option3-400-proposal.md, "T1 grid"):

| Line | Cells | Planned USD | Committed USD |
|---|---|---|---|
| Paid pilot: 10 dev briefs x (S, W, S-nolock, D) | 40 | 16 | 16 |
| F2 main: 150 x (S, W, S-nolock) at 1.20 per brief | 450 | 180 | 180 |
| F1 arm D: 150 x D at 0.40 | 150 | 60 | 60 |
| Replicates: 30 briefs, second S and W | 60 | 27 | 27 |
| Reserve (transport retries and price overrun only) | | | 80 |
| **Total** | 700 | **283** | **363** |
| Margin never committed (one block's in-flight reservation) | | | 37 |
| Run cap / key-ring hard cap | | | 390 / 400 (never reached) |

Expected actual spend is about half of planned, near 140-150 USD (planning prices are twice the recorded ones).
(superseded 2026-12-09: "about half of planned" was removed after the red team (RT-02); S and S-nolock are priced
at 0.60 per cell; see option3-400-proposal.md, change log, and option3-400-redteam.md.)

Final-n rule (fixed before the withheld set is opened): budget = 390 - 80 - actual pilot spend; n is the largest
multiple of 10 in [60, 150] that fits. At 1.0x planning prices n = 150; at 1.5x n = 100; at 2.0x n = 70. If fewer than
60 fit: drop D, then S-nolock, then narrow and re-approve. F2 never runs below 60 as confirmatory. F1's native primary
keeps the full brief count. (superseded 2026-12-09: the sealed T1 rule replaces this final-n rule. T1 includes the
in-flight reservation K, needs n of at least 100, and a T1 failure is Release, not a smaller n or a narrower arm set;
see study400-funding-triggers.md and option3-400-proposal.md, "T1 grid".)

Cap-stop rule: every paid line runs with `--cap 390`; a block of 10 briefs starts only if spent + reserved + the
block's worst case is at most 390, else the rest are "not run (cap)". The reserve never raises n after an outcome.
Uncertain requests are never resent. No paid call before O17.

Pilot stops: F1 becomes exploratory if A5 discordance is under about 10% and no valid continuity oracle exists, and D is
then dropped before P06. F2 stops if more than half the cells of S, W or S-nolock fail technically; if only D fails
that way, D is dropped.

Costs beyond money: about 195 written briefs for n = 150 (130 for n = 100); research estimate 49-65 authoring hours
and about 10 custodian hours. (superseded 2026-12-09: briefs are written in two tranches, slots 1-140 and 141-210, at
1.4 written per included brief; see rev14-new-study-protocol-draft.md section 9.1.) The declared context is computed by MG-1061 from the base song, not authored.

Exact McNemar power at alpha 0.025 (Holm step 1), d = 0.20: 0.36 at n = 60, 0.63 at 100, 0.85 at 150. Wilcoxon on E,
alpha 0.025: d_z 0.3 gives 0.76 at n = 100 and 0.91 at 150. The main paid reason for n = 150 is H3 (S vs S-nolock),
likely a small, tie-heavy effect. (superseded 2026-12-09: under central assumptions, with ties and no-output cells,
both paid primaries are underpowered at n 100-150; see h2-h3-power-check.md.)

The option 3 owner question as written, verbatim: "For the 400 USD study under option 3 (native B vs C plus paid S vs
W, separate Holm families, one shared brief set), which split do you choose? In every option the hard cap stays 400
and is never reached, the run cap is 390, the free A5 pilot runs first, and actual spend is likely about half of the
committed figure." Splits: 1 n = 150, D kept, S-nolock in F2's primary family (recommended; planned 283, committed
363); 2 n = 100, D kept, REV-14 primaries (planned 203, committed 283); 3 n = 150 without D (planned 219, committed
299). (superseded 2026-12-09: no split was chosen; the owner approved the staged plan, the triggers T1-T6 decide the
outcome and T1 sets n; see section 10, "O14 decided" and study400-funding-triggers.md.)

### 8.3 Routes and new backlog rows (design-gap-routes.md, option 3 section 4)

No product route or backlog row sent a scoped paid request when these files were written. The route spec defines one shared,
Qt-free **scoped plan request builder** (proposed schema `mg.scoped.request/1`: brief text, base MGL plan, the MG-453
scope payload built once from the locked base, a fixed reply rule; template hash with slots blanked; proposed
`first_request_sha256`). Two thin modes sit on it:
- **Route A, arm-D planner** (template T_D, adds `declared_context` in `mg.region.context/1`, the same bytes given to C;
  reply `transaction`). About 11.5 h engineering, 3 h research, four slices.
- **Route B, S-nolock** (the stored S request sent unchanged; plan applied to a lock-free copy that is never promoted;
  reply `revised_plan`). About 4 h beyond the builder (8 h with it), 2.5 h research. Arm S is the same route with
  locks.
- Inherited rules for both: offline default and recorded consent (`mg.auth/1`), no fallback or silent switch, durable
  worst-case reservation, no resend of uncertain requests, save before send, announced key rollover, matched model
  ids, raw-media and leak checks. Acceptance tests run on a mock provider, transport spy or offline fixtures only.
- The W template is not in the committed spec (section 11).

Proposed new ids (the lead allocates; research allocates none): MG-1109 paid edit routes S, W, S-nolock; MG-1110
arm-D planner path (superseded 2026-12-09: MG-1110 is the brief overlap-audit tool; see
rev14-new-study-protocol-draft.md section 9.3); MG-1111 continuity oracle, only if A5 picks candidate (2). Amendment notes for MG-1043, MG-1044 and
MG-1062. Under the staged plan (section 10), the builder with the S, W and S-nolock templates becomes a backlog feature
now; the D path and the continuity oracle are held.

## 9. Bounded novelty per design (R08 prep, with the full-reads changes)

Search 2026-12-09: OpenAlex, Crossref, arXiv; 63 queries, about 700 hits. Wording: "not found among the works
examined", never "first". Each statement describes the design, not its results. 22 works were new to the register;
seven were read in full (r08-full-reads.md) and have draft register rows. P06 cites a work only after its register row
is integrated.

**D1 (CS-1 with CS-2).** Among the works examined, none compares, on fresh withheld briefs and at a matched provider
budget, a scoped LLM edit route with persistent workspace locks against a one-shot whole-song LLM route and against the
same scoped request with locks off, with preservation of locked notes counted on realised MIDI note tuples by an oracle
written separately from the product. (superseded 2026-12-09, owner decision "Exploratory, dev briefs": read "none
compares, at a matched provider budget," for "none compares, on fresh withheld briefs and at a matched provider
budget,". The planned study does not close the withheld-brief gap either: its briefs are written by the project's own
research session; see study400-exploratory-design.md rev b (6f54dedb2) section 12.2.) Closest: SeraEdit
(doi:10.1016/j.softx.2026.103158), which already compares scoped, protected, validated patches with a full rewrite and
reports the protection/completion trade-off. So D1 cannot claim the scoped-vs-whole contrast, protected-scope validation
or the trade-off as new. What remains: (a) the lock-on vs lock-off ablation at an identical request template (closest:
arXiv:2609.04061, a preservation instruction in code, no enforcement arm); (b) an oracle-counted preservation endpoint
on realised MIDI with a stated product-oracle agreement rule; (c) fresh briefs sealed outside engineering, under a
registered protocol (withdrawn 2026-12-09: under the exploratory design (owner decision "Exploratory, dev briefs",
2026-12-09), D1 (a) and (b) remain as exploratory evidence only. Like SeraEdit's, this study's tasks are author-written
development tasks, so the fresh-brief gap stays open). The SeraEdit re-read confirms the matched-budget and fresh-brief
gaps: SeraEdit states it is not an equal-call-budget comparison, and its tasks are author-written development tasks that
overlap its pilots. D1 adds wrong refusal as a secondary. If W is the `aisong` route, SAFEdit (arXiv:2604.25737) and the
matched-budget studies must be cited as prior and contrary evidence; At Equal Inference Cost (arXiv:2609.04217) only
with its identity flag (the v1 date does not match the id's month; unresolved), or rely on arXiv:2604.02460.

**D2 (CS-11).** Among the works examined, none compares, under identical exact locks, explicit declared context given
to one native generator against the same generator without it, with oracle-counted preservation and a primary chosen
from a free pilot before registration. Implicit context conditioning is standard: Composer's Assistant 2
(arXiv:2407.14700) and MIDI-GPT (doi:10.1609/aaai.v39i2.32138) infill tracks or bars conditioned on the rest, with
controls. MuseCPEval (arXiv:2512.14629) offers audio-domain preservation metrics, validated on 500 planted pairs and 11
valid listeners; it has no note-exact preservation count on realised MIDI. D2 cannot claim context-conditioned
infilling, held-fixed regions or preservation metrics for music editing as new. What remains: the explicit declared
context contrast on one native generator under exact locks, the native-vs-AI-planner step (arm D, closest SeraEdit),
and the prospectively chosen, oracle-checked endpoint. A continuity endpoint is checked against MuseCPEval and SMEBENCH
(arXiv:2610.36715) before it is defined.

**Q2 (both designs).** Among the works examined, none checks a music product's own edit-preservation and scope-check
counts field by field against a separately written oracle, with hand-computed goldens, planted-error mutation fixtures
and a "measurement not agreed" rule. Closest: StruSpec (doi:10.31224/7995), which validates a music-program checker
against an official runtime and an independent semantics. Not that Groove (arXiv:2505.08203) has symbolic unit tests
of request constraints, checked against one drummer on 31 development items (TPR 89%, TNR 94%); it does not test
preservation. Independent re-implementation as a validation method is not new; only its application to these
preservation measures under a prospective agreement rule is.

Do not claim: "first" anything; that scoped or protected LLM music editing is new; that locks beat whole regeneration
in general (RevGuard and SeraEdit show a trade-off; arXiv:2609.05779 shows whole-file generation winning in code);
that role decomposition helps at matched budget; that a preservation metric is validated by listening.

## 10. Status 2026-12-09

Times are EST.

- **O13 asked** (R05 memo, section 8.1 above). The owner's reply, relayed verbatim by the PM (about 19:45): "can we
  do both and spend the full 400?" This is a question, not a choice. Research then sized option 3 at 400 USD (section
  8.2).
- **PM recommendation: staged commitment.** The PM recommended staging, with option 1 first and the rest of the money
  held uncommitted (PM tracker note: "staged option 1 + hold ~340"). (superseded 2026-12-09: the option 1 shape is
  no longer the target; nothing is committed beyond a 28 USD pilot, and T1 sets n; see study400-funding-triggers.md
  and its amendments 001 and 002.)
- **Owner decision on the staged plan.** The owner approved the PM's staged plan, relayed verbatim by the PM (PM
  session, about 20:30): "i agree, as you recommneded". As relayed, it means:
  1. No budget commitment now. The split (D kept or not; n = 100 or 150; whether the paid family runs) is decided
     after the free A5 pilot and the stage-2 results.
  2. The working target for brief writing and engineering is the option 1 shape at n = 150 with D, on one shared
     sealed brief set. About 130 briefs are needed in any case, and about 195 for the full design. (Superseded 2026-12-09b: n is set by the sealed T1 rule, 100-150 when F2 is funded; planning view n = 110 with D; briefs written in two tranches of 140 and 210 at 1.4 per included brief. See rev14-new-study-protocol-draft.md sections 9.1 and 13.) (superseded 2026-12-09: "n = 110 with D" is not reached at planning prices under T1; the T1 grid gives Release at 0.60 USD per cell, n = 120 without D at 0.40 per cell, and D kept at n >= 100 only if 578m + 160d <= 278.8; see option3-400-proposal.md, "T1 grid".)
  3. The outcome-blind trigger for adding the paid family is written down now (below).
  4. Engineering: the scoped paid request builder (S, W and S-nolock templates) becomes a backlog feature now. The
     arm-D planner path and the continuity oracle are held until A5 shows they are needed.
- **Still open.** The split itself (option 3 question, section 8.2), O01-O12 and O14-O17. Nothing is registered or
  funded. O17 (budget activation at P08) is still needed before any paid call. (superseded 2026-12-09: O01 and O14
  are decided; the split is decided by the triggers T1-T6, not chosen; the pilot cap is 28 USD; see the entries at
  the end of this file.)
- **Owner decision on the brief source (2026-12-09, owner via the PM session, verbatim).** "Exploratory, dev briefs".
  The 400 USD study is planned as a pre-specified exploratory study on development briefs written by the project's
  research session. There is no withheld set and no confirmatory claim. The withheld-brief design is dropped. The paid
  pilot (cap 28 USD) stays. Any paid block beyond it is planned, subject to the owner's funding decision; no figure is
  decided. The owner's money and listening questions are still open. See study400-exploratory-design.md rev b (6f54dedb2).

**Research's outcome-blind trigger for adding the paid family (F2).** Fixed before any 400 USD study outcome exists.
- Allowed inputs only: (a) A5 informativeness as the protocol defines it (on the nine dev briefs, before
  registration); (b) RC1 cost per cell (section 1.1); (c) the paid pilot's fidelity and stop checks (cost, validity,
  refusal mechanics; option 3 pilot stops and final-n rule).
- Never an input: any primary or secondary outcome of the 400 USD study itself, in either family, and no RC1 effect or
  p value.
- The decision to add F2 is recorded with its inputs before the withheld brief set is opened. (superseded 2026-12-09,
  owner decision "Exploratory, dev briefs": there is no withheld brief set. The research-written brief list is frozen
  by sha256 before A5 if ready, and in any case before any A5 output is read and before the paid pilot's first send.
  The sealed rule gives Release; a paid block runs only if the owner chooses it in the one decision record, planned,
  subject to the owner's funding decision. See study400-exploratory-design.md rev b (6f54dedb2) sections 0 and 7.)
- **Concrete criteria: pending.** They come in `discordance-yield.md`, which was not committed when this was written.
  (superseded 2026-12-09: T1-T6 are adopted and sealed, with amendments 001-004; see study400-funding-triggers.md and
  "O14 decided" below.)

## 11. Pending inputs

- `discordance-yield.md`: not committed. Pending: the concrete trigger criteria (section 10) and any discordance and
  yield estimates. (superseded 2026-12-09: committed at 4af3bc467; its T1-T6 are adopted, see "O14 decided" below.)
- `option3-400-redteam.md`: not committed. Pending: red-team findings on option 3 and their dispositions.
  (superseded 2026-12-09: committed at 315f27e97; dispositions are in option3-400-proposal.md, change log.)
- `design-gap-routes.md` section 6 (Route C, W whole-song template): in the working tree, not committed. Pending.
  (superseded 2026-12-09: section 6 is committed; see design-gap-routes.md section 6.)

### O14 decided: funding triggers and pilot cap (2026-12-09 evening, owner via the PM session, verbatim)

Owner: "Approve both (Recommended)". The trigger criteria T1-T6 in
`docs/lab/research-review-audit/discordance-yield.md` (commit 4af3bc467) are adopted as written: the paid family F2 is
funded only if T1-T5 all hold, T6 governs arm D, and an unknown trigger counts as not met. A cap of up to 20 USD from
the 400 USD study is approved for the paid pilot (16 USD) and the test-retest sample (3 USD) on dev briefs, before
the funding decision. (superseded 2026-12-09: the cap is 28 USD by amendment 001, and the pilot design is option (f)
by amendment 002; see study400-funding-triggers-amendment-001.md and -002.md.) It runs after X06, because it needs the scoped request builder. Correction: research's
condition 1 in the PM message said "about 60 USD is released now"; the approved amount is 20 USD, and nothing else
is released before the funding decision. The precise dated rule (study400-funding-triggers.md) is sealed by its
commit before A5.

### Pilot cap raised (2026-12-09 evening, owner via the PM session, verbatim)

Owner: "Raise the pilot cap to $28 (Recommended)". The paid pilot plus the T3 retest may use up to 28 USD of the 400
USD study budget, after X06, in place of 20 USD. Recorded as amendment 001 to the sealed trigger rule
(research-review-audit/study400-funding-triggers-amendment-001.md); the sealed file at aa9786350 is not edited.

### O01 decided: F2 primary endpoints (2026-12-09, owner via the PM session, verbatim)

Owner: "H2 and H3 (Recommended)". The F2 primary family is H2 (S vs W on E) and H3 (S vs S-nolock on E), Holm m = 2,
as in outcome 1 of the sealed funding rule (study400-funding-triggers.md at aa9786350, section 1). H1 (P) becomes a
tested F2 secondary; that family is the acceptable-as-is rate, the full preservation rate and H1, Holm m = 3. If the
triggers give "H2 alone", H2 is tested alone at two-sided alpha 0.025 (sealed rule, section 5). Earlier text in
sections 3, 7 and 10 that names H1 + H2 as primary or O01 as open is kept as written and is superseded by this entry.
The protocol is rev14-new-study-protocol-draft.md rev 2026-12-09c.

## Repeat-run guard: owner decision (2026-12-09)

Owner answer relayed verbatim by the PM: "Keep as is (Recommended)". The 8 pilot repeat runs (T3 retest) stay as
sealed, with no guard; no amendment. The residual risk is a retest cell above about 0.91 USD at m = 0.49
(t1-grid-redteam.md (git history, 1bda1bbfc) finding 7). Amendments 003 (d85fcbb1f) and 004 (1bda1bbfc) are the only additions to the sealed
rule since amendment 002.

## Consistency notes 2026-12-09

Research, 2026-12-09 (EST). Inline "(superseded 2026-12-09: ...)" notes were added where this register still showed
an earlier n, budget, pilot cap, primary family, option 1 shape, price, MG id or pending input. No earlier text was
removed or reworded. No run output was read.

Yardstick: F2 primary H2 + H3, H1 a tested secondary (O01); pilot cap 28 USD (amendments 001 and 002); n set by the
sealed T1 rule, 100-150 when F2 is funded; T1 grid in option3-400-proposal.md (Release at 0.60 USD per cell, n = 120
without D at 0.40, D kept at n >= 100 only if 578m + 160d <= 278.8); amendments 003 and 004 add the D pilot-step
guard; repeat-run guard declined; arm D held until A5; MG-1110 is the overlap-audit tool; both paid primaries
underpowered under central assumptions (h2-h3-power-check.md); briefs in two tranches, slots 1-140 and 141-210, at
1.4 written per included brief.

Status words. The CS table and section 3 status lines were checked against manuscript-study400-consistency.md. Its
finding 3 is about manuscript Section 1, not the table. The table statuses are in its part C (findings 9-12). Notes
5, 9, 11-14, 18, 21 and 23-26 below carry those status words: CS-1 "Family F2 (paid)", CS-2 "Family F2, primary H3", CS-3,
CS-5 and CS-6 "not in the 400 USD study", CS-11 "Family F1". The rows are kept; only notes were added.

Notes added (48):

| # | Section | Stale statement | Current fact |
|---|---|---|---|
| 1 | Header, inputs | Route C (design-gap-routes.md section 6) not committed | Committed; still not merged here |
| 2 | Header, pending | discordance-yield.md and option3-400-redteam.md not committed | Both committed (4af3bc467, 315f27e97) |
| 3 | 1, Power | No confirmatory design below 60 briefs | F2 funded only at n >= 100 (T1) |
| 4 | 1.1, study cell table | S, S-nolock 0.30 per cell | 0.60 per cell (amendment 002) |
| 5 | CS-1 status | PRIMARY in the REV-14 draft | Family F2 (paid), H2 with H3 primary, H1 secondary |
| 6 | CS-1 n | Target 100, range 60-150, 130 written | T1 sets n, 100-150; two tranches at 1.4 |
| 7 | CS-1 cost | 126 / 159 planned, 239 committed, 161 headroom | Only the 28 USD pilot; T1 grid outcomes |
| 8 | CS-1 risks | H1 primary, H2 carries the question | H1 secondary; both primaries underpowered |
| 9 | CS-2 status | Dropped first under the final-n rule | Family F2, primary H3; T3/T4 else H2 alone |
| 10 | CS-2 cost | 0.30 per brief, n 60-150 | 0.60 per cell; F2's n by T1 |
| 11 | CS-3 status | Can use CS-1 headroom | Not in the 400 USD study |
| 12 | CS-5 status | Can use CS-1 headroom | Not in the 400 USD study |
| 13 | CS-6 status | Can use CS-1 headroom | Not in the 400 USD study |
| 14 | CS-11 status | Candidate, working target | Family F1; D held until A5 (T6, amendments 003, 004) |
| 15 | CS-11 n | At least 60, up to 150 | F1 full brief count; F2 n by T1 |
| 16 | CS-11 cost | D 20-59 at n 60, 60 at n 150 | D held; kept only if 578m + 160d <= 278.8 |
| 17 | CS-11 prerequisites | Arm-D planner path = proposed MG-1110 | MG-1110 is the overlap-audit tool |
| 18-20 | 4, CS-1 row | primary; 100 (60-150); 126 (159) | F2 status; T1 n; 28 USD pilot only |
| 21-22 | 4, CS-2 row | candidate inside CS-1; +18-45 | F2 primary H3; 0.60 per cell |
| 23-25 | 4, CS-3, CS-5, CS-6 rows | candidate | Not in the 400 USD study |
| 26-28 | 4, CS-11 row | candidate, working target; 60-150; D 20-64 | Family F1; full brief count; D rule |
| 29 | 4, Budget fit | 239 committed, 161 headroom choice | No headroom choice; T1; no second study |
| 30 | 4, option 3 paragraph | Planned 283, committed 363 | T1 grid outcomes |
| 31 | 7, closing paragraph | None of O01-O11 answered; question 4 n | O01, O13, O14 decided; T1 n |
| 32 | 8.1, after the table | Option R and M figures | Staged two-family design; T1; 28 USD pilot; D held |
| 33 | 8.1, R05 recommendation | S-nolock dropped | S-nolock in F2 as H3; F2 by triggers |
| 34 | 8.2, split heading | Recommended split at n = 150 | No split committed; T1 grid outcomes |
| 35 | 8.2, spend | Actual spend about half of planned | Removed after RT-02; 0.60 prices |
| 36 | 8.2, final-n rule | Drop D, then S-nolock, n 60-150 | Sealed T1 with K; failure is Release |
| 37 | 8.2, briefs | About 195 written (130 at n 100) | Two tranches, slots 1-140 and 141-210, at 1.4 |
| 38 | 8.2, power | 0.76 / 0.91 on Wilcoxon | Both primaries underpowered (h2-h3-power-check.md) |
| 39 | 8.2, owner question | Splits 1-3 with 283/363 etc. | No split chosen; triggers decide; T1 sets n |
| 40 | 8.3, new ids | MG-1110 arm-D planner path | MG-1110 is the overlap-audit tool |
| 41 | 10, PM recommendation | Staged option 1 + hold about 340 | Option 1 shape not the target; 28 USD pilot; T1 |
| 42 | 10, item 2 | Earlier note: planning view n = 110 with D | Not reached under T1; T1 grid outcomes |
| 43 | 10, still open | Split, O01 and O14 open | O01, O14 decided; triggers decide the split; 28 USD |
| 44 | 10, trigger | Concrete criteria pending | T1-T6 sealed, amendments 001-004 |
| 45 | 11 | discordance-yield.md not committed | Committed 4af3bc467; T1-T6 adopted |
| 46 | 11 | option3-400-redteam.md not committed | Committed 315f27e97; dispositions in the change log |
| 47 | 11 | design-gap-routes.md section 6 not committed | Committed |
| 48 | O14 decided | 20 USD pilot cap, 16 + 3 USD | 28 USD (amendment 001); option (f) (amendment 002) |

Not annotated: the verbatim owner and PM quotes (sections 7, 8.1, 8.2, 10), rejected designs (section 5, still
valid), and the earlier "Note 2026-12-09" lines in CS-1 and CS-2, which are already current.

## Candidate questions as the main paper stated them (moved 2026-12-23)

Moved word for word from Section 10.3 of `manuscript.md` on 2026-12-23. Section, slot and item numbers in it are the main paper's. Its numbers are checked with `../research-review-audit/candidate-studies-number-lineage.tsv`.

**Status on 2026-12-12.** Families F1 and F2, the 28 USD pilot and the funding-trigger rule described in this
subsection, its table included, belong to an earlier draft and are kept as a record. On 2026-12-10 the owner answered the open choices of a newer
draft and confirmed that the old funding rule does not apply to it (rulings §107, §123). The newer draft
(`research-review-audit/agents-1210b/b105/part-1-design-v7.1.md`) asks one question: on fresh briefs, does access to typed
musical tools raise the share of songs that pass independent checks, against the same plan-only workflow under equal
maximum resources? It is labelled exploratory and has its own pilot and funding rules. It is not registered. The owner held
it on 2026-12-11, and it had not started when the experiments ended (item 66).

The questions in this subsection are untested hypotheses. The design facts below describe a plan; no part of the study
has run. The study is a draft: its design and primary are not registered and not sealed, and its primary is being
reconsidered (below). What is sealed is only the funding-trigger rule (`research-review-audit/study400-funding-triggers.md`
at aa9786350, with amendments 001-004), which decides whether a paid family is funded and fixes no primary or endpoint.
No money is committed. The owner approved a cap of up to 28 USD for a
paid pilot, to be spent only after budget activation (O17, the owner's separate budget activation in the readiness
tracker, `candidate-studies.md` Section 7). The owner approved a staged plan with two families on one
set of fresh briefs, then chose to run it as a pre-specified exploratory study on development briefs (2026-12-09). On 2026-12-10, after RC1 was declared a dry run,
the owner steered the study toward typed musical tool access: whether the product's in-process song tools improve full MIDI songs. Research proposed,
as a candidate single primary, tools against plan-only on full songs with the same model, briefs, budget and seeds,
after the tool route's loop-limit failure is fixed and qualified in the next engineering round. The newer draft follows this steer. No
primary is registered; any change is recorded in a dated amendment before any outcome is read or any study money is spent. The F1 and F2 design
below is the earlier draft; its scoped-regeneration question is left for a later
study. The O-min pilot and the T1b and RR bench lines are design input only (Section 6.4). There
is no withheld set. Every brief is written by the project's research session, an AI agent session (Claude Code) that
also wrote the request templates. That agent is of the same model family as the model under test, so briefs and answers
may share wording habits, and it wrote this report, knows the planned engineering backlog changes and will write the briefs
knowing both; the direction of either effect is unknown. Before the freeze the briefs will be checked for overlap with RC1's tuning prompts, the
product's prompt kit and the request templates, but not with RC1's holdout prompts, which stay sealed. The session freezes the list by its sha256 before the free pilot A5 (the free engine-only pilot below) if the list is ready, and in any
case before it reads any A5 output and before the first paid pilot call; the report gives the freeze date against A5.
The list order comes from a hash of the frozen list. The author could compute that hash before freezing, so it could in
principle have reworded briefs to change the order or which briefs fall inside n; nothing prevents this. F1 (CS-11)
compares engine-only (no model) basic regeneration (B) with the same generator given declared context (C), at 0 USD; its
endpoint is chosen after A5, a free nine-brief engine-only pilot. F2 (CS-1 with CS-2) is the paid family: scoped
regeneration under locks (S) against whole-song regeneration (W) and against the same scoped request without locks
(S-nolock), on the note edits needed to reach an acceptable export (E). E counts note insertions and deletions, a
changed note counting two. It is a fixed repair price, not a model of an editor's effort. Both this count and the check of locked notes (P) compare exact note tuples (track, pitch, onset, duration, velocity), so a one-step velocity change counts, while tempo, controller and
chord-symbol changes are not seen. Each contrast is reported as a paired difference
with a 95% interval, led by the difference in the share of acceptable exports; p values are descriptive, with no
multiplicity family. A paid planner arm D for F1 is held until A5. The study's arms B, C and D are not RC1's arms C and
D. A paid pilot runs on 10 development briefs, within 28 USD. The sealed funding-trigger rule then gives "Release": under it no paid
family is funded by the rule and its held money is released, because no withheld set exists. The owner's one decision record can still override that outcome: a paid block runs only if the
owner chooses it there, on arithmetic planned to be fixed before A5, at a planned 60 to 150 briefs.
Results will hold for this list of research-written briefs only. No main-list brief carries a user-written theme: every pitched track takes its melody from an engine, so the study
does not cover edits to themes a person wrote. The briefs are written before the next engineering round changes the engine. They are re-checked on its qualified
release, and a brief that then fails is dropped in list order and never replaced, so n can shrink. The candidate register (`candidate-studies.md`) keeps
the other questions below. In every candidate the unit is one brief (or one album); seeds, repairs, tracks and files are
nested in it, and endpoints would be measured on realised notes by an independent checker, never on declared metadata.

| Candidate | Question | Status in the register |
|---|---|---|
| CS-1 Scoped vs whole-song regeneration | When a user asks to change one part of a song, does scoped regeneration under locks need fewer note edits to reach an acceptable export than regenerating the whole song (H2, the headline estimate), and does it keep locked material intact more often (H1, a secondary estimate)? | Family F2 (paid), exploratory. Paired differences with 95% intervals, led by the acceptable-export share; planned, subject to the owner's funding decision: runs only if the owner funds a block at the decision moment |
| CS-2 Locks vs scope instruction only | Is any scoped benefit due to the workspace locks, or only to telling the model the scope? | Family F2, exploratory (S vs S-nolock on E); run only if two pilot counts allow it: the within-arm noise count (trigger T3) and the share of lock refusals (trigger T4). These are not the studies T1 and T2 |
| CS-3 Plan-first vs direct notes | Do briefs meet more independent explicit constraints when the LLM writes an MGL plan that the engines realise than when it writes notes directly? | Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set); needs a direct-notes arm and its validator |
| CS-4 Plan vs seed vs engine | How much note-level variation comes from the plan, the seed and the engine family? | Candidate; a 0 USD option. Seed against engine and theme: exploratory answer for 28 plans on a later build (RP-729); a plan changed the metrics more than a seed did (Section 5.8); how the variation splits between plan, seed and engine is open |
| CS-5 Located repair vs resampling | After a failed plan, does one located repair fix more independently checked constraints than a generic repair or a fresh sample at equal cost? | Partly answered after the runs, for accepted plans against a fresh sample only (Section 7.2, Revision). Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
| CS-6 Tool grounding | Do read-only tools help the model locate planted musical faults better than no tools, or than the same facts pasted into the prompt? | Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
| CS-7 Roles vs single agent | Do coordinated role agents reduce cross-track constraint errors compared with one agent following the same role partition at the same token budget? | Precision study only; rejected as confirmatory (over the cap) |
| CS-8 Metric validity | Which metrics respond to their stated construct, stay invariant where declared, and agree with an independent checker on material the system did not write? | Candidate; 0 USD; must finish before any paid study scores outcomes |
| CS-9 MIDI interoperability | Do exports read back identically through independent parsers and named applications, and which events are lost? | Candidate; 0 USD |
| CS-10 Workspace integrity | Under crashes, stale revisions and concurrent edits, does the workspace refuse what it should, accept legal edits and recover every committed revision? | Candidate; 0 USD. Parts have exploratory answers: stopped processes (E08), built pairs of edits (RP-543, Section 3.6) and reading stored versions back (RP-545); a power cut and real disk errors do not |
| CS-11 Basic vs contextual regeneration | With identical locks and the same generator, does contextual regeneration do the requested edit better than basic lock-and-replace? | Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules |
| CS-12 Tool use on full songs | With the same model, briefs, budget and seeds, do full songs made with the product's in-process musical tools meet more independently checked constraints than plan-only songs? | Close to the question of the newer draft (status note above); not registered, not started |

**Rejected designs.** The register rejects pooling RC1 with the new study or using RC1 effects as confirmatory evidence;
choosing questions by RC1 p values or by attractive songs; reusing RC1 tuning or holdout prompts as evaluation briefs;
counting seeds, files or repair turns as independent units; product metrics as primary endpoints without an independent
checker; an LLM judge as the primary endpoint; human listening as a confirmatory primary (a later blind listening by the owner is a private check and is not cited); an album study (about 45 USD
per album pair, so 10 album pairs, about 450 USD, exceed the cap); any design under 60 briefs; n above 150; a second paid study beside the
chosen design; and using any outcome of the study itself to decide whether to fund its paid family, beyond the pilot's
trigger values (cost, technical failure, the within-arm noise count T3 and the lock-refusal share T4; none is a contrast
between arms). The paid block, if funded, is planned at 60 to 150 briefs.

**What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell, the
share of cells the request guard refused (a cost refusal, not a lock refusal) and within-arm test-retest may appear only
as labelled sensitivity rows beside the funding triggers. They never change a trigger value and never set n. No contrast
between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no matched W or S-nolock arm. The study
reports intervals, not tests. Under the protocol's assumptions (not data; the true values are unknown), at n = 100 the
95% interval for the difference in the share of acceptable exports would be about 0.10 to 0.26 wide in all (about plus
or minus 0.05 to 0.13), depending on how often the arms differ (discordance D of about 0.07 to 0.43; normal half-width
1.96 sqrt(D/n), which tracks the Newcombe method 10 mean half-width within about 0.006: research grid in
research-review-audit/agents-1210b/b85r6/part-7-8.md section 8.2 and research-review-audit/agents-1210b/b98/part-2-stats.md). A modest share of refused scoped plans can move the H2
estimate to zero or past it. An interval that includes zero will be reported as compatible with no difference and with
differences up to its ends, never as equivalence. The free F1 contrast is limited by how few briefs differ between arms,
not by money: at n = 100 its interval would be about 0.06 to 0.14 wide under the same assumptions (D of about 0.02 to 0.13, same formula). RC1 data are never a
test set for the 400 USD study (Section 9, item 20). The same holds for the later exploratory studies of Section 6.4:
they inform feasibility and mechanics only, and the study uses fresh briefs and seeds.

## Merged from docs/lab/paper/researchquestions.md (RP-223 wave 1, 2026-12-10)

This section holds the full text of `docs/lab/paper/researchquestions.md` as it stood before RP-223 wave 1; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Research questions

Primary: Under matched tasks and resource constraints, what measurable controllability, structural adherence, validity and reproducibility advantages or disadvantages arise from combining general-purpose LLM agents, MGL and deterministic symbolic engines? No participant data or listening outcomes.

Update 2026-12-03: the questions are kept as first written. Each now carries a "Node scope" line stating what its
argument node (docs/lab/paper/argument-nodes/C##.md, Claim (final) and Qualifiers) supports; no answer goes further.

#### RQ01 / C01 — Plan-and-compile architecture
Question: Under what conditions, if any, does the following hold? A structured planning and deterministic compilation pipeline can improve constraint adherence over direct note generation.

Test: Direct notation vs MGL+engines vs engines only; compare feasibility and brief adherence. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Two preprints with unisolated mechanisms suggest an advantage mainly where direct writing fails structurally (validity, bar bookkeeping); a plan-free LLM reads explicit key and time signature as well; the compiler's advantage is untested here (LLM arm blocked). <!-- node: C01 -->

#### RQ02 / C02 — Hierarchical representation
Question: Under what conditions, if any, does the following hold? Hierarchical musical plans can improve explicit long-form structural control.

Test: Flat vs hierarchical plan with matched brief and resources. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Evidence is from trained symbolic generators (association, few unreplicated studies); no study tests LLM-written form plans. Update 2026-12-12: RC1 E02 (exploratory) compared 24 full plans, written in an agent session, with the same plans without sections; the flat arm could only score 0, and 14 of 24 full plans scored above it. A flat arm that can score, draft-then-encode and staged briefs are untested. <!-- node: C02 -->

#### RQ03 / C03 — Procedural engines
Question: Under what conditions, if any, does the following hold? Procedural generators complement general-purpose LLMs without requiring specialized model training.

Test: Compare representative engine families and direct LLM under matched tasks. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Engines can serve as realisers (constraints by construction, reproducible from plan and seed); complementarity with an LLM is unmeasured. <!-- node: C03 -->

#### RQ04 / C04 — Role specialization
Question: Under what conditions, if any, does the following hold? Specialized agents may improve multitrack coordination under matched inference budgets.

Test: Single generalist vs role agents vs uncoordinated roles; match resources. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Separate specialized agents gained only conditionally in the literature (parity or loss at matched budgets in most comparisons); the matched arm is blocked. <!-- node: C04 -->

#### RQ05 / C05 — Tool grounding
Question: Under what conditions, if any, does the following hold? Executable musical tools can reduce unsupported revision diagnoses.

Test: No tools vs precomputed facts vs tool calls; diagnose seeded faults. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Text and code evidence only; musical diagnoses are untested, validators err both ways. <!-- node: C05 -->

#### RQ06 / C06 — Bounded revision
Question: Under what conditions, if any, does the following hold? Bounded critique and revision can improve specified constraints without necessarily improving aesthetics.

Test: No revision vs random matched proposals vs critique; report failures. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only with a sound deterministic check the reviser cannot edit, for the checked constraints; resampling is a competitive baseline; musical quality untested. <!-- node: C06 -->

#### RQ07 / C07 — Transactional edits
Question: Under what conditions, if any, does the following hold? Revision-aware edit contracts can preserve accepted composition state under conflicting proposals.

Test: Inject stale, invalid and locked-track proposals; verify state hashes. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only at the checked granularity and at the cost of refusing valid proposals (false refusals unmeasured). <!-- node: C07 -->

#### RQ08 / C08 — Representation interoperability
Question: Under what conditions, if any, does the following hold? Editable symbolic outputs can support deterministic roundtrip and cross-tool inspection.

Test: Roundtrip representative fixtures; measure event differences and unsupported semantics. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Formats are readable by named tools and roundtrip differences are enumerable; deterministic or lossless roundtrip is not claimed. <!-- node: C08 -->

#### RQ09 / C09 — Persistence
Question: Under what conditions, if any, does the following hold? Versioned workspace persistence can improve computational recoverability and provenance.

Test: Crash injection, archive roundtrip and deterministic replay. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Designed, not measured: recovery, exact restore of stored states, draft isolation; history records changes, not causes. <!-- node: C09 -->

#### RQ10 / C10 — Local-first architecture
Question: Under what conditions, if any, does the following hold? Explicit offline and remote execution boundaries can reduce unnecessary network disclosure.

Test: Synthetic canary tests, traffic inspection, threat model; no privacy guarantee. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Design rationale only; no privacy guarantee; minimization does not bound inference. <!-- node: C10 -->

#### RQ11 / C11 — Provider comparison
Question: Under what conditions, if any, does the following hold? A provider-neutral layer enables scoped local-versus-remote comparison.

Test: Compare pinned Claude and Qwen versions only with authorization; otherwise existing logs and mocks. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Can make comparisons of stated configurations more interpretable, not comparisons of locality (local versus remote); untested. <!-- node: C11 -->

#### RQ12 / C12 — Resource governance
Question: Under what conditions, if any, does the following hold? Budget reservation and bounded calls can improve operational predictability.

Test: Offline mocked failures, resource ceilings and existing approved logs. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Bounds spend by construction and exposes detectable incompleteness; no net predictability gain measured. <!-- node: C12 -->

#### RQ13 / C13 — Metric validity
Question: Under what conditions, if any, does the following hold? Symbolic metrics are diagnostics rather than universal musical-quality measures.

Test: Reuse MG-287; invariance, known groups, adversarial optimization and missingness. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Open (RP-130, RP-150): diagnostics of selected constructs, each needing a matched reference; exploitable under strong optimisation. <!-- node: C13 (open) -->

#### RQ14 / C14 — Multiobjective optimization
Question: Under what conditions, if any, does the following hold? Pareto search can retain distinct tradeoffs better than an unqualified single score.

Test: Same candidate pool; Pareto vs scalar ranking and sensitivity analysis. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only when few objectives genuinely conflict and the pool populates the front; better music not shown; X7 missed the condition. <!-- node: C14 -->

#### RQ15 / C15 — Harmony and motif
Question: Under what conditions, if any, does the following hold? Explicit harmonic context and motifs can improve defined melody-structure measures.

Test: AI hooks vs engine leads vs hybrid; all lead tracks and held-out briefs. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Plans make melody-structure measures controllable and checkable against reference bands (guards, not quality); ranges make crossing checkable, no evidence they reduce collisions. <!-- node: C15 -->

#### RQ16 / C16 — Rhythm and expression
Question: Under what conditions, if any, does the following hold? Explicit rhythmic and expressive parameters can improve control of measurable performance attributes.

Test: Measure requested timing, density and velocity; no perceptual claims. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Attributes become settable and measurable by construction; reported as fidelity to style-relative ranges; no quality claim. <!-- node: C16 -->

#### RQ17 / C17 — Full-song structure
Question: Under what conditions, if any, does the following hold? Section-level plans can improve measurable full-song brief adherence.

Test: Use P0/P1 as exploratory; sealed holdout for length, sections, recurrence, transitions. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Section plans make full-song targets checkable outside the generator; whether LLM-authored plans improve adherence or the music is untested. <!-- node: C17 -->

#### RQ18 / C18 — Album structure
Question: Under what conditions, if any, does the following hold? A shared album plan can coordinate measurable cross-track constraints while retaining diversity.

Test: Shared bible vs independent songs vs shuffled order; no perceived coherence claims. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): An album plan could state and check album-level constraints with reported error; perceived coherence, heard links and diversity are not claimed. <!-- node: C18 -->

#### RQ19 / C19 — Originality risk
Question: Under what conditions, if any, does the following hold? Provenance and similarity screening support auditable overlap-risk assessment, not proof of originality.

Test: Synthetic positive/negative controls; lawful reference material; error rates. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): An auditable record of the deterministic part and a near-literal top-line screen at an unmeasured error rate; not overlap-risk assessment, originality, lawful use or quality. <!-- node: C19 -->

#### RQ20 / C20 — Reproducibility
Question: Under what conditions, if any, does the following hold? An openly documented hybrid platform can serve as a reproducible computational research instrument.

Test: Independent replay, artifacts, build environment and novelty matrix; report limitations. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): The deterministic offline path can be re-executable and inspectable; LLM results are recorded, not reproducible; repetition is not replication. <!-- node: C20 -->
