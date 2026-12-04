# Feature Specification: Argument node C11 (provider-neutral comparison layer)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-128, child of `specs/rp-002-argument-nodes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-128 (`docs/lab/paper/ledger.json`), "Argument C11", priority P1. Claim C11: "A
provider-neutral layer enables scoped local-versus-remote comparison." Depends on the evidence tasks RP-078..RP-081
(C11-R1..R4).

## Context

C11 sits in pillar P5 "Bounded operation and honest evaluation" (`argument-map.md`) with C10, C12, C13, C14 and C19.
The map's provisional edges for P5 are "P5 qualifies everything" (C13 and C19 set what may not be concluded) and
"C10-C12 bound the cost of P3" (C04-C06).

The worker's revised claim (`lit/C11.json`) states C11 is a design rationale, not an empirical finding: no study
evaluates a provider-neutral layer itself. The cited work motivates its parts: a common task contract (R1),
per-provider and per-version capability checks (R2), per-call cost records with latency recorded descriptively (R3),
and separated infrastructure, format and task failure categories (R4). It concedes that one common prompt or format can
favour some models, that budget-control differences are documented rather than measured, that token counts are not
comparable across tokenizers, and that conclusions are scoped to pinned model versions.

The register entry for C11 in `counterarguments.md` names the strongest alternative: differences between a local and a
remote model under one layer may reflect the layer's prompt and format choices, unequal feature support, provider
accounting, run-to-run nondeterminism and provider drift rather than model capability.

Experiments (`experiments.md`): no X experiment includes a provider or a language model (X1-X7 test the deterministic
substrate offline). The matched Claude-versus-Qwen arm (RQ11) is listed as blocked. Section 4 lists exploratory,
unmatched provider observations (P1a: local Qwen and remote Claude, one run per cell), which are not confirmatory.

The node is written to its own file, `docs/lab/paper/argument-nodes/C11.md`; the lead merges nodes into
`argument-map.md`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: Is the final wording the original claim, the worker's long revised claim, or a shortened scoped form? → A: A
  shortened scoped form that keeps every qualifier of the revised claim: C11 is stated as a design rationale (a common
  task contract, per-provider and pinned-version capability checks, per-call cost records and separated failure
  categories make local-versus-remote comparisons more interpretable), with the limits moved to the qualifiers field.
  It never says the layer was evaluated.
- Q: Which experiments bear on C11, given none includes a provider? → A: None confirms it. The field states that X1-X7
  test the offline substrate only, names the blocked matched Claude-versus-Qwen arm (RQ11), and mentions X1 only as a
  precondition (the deterministic compile stage adds no run-to-run variance for a fixed plan and seed, so variance in a
  comparison would come from the planning stage). P1a may be named once as exploratory and unmatched.
- Q: How are the ~250 words counted? → A: Words in the six field bodies, citation keys included, headings excluded;
  hard limit 275 (10% tolerance), as in the sibling node RP-118.
- Q: Which edges are proposed, with which relation labels? → A: Labels supports, depends on, qualifies. Candidate
  edges, each confirmed, revised or dropped against the other claim's current text: C11 depends on C10 (the offline and
  remote boundary defines which runs are local or remote); C11 supports C04 (its matched-budget comparison needs
  per-call cost records); C11 supports C12 and C20 (shared usage records; pinned model versions for reproducibility);
  C13 qualifies C11 (scores compared across providers are diagnostics, not quality). The map's "C10-C12 bound the cost
  of P3" is revised to the specific C04 edge if confirmed.
- Q: Which counterargument is the strongest? → A: The `counterarguments.md` C11 entry (differences reflect layer
  choices, unequal feature support, accounting, nondeterminism and drift rather than model capability), because it
  touches all four reasons; it is answered by scoping (multiple prompt wordings, pinned versions, per-task
  normalisation, repeated runs, failure categories) and conceded where scoping cannot remove it (remote serving cannot
  be verified from the client).
- Q: (Lead decision) May the node cite links merged in RP-078..RP-081 that await re-review? → A: No; only links counted
  in `claim-evidence-matrix.csv` at writing time; pending items may be named once as pending.
- Q (checklist review 2026-12-03): Which counterargument is strongest after the red team? → A: Under the literature
  red-team rule, the RP-148 result (`lit/redteam-C11.json` `strongest_counterargument`, recorded in the C11 section of
  `counterarguments.md` as "Red team RP-148 (strongest)": the arms differ below the layer in model, precision, runtime,
  hardware and serving stack) supersedes the register's original entry, because it touches all four reasons and the
  claim. The original entry's answer by scoping still applies; the remote-serving and below-the-layer limits are
  conceded, not rebutted.
