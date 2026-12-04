# Feature Specification: Argument node C14 (Pareto retention versus an unqualified single score)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-131)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-131 Argument C14. After the C14 evidence tasks RP-090..RP-093, write the C14 node to
docs/lab/paper/argument-nodes/C14.md (create it; do not edit argument-map.md). Six fields, about 250 words or fewer:
final wording; warrant; qualifiers; strongest counterargument with rebuttal or concession; experiments X1-X7 bearing on
it (X7 stated honestly); edges to other claims. Adversarial check and manuscript update are done by the lead."

## Context and baseline

Umbrella: `specs/rp-002-argument-nodes` (node = six-field block of about 250 words or fewer; strongest counterargument
= the entry in `counterarguments.md` that would defeat the most reasons, ties to the one with music evidence).
`argument-map.md` row C14 (task RP-131) is `pending`; C14 sits in pillar P5 "Bounded operation and honest evaluation"
with C10-C13 and C19, with the provisional edge "P3 needs P5: diagnoses rest on metrics that are diagnostics (C05, C06
-> C13). Selection keeps trade-offs (C14)". The map's known weak points list "C14: in X7 the composite score was no
better than a random ranking". The current revised claim in `lit/C14.json` (after f274dff4) is conditional: when
objectives genuinely conflict and are few, Pareto search with diversity maintenance can retain trade-offs a fixed
weighted sum discards; with many objectives dominance stops discriminating (Allmendinger et al. 2022); other
scalarizations (Chebyshev, epsilon-constraint) reach non-convex points, so "single score" means a weighted sum; and X7
found the condition unmet. `counterarguments.md` C14: a chosen weighted or lexicographic score may be adequate and more
interpretable; Chebyshev or epsilon-constraint scalarizations reach non-convex points; with ~100 metrics almost every
candidate is nondominated; diversity filters depend on unvalidated similarity measures. The only experiment bearing on
C14 in `experiments.md` is X7 (RQ14): pools of 10 candidates on 5 objectives; median 8 of 10 nondominated (range 5-10);
0.68 of nondominated candidates outside the composite's top 3 (95% 0.64-0.71) against a random-ranking 0.70
(permutation P = 0.15); composite vs random weightings median Kendall tau 0.42; within-brief objective correlations
near zero (median |rho| <= 0.22); it does not show that Pareto search finds better music. Reason statuses: R1
(conflict) 2 counted, 0 direct; R2 (set versus point) 3 counted, 1 direct by matrix label; R3 (one elite per region)
3 counted, overlapping authors, 0 direct; R4 (unknown values) 3 counted, 0 direct. Existing node files (C01, C03, C05)
in `docs/lab/paper/argument-nodes/` give the house format.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is the final wording the original claim or the conditional one? → A: Conditional, based on the current revised
  claim: when objectives genuinely conflict and are few, nondominated selection with diversity maintenance can retain
  trade-offs that one fixed weighted-sum score discards; the wording adds that the paper's own X7 did not meet the
  condition. The exact sentence is set after Phase B.
- Q: Which counterargument is strongest? → A: The `counterarguments.md` C14 entry, which bears on R1 (conflict may be
  weak), R2 (other scalarizations and weight sweeps recover trade-offs; many objectives make dominance useless) and R3
  (diversity needs a valid similarity measure), and has music evidence in the paper's own X7. Response: concession on
  many objectives and on X7; rebuttal on scope (the claim compares one fixed weighted sum, which X7's composite was).
- Q: Which experiments are listed? → A: X7 only, with its numbers and its explicit non-findings (no better music; ND
  exclusion at the random rate; near-zero correlations, median |rho| <= 0.22, read as neither conflict nor agreement; composite weights never varied). X1-X6 do not test selection per
  `experiments.md`; the node says "only X7 bears". X6 is mentioned only if the edge to C13 needs it, not as C14 evidence.
- Q: Which edges are named? → A: C13 (objectives are diagnostics, not quality; C14 depends on it), C06 (bounded revision
  selects among candidates; C14 qualifies its selection step), C05 (tools produce the metrics being ranked), and P5
  membership with C19 named only if supported; each confirmed or corrected.
- Q: What is the file format? → A: Markdown, heading `### C14 (RP-131) - <short title>` (2026-12-03, RP-002 T049:
  was `## C14`; all 20 nodes now use the `### C## (RP-1xx) - <short title>` form), six bold-labelled fields in the house order (`Final
  wording.`, `Warrant.`, `Qualifiers.`, `Counterargument.`, `Experiments.`, `Edges.`) as in C01/C03/C05, with
  "(unreviewed)" after each revision-3 merged work, ready for the lead to paste.
- Q: Which sources, counterargument and edges govern after the later review rounds? (checklist review 2026-12-03)
  → A: The node follows the reviewed state of `lit/C14.json` at writing time: the warrant cites only links that a
  review-round file counts (the reason statuses in Context are the baseline before RP-090..RP-093); a link merged but
  not yet counted by a review carries "(unreviewed)", and the marker is removed once a review round counts it (the
  delivered node, after rounds 3-6, has none). The RP-151 red team's objection (five nearly unrelated objectives and
  pools of ten cannot show a Pareto advantage) defeats more reasons than the `counterarguments.md` entry and is
  answered in the reviewed argument notes, so it replaces that entry as the strongest counterargument. The C05 edge
  is dropped (tasks.md T017: no dependency of C14 on C05 is shown); the node names C13, C06 and its P5 peers C10-C12
  and C19, a documented deviation from the expected edge set.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C14 holds, how narrowly, and what the paper's own test found (Priority: P1)

