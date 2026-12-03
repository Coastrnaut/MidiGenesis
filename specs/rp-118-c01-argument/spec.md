# Feature Specification: Argument node C01 (plan, then compile)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-118, child of `specs/rp-002-argument-nodes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-118 (`docs/lab/paper/ledger.json`), "Argument C01", priority P1. Claim C01: "A
structured planning and deterministic compilation pipeline can improve constraint adherence over direct note
generation." Depends on the evidence tasks RP-038..RP-041 (C01-R1..R4).

## Context

C01 sits in pillar P1 "Plan, then realise" (`argument-map.md`) with C02, C03 and C17. The provisional edges in the
map are: C01 enables C15, C16, C17 and C18 (P1 → P2), and C01-R3 with X1 plus C20 give reproducibility (P1 + P4).
The worker's revised claim (`lit/C01.json`) already narrows C01: only one preprint (MuseCoco) compares an explicit
attribute layer with direct LLM notes; no study tests a deterministic compiler; fine-tuned end-to-end models can match
two-stage systems; strict formats can cost reasoning; and R3 and R4 support a separate reproducibility and
edit-locality property, not adherence.

The register entry for C01 in `counterarguments.md` names the strongest alternative: adherence gains come from domain
training, not from planning (ChatMusician, Text2midi). Experiments bearing on C01 (`experiments.md`): X1 determinism
(72/72 and 60/60 identical, fixed build and seed, one machine), X2 prose vs structured adherence (ceiling: tied on
tempo, key, metre; exploratory genre 24/24 vs 6/24; no LLM path tested), and X4 transactional edit safety (bears on
R4's locality only via the system, not literature).

The node is written to its own file, `docs/lab/paper/argument-nodes/C01.md`; the lead merges nodes into
`argument-map.md`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: R3 and R4 do not bear on adherence; does the node split C01 into two claims? → A: No. Splitting changes the
  20-claim structure, which is the lead's call. The final wording keeps one claim with a primary clause
  (checkable targets and attribute adherence for general-purpose LLMs) and a secondary clause (repeatable realisation
  of a fixed plan and local edits); the node recommends the split to the lead as an open item.
- Q: May the node cite links merged in RP-038..RP-041 that still await re-review? → A: No; only links counted in
  `claim-evidence-matrix.csv` at writing time. Pending merged links may be mentioned once as "pending re-review"
  without being used as support.
- Q: Which experiments bear on C01? → A: X1 (determinism; since round 6 it bears on C20, see the 2026-12-03 note below) and X2 (adherence, ceiling tie on
  scored attributes; genre result exploratory). X3-X7 are named as not bearing (they test C03/C16, C07, C08, C13 and
  C14, per their RQ labels in `experiments.md`), so the reader sees they were considered.
- Q: How are the ~250 words counted? → A: Words in the six field bodies, citation keys included, headings excluded;
  hard limit 275 (10% tolerance).
- Q: Which relation labels do edges use, and how are the map's provisional edges treated? → A: supports, depends on,
  qualifies. The provisional "C01 enables C15-C18" becomes "supports" per target only where that claim's current text
  relies on an explicit plan; "C01-R3 + X1 with C20 → reproducibility" becomes "C01 supports C20" (secondary clause);
  each is confirmed, revised or dropped with a one-line reason.
- Q: (Lead decision, Phase B) Split C01 into two claims? → A: No; C01 stays one claim and the node states its
  two-clause structure (adherence via R1+R2; repeatable realisation and local edits via R3+R4).
- Note (2026-12-03, convergence T055): superseded by review rounds 6-8 (review-round6..8-C01). The reviewed node is
  authoritative: R3 is now plan exposure (the lossy prose-to-targets translation is exposed for correction), R4 is
  bar-duration and bar-count bookkeeping (where general LLMs fail), the old R3 (repeatable realisation) and old R4
  (edit locality) are displaced to C20 and C07 (`displaced_reasons` in lit/C01.json), there is no secondary clause,
  X1 bears on C20 rather than C01, and the strongest counterargument is ComposerX (LLM-only, same GPT-5.1) plus
  verifier training without a plan, replacing the domain-training entry. US1/AC2, US2 and contracts/c01-node.md
  items 2-5 are read accordingly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C01 holds and how far (Priority: P1)

A reviewer opens the C01 node and finds the claim as finally worded, why the four reasons together entail it, its
limits, the strongest objection with its answer or concession, the paper's own experiments with their actual results,
and the edges to other claims.

**Why this priority**: The node is the deliverable of RP-118 and the input for the manuscript's C01 sentences.

**Independent Test**: The node has all six fields, at most about 250 words, and every factual statement traces to a
counted link in `claim-evidence-matrix.csv`, the C01 entry in `counterarguments.md` or an X1-X7 result.

**Acceptance Scenarios**:

1. **Given** RP-038..RP-041 are implemented, **When** the node is written, **Then** the final wording says no more
   than the revised claim, and the warrant is in "claim, because ..." form.
2. **Given** R3 and R4 do not bear on adherence, **When** the warrant is written, **Then** it restricts them to the
   secondary clause (repeatable realisation, local edits) and does not use them as adherence evidence. *(Superseded
   2026-12-03, T055: since round 6 R3 is plan exposure for correction and R4 bar bookkeeping; both place or bound
   R1's adherence gap, and the old R3/R4 moved to C20/C07.)*
3. **Given** X2 is a ceiling result with no LLM path, **When** experiments are cited, **Then** the node states the tie
   and the exploratory genre result as exploratory, and does not present X2 as confirming adherence gains.

### User Story 2 - The counterargument is answered or conceded (Priority: P1)

**Independent Test**: The node names the domain-training alternative (the register entry that would defeat the most
reasons), and gives a rebuttal limited to general-purpose LLMs without music fine-tuning or concedes it. *(Updated
2026-12-03, T055: after review round 6 the strongest counterargument is ComposerX, LLM-only with the same GPT-5.1,
plus verifier training reaching 0.797 without a plan; the node concedes reading explicit fields and checking and
rests the plan's case on validity and bar bookkeeping.)*

### User Story 3 - Edges are explicit and non-circular (Priority: P2)

**Independent Test**: Each edge names the other claim, the relation (supports, depends on, qualifies) and a one-line
justification; no edge is used as support in both directions.

### Edge Cases

- Merged links from RP-038..RP-041 are still unreviewed: the node may cite only counted links; merged items may be
  named as pending, or omitted, never counted.
- The evidence tasks or a later re-review change C01's revised wording after the node is written: the lead reopens
  the node, the implementer rewrites the affected fields against the new wording and re-runs the word count and trace
  check, and the adversarial check returns to pending.
- No counterargument entry beyond the register: the node uses the register entry.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST contain six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The node's six field bodies MUST total 250 words or fewer (hard limit 275, headings excluded).
- **FR-003**: The warrant MUST explain why the reasons jointly entail the claim in "claim, because ..." form.
- **FR-004**: Every factual statement MUST trace to a counted matrix link, the C01 counterargument entry or an
  experiment result; repository experiments MUST NOT be presented as literature.
- **FR-005**: Bearing experiments MUST be cited with their actual result, including the X2 ceiling and its absent LLM
  path, and MUST NOT be read as quality or listening evidence.
- **FR-006**: The strongest counterargument MUST be the register entry that would defeat the most reasons; on a
  tie, the one resting on music-domain evidence is chosen. *(Dated note 2026-12-03, T061: after review rounds 6-8 the
  strongest objection is ComposerX plus verifier training (lit/C01.json, review-round6..8-C01), which bears on more
  reasons than the register's domain-training entry; FR-006 is read as "register or red-team/review objection".)*
- **FR-007**: Edges MUST be listed with relation and justification and confirm, revise or drop the provisional
  edges in `argument-map.md`. No pair of claims may support each other: if both directions are candidates, the edge
  is kept in the direction whose target's current text relies on the source, and the reverse is relabelled
  "qualifies" or dropped with a one-line reason.
- **FR-008**: The node MUST be written only to `docs/lab/paper/argument-nodes/C01.md`; `argument-map.md`,
  `.specify/feature.json` and git state MUST NOT be touched.
- **FR-009**: The node MUST NOT claim better music.
- **FR-010**: The node MUST NOT be written before the lead's "proceed" and before RP-038..RP-041 are implemented.
- **FR-011**: The node MUST cite only matrix-counted links as support; merged links awaiting re-review may be named
  only as pending.
- **FR-012**: The bearing-experiments field MUST list X1 and X2 with results and name X3-X7 as not bearing, with the
  claim each tests.
- **FR-013**: The node MUST record the split question (adherence vs reproducibility/edit-locality) and the lead's
  Phase B decision on it (keep one claim with two clauses) under Open items; it does not reopen the split. *(Dated
  note 2026-12-03, T061: round 6 displaced the old R3/R4 to C20/C07, so the node has one adherence claim and records
  the move under Open items ("Proposals: C20 ... and C07 ... in `displaced_reasons`").)*

### Key Entities

- **Claim node C01**: final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from C01, to claim, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: The six field bodies total 250 words or fewer (hard limit 275).
- **SC-003**: 0 untraced factual statements in a line-by-line trace check.
- **SC-004**: 100% of the provisional C01 edges in `argument-map.md` are confirmed, revised or dropped with a reason.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply (node form, strongest-counterargument rule, adversarial check
  by a separate reviewer).
- The adversarial check and manuscript alignment (ledger acceptance) are done by the lead after the node is
  delivered; this feature delivers the node file.
- The edges to C15-C18 and C20 are checked against those claims' current text in `lit/C##.json`.
