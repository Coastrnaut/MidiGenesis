# Feature Specification: Argument node C02 (hierarchical plans and long-form structural control)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-119, P1, kind argument)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-119 Argument C02. After the C02 evidence features RP-042..RP-045, write the C02
argument node to docs/lab/paper/argument-nodes/C02.md (new file; argument-map.md is not edited, the lead merges): final
claim wording, warrant ('claim, because' form), scope qualifiers, strongest counterargument from counterarguments.md
with rebuttal or concession, experiments X1-X7 bearing on the claim with actual results (none is listening or quality
evidence), and edges to other claims. Six-field block about 250 words or fewer; every statement traces to a counted
link, counterargument entry or experiment result. Parent spec specs/rp-002-argument-nodes."

## Context

Parent work package: `specs/rp-002-argument-nodes` (RP-WP2).

- Claim C02 (base wording): "Hierarchical musical plans can improve explicit long-form structural control."
- The revised claim in `lit/C02.json` narrows it. It says explicit hierarchy is *associated with* better measured or
  rated structure in symbolic-generation studies, and that gains are not universal. Most hierarchies in that evidence
  are taken from real songs, and all of it comes from trained models. The plan-checking evidence comes from non-music
  planning.
- Pillar P1 "Plan, then realise" (C01, C02, C03, C17) in `argument-map.md`.

Reasons (evidence features):

- R1 (RP-042): cascaded generation with a whole-song upper layer.
- R2 (RP-043): explicit themes or motifs with named development operations.
- R3 (RP-044): boundary marking and explicit boundary timelines.
- R4 (RP-045): external validation of LLM-written plans.

Experiments `docs/lab/paper/experiments.md` X1-X7 are offline, involve no language model, and test the substrate. None
tests hierarchical versus flat generation. Candidate bearings:

- X6 (motif recurrence and phrase development drop under pitch shuffle, construct checks only), which bears on R2's
  "measurable".
