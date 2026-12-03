# Feature Specification: Argument nodes and combined thesis (research work package RP-WP2)

**Feature Branch**: `research/paper` (no MG ID; research ledger tasks RP-118..RP-137)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research work package RP-WP2 "Argument nodes" for the MidiGenesis paper (`docs/lab/paper`). One ledger task
per claim C01..C20 (all P1). Depends on RP-WP1 (`specs/rp-001-evidence-round2`) per claim.

## Context

The owner's model: a claim is supported by 4 reasons; each reason answers "why do you say that?" and joins the claim
with "because"; evidence is representative and names source and method; argumentation answers counterarguments.
`argument-map.md` already holds the combined-thesis skeleton (5 pillars P1-P5, provisional dependencies, 20 pending
node rows). Experiments X1-X7 are offline and include no language model; they test the substrate, not music quality.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: How long and in what form is a node? → A: A fixed six-field block per claim under `## Claim nodes`, at most
  about 250 words; the existing status table keeps one row per claim pointing to the block.
- Q: Which counterargument is "strongest"? → A: The one in counterarguments.md that, if true, would defeat the most
  reasons of the claim; ties go to the one with direct (music) evidence.
- Q: Where is the adversarial check recorded? → A: One record per node in a round-2 section of
  adversarial-review.md, with objections, resolution and verdict (pass, revise, concede).
- Q: Who edits the manuscript? → A: The integration lead only, after the node passes its check; each change cites
  the node.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each claim has a complete argument node (Priority: P1)

A reader or reviewer of the paper can open one claim's node and see why the claim holds, how far it holds, what the
strongest objection is and how it is answered, which of the paper's own tests bear on it, and how it connects to the
other claims.

**Why this priority**: The node is the deliverable of each ledger task RP-118..RP-137.

**Independent Test**: For one claim whose four evidence tasks are closed, the node contains all six parts (final
wording, warrant, qualifiers, counterargument with rebuttal or concession, bearing experiments, edges) and every
statement traces to a counted link, a counterargument entry or an experiment result.

**Acceptance Scenarios**:

1. **Given** C01's evidence tasks RP-038..RP-041 are closed, **When** RP-118 is done, **Then** the C01 node states
   the final claim wording, a warrant joining R1-R4, qualifiers, the strongest counterargument with rebuttal or
   concession, the bearing X results (e.g. X1 determinism) and its edges.
2. **Given** a claim whose evidence is weak or blocked (e.g. C04-R4), **When** its node is written, **Then** the claim
   wording is narrowed or the weakness is conceded; nothing is overstated.
3. **Given** an experiment result runs against the claim (e.g. X7 composite equals random for C14), **When** the node
   is written, **Then** that result is stated and either answered or conceded.

### User Story 2 - Combined thesis and pillar structure are final (Priority: P1)

A reader sees one combined thesis, its five pillars and the confirmed dependencies between claims, with each edge
justified by the nodes.

**Independent Test**: Every edge in the dependency structure appears in both connected nodes; the thesis contains no
claim of better music.

**Acceptance Scenarios**:

1. **Given** all 20 nodes are written, **When** the thesis is finalized, **Then** each provisional dependency is
   confirmed, revised or dropped with a reason.

### User Story 3 - Adversarial check and manuscript alignment (Priority: P1)

Each node is challenged by an independent reviewer, and the manuscript's sentences for that claim are updated to match
the node.

**Independent Test**: Per claim, an adversarial-check record exists with verdict and resolved objections, and the
manuscript's sentences for the claim say no more than the node.

### Edge Cases

- A claim's wording changes in WP1 after its node is written: the node is reopened.
- Two nodes give conflicting edges: resolved in the thesis step, both nodes updated.
- An experiment bears on a claim only through a limitation (X2 ceiling, X5 overlap loss, X3 truncated mapping): stated
  as a system limit, not as evidence for or against the design argument.
- Circular support (A supports B supports A): not allowed as justification; one direction is re-labelled
  "qualifies" or dropped.
- No counterargument found: the node says so and names the search that looked for one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 20 claims MUST have a node in the argument map with six parts: final wording, warrant,
  qualifiers, strongest counterargument with rebuttal or concession, bearing experiments, edges.
- **FR-002**: The warrant MUST explain why the four reasons jointly entail the claim, in "claim, because ..." form.
- **FR-003**: Every factual statement in a node MUST trace to a counted link (claim-evidence matrix), a
  counterargument register entry or an experiment result; repository experiments MUST NOT be presented as literature.
- **FR-004**: A node MUST NOT be written before its claim's four evidence tasks are closed.
- **FR-005**: Bearing experiments MUST be cited with their actual result, including results that cut against the
  claim, and MUST NOT be read as quality or listening evidence.
- **FR-006**: The combined thesis MUST state its pillars and confirmed dependencies and MUST NOT claim better music.
- **FR-007**: Each node MUST pass an independent adversarial check, recorded per node in adversarial-review.md
  (objections, resolution, verdict pass/revise/concede), whose objections are resolved or conceded.
- **FR-008**: Manuscript sentences about each claim MUST be updated, by the integration lead after the node passes,
  to say no more than its node.
- **FR-011**: The strongest counterargument MUST be the register entry that would defeat the most reasons if true
  (ties: the one with music evidence); each node is a six-field block of about 250 words at most.
- **FR-009**: Each ledger task RP-118..RP-137 MUST be closed with evidence paths.
- **FR-010**: Research only: no product code, no MG IDs, no provider spend.

### Key Entities

- **Claim node**: claim ID, final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges, adversarial-check verdict, ledger task.
- **Edge**: from claim, to claim, relation (supports, depends on, qualifies), justification.
- **Pillar**: P1-P5, member claims, role in the thesis.
- **Adversarial check**: reviewer, node, objections, resolution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 of 20 nodes contain all six parts.
- **SC-002**: 100% of node statements trace to a matrix link, counterargument entry or experiment result (sampled audit
  of at least 5 nodes finds 0 untraced statements).
- **SC-003**: 20 of 20 nodes have an adversarial-check record with no unresolved objection.
- **SC-004**: Every edge appears in both endpoint nodes; 0 provisional dependencies remain unconfirmed.
- **SC-005**: 0 manuscript sentences about a claim exceed its node (claim-by-claim comparison).
- **SC-006**: 20 of 20 ledger tasks RP-118..RP-137 closed.

## Assumptions

- WP1 closes evidence claim by claim; WP2 proceeds per claim, not after all of WP1.
- The five pillars in the skeleton are the starting structure and may change with reasons recorded.
- The adversarial reviewer is a separate agent or person who did not write the node.
