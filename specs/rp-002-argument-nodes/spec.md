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

### Checklist review 2026-12-03

Independent review of `checklists/argumentation.md` (T033) by a reviewer who did not write this spec. These
clarifications record decisions already taken in delivery or fill gaps the checklist found; where they differ from
text above, they supersede it.

- Q: Where do nodes live and what is their heading? → A: One file per claim, `docs/lab/paper/argument-nodes/C##.md`,
  linked from the argument-map.md status table (not inline under `## Claim nodes`; see status.md T044). Each file
  starts with `### C## (RP-1xx) - <short title>` followed by the bullet fields of contracts/argument-node.md
  (`Claim (final)`, `Warrant`, `Qualifiers`, `Strongest counterargument` with `**Response:**`, `Experiments`,
  `Edges`, then `Check`). Notes outside the six fields (open items, sources) may follow and are not part of the node.
  argument-map.md keeps the thesis, pillars, dependency structure, Edges tables and status table. FR-001's "in the
  argument map" means "linked from the argument map".
- Q: How are the "about 250 words" counted? → A: Whitespace-separated tokens of the six field lines, bold labels
  included; the heading, bullet markers, the Check line and notes outside the fields are excluded. Target 250, hard
  limit 275.
- Q: What does a concession contain (CHK002)? → A: It names what the counterargument takes away (which reason,
  scope or effect is given up) and the matching change: the `Claim (final)` wording drops or narrows that part, or a
  qualifier states it. A concession that leaves the claim wording and qualifiers unchanged is not a concession.
- Q: What makes the combined thesis final (CHK003)? → A: Its wording in argument-map.md `## Combined thesis` is the
  conjunction of the pillar statements, each no stronger than the `Claim (final)` wordings of its member nodes and
  carrying their strongest shared qualifier; it is final when all 20 nodes have passed their check (FR-007), and the
  manuscript abstract and introduction are then aligned to it (T029).
- Q: What separates a warrant from a restatement of the reasons (CHK004)? → A: Besides "claim, because R1..R4", the
  warrant contains a joining step: one clause that says how the reasons together reach the claim (which reason
  covers which part of the claim, or why no reason alone suffices). A list of R1-R4 without that clause does not meet
  FR-002.
- Q: What do the edge relations mean (CHK006)? → A: `A supports B`: A's claim is a premise for part of B's warrant;
  its inverse is `B depends on A` (or `B supported by A`). `A qualifies B`: A limits B's scope or strength without
  being a premise; inverse `B qualified by A`. Only these count as edges (SC-004) and each appears in both nodes.
  Other links ("relates to", pillar siblings, "P# with") are non-inferential, listed as such in argument-map.md
  `## Edges`, and carry no support.
- Q: When does a manuscript sentence "say no more than its node" (CHK007, CHK011)? → A: When every assertion in it
  maps to a field of the node, it keeps the node's qualifiers that bound that assertion, and it does not widen scope
  (more systems, styles or providers), turn "can"/design rationale into a measured result, or add a quality or
  listening claim. The lead compares claim by claim and records per claim the sentences checked and any rewrite in
  status.md; SC-005 counts sentences failing this test.
- Q: Is the ban on music-quality claims node-level too (CHK009)? → A: Yes: no node field, thesis sentence or
  manuscript sentence claims better music or listening quality (FR-005, FR-006, contract rule, FR-008 by
  transitivity); symbolic metrics are named as diagnostics (C13).
- Q: Why is a sample of 5 enough for SC-002 (CHK010)? → A: The sample takes one node per pillar P1-P5, chosen by the
  auditor, not the author. Any untraced statement extends the audit to every node of that pillar; SC-002 is met only
  with 0 untraced statements in all audited nodes.
- Q: What if a claim's evidence ends blocked or with fewer than 2 reasons supported (CHK012)? → A: The node is still
  written. `Claim (final)` keeps only what the supported reasons carry (or is labelled design rationale), the
  qualifiers name the blocked or unsupported reasons, and the warrant does not lean on them.
- Q: What is reopened when a node changes (CHK013)? → A: A node is reopened when WP1, a red team or a review changes
  its claim wording, a counted link or a bearing result. Every node with an edge to it re-checks its Edges field and
  any field that cites the changed node; argument-map.md Edges tables are refreshed in the same change.
- Q: May WP2 add literature (CHK017)? → A: No. A node cites only works counted in claim-evidence-matrix.csv or
  entered in counterarguments.md / lit/redteam-C##.json through WP1 or the red-team features (RP-138..RP-157) and
  integrate.py. A source found while writing a node goes to its WP1 or red-team owner first.
- Q: What if a reason's WP1 `argument_note` is missing (CHK018)? → A: The node author writes from the matrix rows and
  the reason entries in lit/C##.json, marks the gap in the node's notes outside the six fields and in status.md, and
  the node cannot pass its check until the note exists.

### Lead decisions 2026-12-03 (T047, T030, T056)

- Q: Where does the FR-007 per-node check live? → A: The independent review files
  `docs/lab/paper/evidence/literature/review-round*-C##.json` are the per-node checks (their `node_review` holds the objections, their
  closure field the resolution). `adversarial-review.md` "Round 2 (node checks)" indexes them: one line per claim naming
  the latest review file with a `node_review`, its closure and the FR-007 verdict (pass, revise, concede). That index
  is the round-2 record FR-007 and the Clarification above ask for; the argument-map status column names the same file.
- Q: Does a statement about MidiGenesis's own code trace under FR-003? → A: Yes, as a repository fact (never as
  literature), when a review file's code check (`code_alignment`, `code_fact_checks`, `code_check`) or the claim
  file's `gaps` records it as verified at a named revision. The trace audit (SC-002) lists such statements separately.
- Q: Which word count governs when task text names another method? → A: The Clarification above (six field lines,
  bold labels counted, bullet markers, heading and Check line excluded, hard limit 275). A count that includes bullet
  markers is higher by the number of bullets and is not the rule.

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