- X1 (determinism of compiling a fixed plan).
- X2 (structured vs prose briefs: a ceiling on scored attributes; genre adherence post hoc). It does not show adherence
  for LLM plans.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-002-argument-nodes` reused).

- Q: Which counterargument is the strongest for C02? → A: 'Structure can be learned implicitly' (counterarguments.md C02: Museformer's attention prior, Yin et al. learned vs imposed repetition parity over 30 s, ChatMusician repeat signs, Museformer-extension negative results), because if true it would defeat R1 and R2 and weaken R3; it is answered with the qualifier that the claim is about explicit control (named, checkable targets), not about the only route to repetition, and its 30 s and attention-prior limits are stated; the 'hierarchies copied from real songs' point is conceded in the qualifiers.
- Q: May the node cite links that were merged in RP-042..RP-045 but not yet re-reviewed? → A: Only as 'provisional (awaiting re-review)' and never as the sole support of a sentence; the warrant rests on counted links.
- Q: What format does the node file use? → A: A Markdown file with a `## C02` heading and six bold-labelled fields in the parent order (final wording, warrant, qualifiers, counterargument, experiments, edges), plus a one-line source note listing the files it traces to (outside the word count).
- Q: How strict is the 250-word limit? → A: The six fields together at most 275 words (about 10% tolerance); the source note is excluded.
- Q: Which experiments bear on C02? → A: X6 (motif_recurrence and phrase_development fall under pitch shuffle: construct checks for R2's 'measurable'), X1 (a fixed plan compiles deterministically: the plan is a stable target) and X2 (structured briefs reach the requested preset 24 of 24 vs prose 6 of 24 post hoc; not shown for LLM plans); the node states that no X experiment compares hierarchical with flat generation and none is listening or quality evidence.

### Checklist review 2026-12-03

Recorded while closing the feature; these resolve wording gaps found by the requirements-quality checklist and align
the spec with the delivered node and the parent contract.

- Q: Which block format governs, the `## C02` format above or the parent contract? → A: The parent contract
  (`specs/rp-002-argument-nodes/contracts/argument-node.md`) governs, as for every other node: heading
  `### C02 (RP-119) - <short title>`, then six bold-labelled fields in this order: **Claim (final)**, **Warrant**,
  **Qualifiers**, **Strongest counterargument** (with **Response**), **Experiments**, **Edges**. These are the six
  fields of FR-002 under the parent's labels. The `## C02` heading and labels in this feature's data-model.md,
  contract item 1 and quickstart step 1 are superseded.
- Q: How are words counted? → A: Whitespace-separated tokens of the six field lines, bold labels included; the
  heading and everything from the **Sources** note on (sources, red-team answers, open items, check line) are
  excluded. 250 is the target and 275 the hard limit.
- Q: What may the node draw on? → A: Exhaustively: counted rows of `claim-evidence-matrix.csv`; `counterarguments.md`
  `## C02`; `experiments.md` X1-X7; `lit/C02.json` (revised claim, revised texts, argument notes, redteam_response,
  review_response); `lit/redteam-C02.json` (RP-139); and the review files `lit/review-*C02*.json` for verdicts.
- Q: What does "traces to" mean, and how is SC-002 checked? → A: Each sentence (or semicolon clause in the warrant
  and edges) maps to one source type: a matrix row by work_key, a counterarguments.md or redteam-C02.json entry, an
  X section of experiments.md, or the revised claim in `lit/C02.json`. The checker lists every sentence with its
  source; any sentence without one counts as untraced (target 0). The trace table stays in scratch (data-model.md).
- Q: Can the red team replace the register's strongest counterargument? → A: Yes. After RP-139, the strongest
  counterargument is the one that would defeat the most reasons if true, chosen from the register entries and the
  RP-139 `strongest_counterargument`; ties go to the entry with direct music evidence. The delivered node uses the
  red-team objection (upper layers learned or given, indicators unvalidated, no LLM-written form plan tested), which
  absorbs the register's "structure can be learned implicitly" entry.
- Q: Which edge relations are allowed, and what is circular? → A: supports, depends on, qualifies, qualified by and
  relates to. "Relates to" marks a shared topic with no justification in either direction (User Story 2 already uses
  it). A justification is circular when C02 supports X and X supports C02, or when an edge's justification cites the
  target claim's own conclusion; such pairs are recorded as "relates to" instead.
- Q: When does SC-004 count as met? → A: When at least one experiments-field sentence states what an experiment does
  not show or a null or limiting result (for example "No X compares plan-driven with flat generation").
- Q: How does this square with the parent FR-001 (node in the argument map)? → A: This feature writes the node file;
  the lead merges it into `argument-map.md`, which fulfils the parent FR-001 at merge.
- Q: What happens when the node is reopened after a re-review changes counts? → A: The worker rewrites the affected
  fields from the reviewed state, re-counts words, re-traces every sentence, and the lead's adversarial check returns
  to pending (recorded in the node's check line).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader can see why C02 holds and how far (Priority: P1)

A reviewer opens the C02 node and finds:

- the final claim wording;
- why the four reasons together entail it;
- where it stops holding;
- the strongest objection and its answer;
- what the paper's own experiments do and do not show;
- how C02 connects to the other claims.

**Why this priority**: The node is the deliverable of RP-119 and the input the lead merges into the argument map.

**Independent Test**: `docs/lab/paper/argument-nodes/C02.md` contains exactly the six fields, has at most about 250
words in the block, and each statement can be traced to a matrix link, a counterarguments.md entry or an X result.

**Acceptance Scenarios**:

1. **Given** RP-042..RP-045 are implemented, **When** the node is written, **Then** it states the final wording, a
   "C02, because R1-R4" warrant, qualifiers, the strongest counterargument with rebuttal or concession, the bearing
   experiments with actual results, and edges.
2. **Given** the evidence is indirect or partial in places (R1 has no counted direct link; R4 has no countable music
   study), **When** the node is written, **Then** the wording is narrowed or the weakness is conceded, never
   overstated.
3. **Given** no experiment tests hierarchy against flat generation, **When** the experiments field is written,
   **Then** it says so and lists only the experiments that actually bear on the claim, as system checks rather than
   quality or listening evidence.

### User Story 2 - Edges are consistent with the combined thesis (Priority: P2)

The lead can merge the node's edges into the dependency structure without contradictions.

**Independent Test**: Each edge names its relation (supports, depends on, qualifies, qualified by, relates to) and a
one-clause justification.
No edge is circular as justification.

**Acceptance Scenarios**:

1. **Given** the provisional dependency "P1 → P2 (C01 enables C15-C18)", **When** C02's edges are written, **Then**
   they state C02's own relations: it depends on C01 (the typed plan is where the hierarchy lives), relates to C16 and
   C17 (motif and form controls), and is qualified by C13 (metrics are diagnostics). Each edge is confirmed or flagged
   for the lead.

### Edge Cases

- Evidence counts change after the lead's re-review of merged links: the node is reopened (parent spec edge case).
- The strongest counterargument rule (defeats the most reasons if true) ties between "structure can be learned
  implicitly" and "labels given to flat generators did not help": the tie goes to the entry with direct music evidence.
- A sentence in the node relies on a merged link still awaiting re-review: it is marked as provisional or avoided.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C02.md` (created by this feature);
  `argument-map.md` MUST NOT be edited.
- **FR-002**: The node MUST contain six fields:
  - final wording;
  - warrant;
  - qualifiers;
  - strongest counterargument with rebuttal or concession;
  - bearing experiments;
  - edges.
- **FR-003**: The warrant MUST be in "C02, because ..." form and explain why R1-R4 jointly entail the claim.
- **FR-004**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv`, an entry in
  `counterarguments.md` or `lit/redteam-C02.json`, an X1-X7 result, or the revised claim in `lit/C02.json` (see the
  checklist-review Clarification); repository experiments MUST NOT be presented as literature.
- **FR-005**: The strongest counterargument MUST be the register or RP-139 red-team objection that would defeat the
  most reasons if true (ties: the one with music evidence).
- **FR-006**: Bearing experiments MUST be cited with their actual results, including results that cut against the
  claim or show nothing, and MUST NOT be read as quality or listening evidence.
- **FR-007**: The six fields MUST total 275 words or fewer (target 250), counted as in the checklist-review
  Clarification.
- **FR-008**: The node MUST NOT be written before RP-042..RP-045 are implemented (Phase B order).
- **FR-009**: No git writes, no product code, no MG IDs, no provider spend, and no claim that MidiGenesis makes better
  music (parent FR-006).
- **FR-010**: Links merged but not yet re-reviewed MAY appear only marked "provisional" and never as the sole support
  of a statement.
- **FR-011**: The node file MUST use the parent contract heading (`### C02 (RP-119) - <short title>`), six
  bold-labelled fields in parent order and a source note excluded from the word count.

### Key Entities

- **Claim node C02**: final wording, warrant, qualifiers, counterargument plus rebuttal or concession, experiments,
  edges.
- **Edge**: from C02, to claim, relation (supports, depends on, qualifies, qualified by, relates to), justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields are present and non-empty.
- **SC-002**: 0 untraced factual statements, checked by tracing every sentence.
- **SC-003**: The six fields total at most 275 words (250 plus 10% tolerance).
- **SC-004**: At least 1 experiment field entry states a limit or null result explicitly.
- **SC-005**: Every edge names a relation and a justification; 0 circular justifications.

## Assumptions

- The independent adversarial check and the manuscript update are done by the lead after merging (parent FR-007,
  FR-008); this feature only writes the node.
- Final wording starts from the revised claim in `lit/C02.json` and is shortened to fit the block.
- Phase B starts only after the lead's "proceed"; the node is written after the four evidence features.