- Q (checklist review 2026-12-03): Do later review rounds change the targets? → A: No. The node as written is judged
  against this spec; later review rounds (`lit/review-round3-C11.json`..`review-round7-C11.json` `node_review`) and the
  red-team reconcile changed the revised claim, the counterargument and the edges, and those changes are governed by
  the review files. In particular the edges were revised against the other nodes: C10 qualifies C11 (not "C11 depends
  on C10"), C20 supports C11-R1 and qualifies C11 (reciprocated), C11 supports C12 (reciprocated 2026-12-03: C12 "depends on ... C11 (caps)"), and the C04 and C13
  edges were dropped as unreciprocated; the P5 group edge "C10-C12 bound the cost and disclosure of P3" in
  `argument-map.md` no longer names C11. The contract's qualifier "conclusions scoped to pinned versions" reads
  "recorded, not pinned, versions" after the code alignment recorded in the `gaps` field of `lit/C11.json`.
- Q (checklist review 2026-12-03): What may the warrant, qualifiers and counterargument cite? → A: Support (warrant)
  only matrix-counted links (FR-011); qualifiers and the counterargument may also name C11 contrary items, red-team
  merges and partial links, marked "preprint" or "partial" where so recorded, because they state limits, not support.
  A statement traces (SC-003) when it names such an entry of `lit/C11.json`, the C11 section of `counterarguments.md`,
  or an X or RQ result of `experiments.md`.
- Q (checklist review 2026-12-03): Is "design rationale" defined? → A: Yes (research.md D1): the claim states why the
  layer's parts are expected to make comparisons more interpretable, from evidence about the parts; it never says the
  layer was built and measured, and the node says "untested".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C11 holds and how far (Priority: P1)

A reviewer opens the C11 node and finds the claim as finally worded (a design rationale with explicit scope), why the
four reasons together entail it, its limits, the strongest objection with its answer or concession, an honest
statement that no X experiment tests a provider comparison, and the edges to other claims.

**Why this priority**: The node is the deliverable of RP-128 and the input for the manuscript's C11 sentences.

**Independent Test**: The node has all six fields within about 250 words, and every factual statement traces to a
counted link in `claim-evidence-matrix.csv`, the C11 entry in `counterarguments.md` or `experiments.md`.

**Acceptance Scenarios**:

1. **Given** RP-078..RP-081 are implemented, **When** the node is written, **Then** the final wording says no more than
   the revised claim and labels C11 a design rationale.
2. **Given** no X experiment includes a provider, **When** the experiments field is written, **Then** it says so, names
   the blocked RQ11 arm, and does not present P1a observations as a comparison.

### User Story 2 - The counterargument is answered or conceded (Priority: P1)

**Independent Test**: The node names the register's confound alternative (layer choices, feature support, accounting,
nondeterminism, drift) and answers it by scoping (vary prompts, pin versions, normalise per task, repeat runs, report
failure categories) or concedes it.

### User Story 3 - Edges are explicit and non-circular (Priority: P2)

**Independent Test**: Each edge names the other claim, the relation (supports, depends on, qualifies) and a one-line
justification; no edge is used as support in both directions.

### Edge Cases

- Merged links from RP-078..RP-081 still await re-review: the node cites only matrix-counted links; pending items may be
  named as pending, never as support.
- The evidence tasks change C11's revised wording later: the node is reopened.
- A future matched local-versus-remote run (RQ11) is not available: the node states the claim as untested in this
  system.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST contain six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The six field bodies MUST total 250 words or fewer (hard limit 275, headings excluded).
- **FR-003**: The warrant MUST explain why the four reasons jointly entail the claim in "claim, because ..." form.
- **FR-004**: Every factual statement MUST trace to a counted matrix link, the C11 counterargument entry or
  `experiments.md`; repository experiments and provider logs MUST NOT be presented as literature.
- **FR-005**: The experiments field MUST state that X1-X7 include no provider, name the blocked RQ11 arm, and treat
  P1a only as exploratory and unmatched.
- **FR-006**: The strongest counterargument MUST be the register entry that would defeat the most reasons.
- **FR-007**: Edges MUST be listed with relation and justification and confirm, revise or drop the provisional P5
  edges in `argument-map.md`.
- **FR-008**: The node MUST be written only to `docs/lab/paper/argument-nodes/C11.md`; `argument-map.md`,
  `.specify/feature.json` and git state MUST NOT be touched.
- **FR-009**: The node MUST NOT claim that local or remote models are better, nor that the layer has been evaluated.
- **FR-010**: The node MUST NOT be written before the lead's "proceed" and before RP-078..RP-081 are implemented.
- **FR-011**: The node MUST cite only matrix-counted links as support; merged links awaiting re-review may be named only
  as pending.

### Key Entities

- **Claim node C11**: final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing experiments,
  edges.
- **Edge**: from C11, to claim, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: The six field bodies total 250 words or fewer (hard limit 275).
- **SC-003**: 0 untraced factual statements in a line-by-line trace check.
- **SC-004**: 100% of the provisional P5 edges touching C11 in `argument-map.md` are confirmed, revised or dropped with
  a reason.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply (node form, strongest-counterargument rule, adversarial check by
  a separate reviewer).
- The adversarial check and manuscript alignment (ledger acceptance) are done by the lead after delivery; this feature
  delivers the node file.
- Candidate edges (C10, C04, C12, C20, C13) are checked against those claims' current text in `lit/C##.json`.
- The edge set is checked for circularity: C11 supports C04 and C12/C20, and depends on C10; no edge runs both ways.