A reviewer opens the C14 node and sees the final, conditional claim wording; why the four reasons (objectives conflict;
a nondominated set keeps trade-offs a weighted sum loses; per-region elites keep distinct alternatives; unknown values
need explicit treatment) jointly support it; its scope limits; the strongest objection with its answer or concession;
and X7 stated as the paper's own weak result.

**Why this priority**: The node is the deliverable of RP-131 and the place where the paper must be honest that its own
experiment did not show a benefit.

**Independent Test**: `docs/lab/paper/argument-nodes/C14.md` has six fields, about 250 words or fewer, and every
statement traces to a counted or newly merged C14 link, a `counterarguments.md` entry or the X7 result.

**Acceptance Scenarios**:

1. **Given** RP-090..RP-093 are implemented, **When** the node is written, **Then** its warrant uses only their final
   links and argument notes, and links merged in revision 3 are marked "(unreviewed)".
2. **Given** X7 found near-zero correlations (neither conflict nor agreement) and composite top-3 exclusion at the random rate, **When** the experiments field is
   written, **Then** it reports 8 of 10 nondominated, 0.68 vs 0.70 and median |rho| <= 0.22, and says X7 does not show
   that Pareto retention helps or finds better music.
3. **Given** no study compares Pareto and scalar ranking for symbolic music candidates, **When** the final wording is
   set, **Then** it is conditional (few, genuinely conflicting objectives; against a fixed weighted sum) and claims
   retention of trade-offs only, not better music.

### User Story 2 - The node's edges fit the combined thesis (Priority: P2)

The lead needs edges naming other claims by ID so "selection keeps trade-offs (C14)" under "P3 needs P5" and the P5
grouping can be confirmed or corrected.

**Independent Test**: The edges field names each linked claim ID with a one-phrase relation.

**Acceptance Scenarios**:

1. **Given** the provisional dependency, **When** the node is written, **Then** edges to C13 (metrics are diagnostics,
   so objectives are diagnostics too), C06 (bounded revision selects among candidates) and C05 (tools produce the
   metrics ranked) are confirmed or corrected with a reason, and any further edge (for example C18 album diversity) is
   added only if the evidence supports it.

### Edge Cases

- An evidence task narrows a reason further: the node uses the narrowed wording.
- A merged link (for example Chen and Li 2023 for R2, or MetaCompose for R1) is unreviewed: marked "(unreviewed)" and
  never presented as reviewed support.
- Contrary links merged by RP-091 (Xin et al. 2022, Golovin and Zhang 2020) strengthen the scalarization objection: the
  counterargument field concedes them.
- The 250-word limit cannot hold all six fields: fields are shortened, not dropped; at most 275 words.
- X7 tested Pareto versus one score, not the diversity filter (R3) or unknown values (R4): the node says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C14.md` (new file) and MUST NOT edit
  `argument-map.md`, `counterarguments.md`, `lit/C14.json` or the manuscript.
- **FR-002**: The node MUST have exactly six fields in the house order: final wording, warrant, qualifiers,
  counterargument, experiments, edges.
- **FR-003**: The node MUST be about 250 words or fewer (hard limit 275), counted by the RP-002 rule: whitespace
  tokens of the six field lines, bold labels included; heading, bullet markers, notes and Check excluded.
  (Amended 2026-12-03, T050: replaces the earlier whole-file `wc -w` count, heading included, which gave 291 for a
  node of 275 by the RP-002 rule.)
- **FR-004**: Every factual statement MUST trace to a counted or newly merged C14 link, a `counterarguments.md` entry or
  the X7 result, a contrary or red-team (RP-151) entry recorded in `lit/C14.json`, or a code fact recorded in its
  `gaps` and checked in a review's `code_alignment_review`; unreviewed links MUST be marked "(unreviewed)".
- **FR-005**: The final wording MUST be conditional (few, genuinely conflicting objectives; against a fixed weighted
  sum), claim retention of trade-offs only, and state that the paper's own X7 did not meet the condition.
- **FR-006**: The counterargument MUST be chosen by the umbrella rule (the objection that would defeat the most
  reasons, from `counterarguments.md` or the RP-151 red team) and answered or conceded explicitly.
- **FR-007**: Experiments MUST include X7 with its numbers and its explicit non-findings; other X experiments are listed
  only if `experiments.md` ties them to C14.
- **FR-008**: Edges MUST name claim IDs and a relation each.
- **FR-009**: No git writes; quotes under 15 words; `.specify/feature.json` is not written.

### Key Entities

- **Node**: claim ID, final wording, warrant, qualifiers, counterargument (+ response type), experiments (ID, result,
  bearing), edges (claim ID, relation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present; word count at most 275.
- **SC-002**: 100% of cited works are counted or newly merged C14 links (unreviewed ones marked).
- **SC-003**: X7 stated with all 3 headline numbers (8 of 10 nondominated, 0.68 vs 0.70, median |rho| <= 0.22) and the
  statement that it does not show better music.
- **SC-004**: At least 3 edges named by claim ID (planned: C13, C06, C05; delivered: C13, C06 and the P5 peers,
  with C05 dropped and the reason recorded in tasks.md T017).

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply.
- The node is written only after RP-090..RP-093 implement (Phase B); the adversarial check and manuscript update belong
  to the lead.
- Pillar and provisional dependencies come from `argument-map.md` as of 2026-12-03.
