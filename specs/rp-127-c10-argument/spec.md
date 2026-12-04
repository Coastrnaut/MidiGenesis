# Feature Specification: Argument node C10 (offline and remote boundaries and network disclosure)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-127, P1, kind argument)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-127 Argument C10. After the C10 evidence features RP-074..RP-077, write the C10
argument node to docs/lab/paper/argument-nodes/C10.md (new file; argument-map.md is not edited, the lead merges): final
claim wording, warrant ('C10, because R1-R4'), scope qualifiers, strongest counterargument from counterarguments.md with
rebuttal or concession, experiments X1-X7 bearing on the claim, and edges to other claims. Six-field block about 250
words or fewer; every statement traces to a counted link, counterargument entry or experiment result. Parent spec
specs/rp-002-argument-nodes."

## Context

Parent work package: `specs/rp-002-argument-nodes` (RP-WP2).

- Claim C10 (base wording): "Explicit offline and remote execution boundaries can reduce unnecessary network
  disclosure."
- The revised claim in `lit/C10.json` narrows it to "by design" (fewer requests, smaller payloads, fewer destinations,
  less retained text). The literature supports the design rationale and the size of the exposure, not a measured
  disclosure reduction for MidiGenesis, and gives no privacy guarantee. After consent the plan goes to the accepted
  provider under that provider's retention, so the boundaries reduce disclosure chiefly to non-provider parties and on
  declined or offline runs.
- Pillar P5 "Bounded operation and honest evaluation" (C10, C11, C12, C13, C14, C19) in `argument-map.md`; the map
  says C10-C12 bound the cost of P3 (grounded collaboration with providers).

Reasons (evidence features), counted links on 2026-12-03 (`claim-evidence-matrix.csv`):

- R1 (RP-074) local processing sends nothing to a remote operator: 4 counted, 1 direct (PAPILLON).
- R2 (RP-075) minimization limits what a recipient learns; LLM payloads carry more than needed: 4 counted, 1 direct
  (Ngong et al., LLM-judged).
- R3 (RP-076) default-deny destinations and data-flow policies block exfiltration: 4 counted, 1 direct (Progent,
  preprint, tool-call policies).
- R4 (RP-077) transcripts often contain sensitive material; opt-in retention avoids a default store: 3 counted, 1
  direct (Tran et al., survey).

Experiments (`docs/lab/paper/experiments.md`): X1-X7 ran with no network and no provider (Setup). None measures
network disclosure: the RQ10 arm (network-boundary traffic capture) is deferred in `preregistration.json`. Exploratory
provider logs (P1a, MG-286, MG-375, MG-607) are not confirmatory.

Counterargument register (`counterarguments.md` C10): "Disclosure is driven mainly by what is sent to an accepted
provider, not by architecture", plus contrary entries per reason (sync reintroduces exposure; local models weaker;
redaction leaves inferable content; minimization costs utility; policies cannot stop manipulation within allowed
flows; retention controls do not limit what users send).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-002-argument-nodes` reused).

- Q: Which counterargument is the strongest for C10? → A: The register's lead entry: "disclosure is driven mainly by
  what is sent to an accepted provider, not by architecture", because if true it would defeat R1-R3 (local work,
  minimization and allowlists all leave the accepted provider's share untouched). It is partly conceded (after consent
  the plan reaches the provider under its retention; local models are weaker, PAPILLON) and partly answered (the
  boundaries still cut disclosure to non-provider parties and on declined or offline runs, and R2's minimization
  bounds what even the accepted provider receives).
- Q: Which experiments bear on C10, and how? → A: None measures network disclosure. The node says that X1-X7 all ran
  with no network and no provider (the offline path completed every logged command), which shows only that offline
  operation is feasible for the substrate's tasks (bearing on R1's premise), and that the preregistered RQ10 traffic
  capture arm is deferred. Exploratory provider logs are not cited as disclosure evidence.
- Q: Which edges does the node state? → A: Qualifies C04-C06 (P3 provider use: bounds what collaboration discloses);
  related to C11 (the provider-neutral layer is where the local/remote boundary is chosen; C10 depends on it); related
  to C12 (bounded calls also mean fewer requests; complementary, not dependent); qualifies C09 (persistence: R4's
  opt-in transcript rule limits what versioned storage keeps). Each edge is marked "confirmed" or "flagged for the
  lead".
- Q: What format does the node file use? → A: A Markdown file with a `## C10` heading and six bold-labelled fields in
  the parent order, plus a one-line source note (outside the word count); the six fields total at most 275 words.
- Q: May the node cite links merged in RP-074..RP-077 but not yet re-reviewed? → A: Only marked "provisional
  (awaiting re-review)" and never as the sole support of a sentence; the warrant rests on counted links.

### Checklist review 2026-12-03

- Q: Is the register entry still the strongest counterargument after the RP-147 red team? → A: No. The strongest
  counterargument is chosen by the FR-005 rule from the `counterarguments.md` C10 entries and the RP-147 findings in
  `lit/redteam-C10.json` together. The red team's "declared boundaries are not measured disclosure" (third-party
  contacts outside consent gates, bypassable allowlists, clicked-through prompts, deferred RQ10) touches R1-R4 and so
  replaces the register's accepted-provider entry, whose substance stays in the final wording and qualifiers ("after
  consent the accepted provider gets the plan under its retention"). The quality-cost concession (weaker local models,
  PAPILLON 88.2 to 77.2) is required in the node or, when the 275-word budget does not allow, in the C10-R1 argument
  note, with the open-items note saying where it is (lead decision, round 4).
- Q: Which sources may a node statement trace to (SC-002)? → A: A counted link in `claim-evidence-matrix.csv`, an entry
  in `counterarguments.md` (C10), a finding in `lit/redteam-C10.json`, a reviewed fact recorded in `lit/C10.json`
  (reason notes, `review_response`, `redteam_response`, including MidiGenesis code and test facts such as MG-292 that
  are stated there with file and line) or an X1-X7 result in `experiments.md`. MidiGenesis code and tests are stated as
  this system's design or tests, never as literature. SC-002 is checked by tracing each sentence of the six fields to
  one of these sources.
- Q: Which heading and labels does the node use? → A: The form the lead merges under `## Claim nodes` in
  `argument-map.md`: a `### C10 (RP-127) - <short title>` heading and six bold labels in parent order (Claim (final),
  Warrant, Qualifiers, Strongest counterargument with **Response**, Experiments, Edges). This supersedes the `## C10`
  heading named in the contract and data model; an open-items note and the Sources note follow outside the word count.
- Q: What edge statuses count? → A: "confirmed" covers an edge set by the lead in a review round or reciprocated by the
  target node ("reciprocated"); "flagged" means flagged for the lead. The status may sit in the Edges field or in the
  open-items note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader can see why C10 holds and how far (Priority: P1)

A reviewer opens the C10 node and finds the final wording, why the four reasons jointly entail it, where it stops
holding (accepted provider, no measured reduction, no guarantee), the strongest objection and its answer, what the
paper's own experiments do and do not show, and how C10 connects to the other claims.

**Why this priority**: the node is the deliverable of RP-127 and the input the lead merges into the argument map.

**Independent Test**: `docs/lab/paper/argument-nodes/C10.md` contains exactly the six fields, the block is about 250
words or fewer, and each statement traces to a matrix link, a `counterarguments.md` entry or an X result.

**Acceptance Scenarios**:

1. **Given** RP-074..RP-077 are implemented, **When** the node is written, **Then** it states the final wording, a
   "C10, because R1-R4" warrant, qualifiers, the strongest counterargument with rebuttal or concession, the bearing
   experiments with actual results, and edges.
2. **Given** that no study measures disclosure reduction from an offline-by-default LLM application and the RQ10
   traffic test is deferred, **When** the node is written, **Then** the claim stays a design rationale and the gap is
   stated, never overstated.
3. **Given** that no X experiment measures disclosure, **When** the experiments field is written, **Then** it says so,
   names the deferred RQ10 arm, and cites only what X1-X7 do show (they completed offline with no provider) as a
   feasibility fact, not disclosure evidence.

### User Story 2 - Edges are consistent with the combined thesis (Priority: P2)

The lead can merge the node's edges into the dependency structure without contradictions.

**Independent Test**: each edge names its relation (supports, depends on, qualifies, qualified by, related to) and a one-clause justification;
no edge is circular as justification.

**Acceptance Scenarios**:

1. **Given** the map's "C10-C12 bound the cost of P3", **When** C10's edges are written, **Then** they state C10's own
   relations (for example qualifies C04-C06 provider use; relates to C11 provider-neutral layer and C12 bounded calls;
   relates to C09 persistence for opt-in transcripts), each confirmed or flagged for the lead.

### Edge Cases

- Evidence counts change after the lead's re-review of links merged in RP-074..RP-077: the node is reopened.
- A sentence relies on a merged link still awaiting re-review: it is marked provisional or avoided, never the sole
  support.
- Two counterarguments compete for "strongest": the one that would defeat the most reasons if true wins (the register's
  accepted-provider objection touches R1-R3; ties go to the entry with direct LLM evidence).
- Merged contrary evidence on exposed local inference servers (RP-074) may sharpen the qualifiers (loopback binding);
  it is used only if merged.
- An evidence feature drops all its new candidates: the node rests on that reason's counted links only and the
  sentence is narrowed to what they show.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C10.md` (created by this feature);
  `argument-map.md` MUST NOT be edited.
- **FR-002**: The node MUST contain six fields: final wording; warrant; qualifiers; strongest counterargument with
  rebuttal or concession; bearing experiments; edges.
- **FR-003**: The warrant MUST be in "C10, because ..." form and explain why R1-R4 jointly entail the claim.
- **FR-004**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv`, an entry in
  `counterarguments.md` or an X1-X7 result; repository tests MUST NOT be presented as literature.
- **FR-005**: The strongest counterargument MUST be the entry (from `counterarguments.md` C10 or `lit/redteam-C10.json`)
  that would defeat the most reasons if true; ties go to the entry with direct LLM evidence.
- **FR-006**: Bearing experiments MUST be cited with their actual results, including that none measures disclosure,
  and MUST NOT be read as privacy or quality evidence.
- **FR-007**: The block MUST be about 250 words or fewer.
- **FR-008**: The node MUST NOT be written before RP-074..RP-077 are implemented (Phase B order).
- **FR-009**: No git writes, no product code, no MG IDs, no provider spend, no network capture; no edits to
  `argument-map.md`, the manuscript, other argument nodes, the research ledger or `.specify/feature.json`.
- **FR-010**: Links merged but not yet re-reviewed MAY appear only marked "provisional" and never as the sole support
  of a statement.
- **FR-011**: The node file MUST use the `### C10 (RP-127) - <short title>` heading (see Clarifications), six
  bold-labelled fields in parent order and a source note excluded from the word count.
- **FR-012**: The node MUST state that no privacy guarantee is claimed and that after consent the accepted provider
  receives the plan under its own retention.
- **FR-013**: The experiments field MUST cite the offline completion of X1-X7 only as a feasibility fact for R1's
  premise and MUST name the deferred RQ10 traffic-capture arm.
- **FR-014**: Each edge MUST be marked "confirmed" or "flagged for the lead".

### Key Entities

- **Claim node C10**: final wording, warrant, qualifiers, counterargument plus rebuttal or concession, experiments,
  edges.
- **Edge**: from C10, to claim, relation (supports, depends on, qualifies, qualified by, related to), justification,
  status (confirmed or flagged for the lead).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields are present and non-empty.
- **SC-002**: 0 untraced factual statements, checked by tracing every sentence.
- **SC-003**: The six fields total at most 275 words (250 plus 10% tolerance).
- **SC-004**: The experiments field states explicitly that no X experiment measures disclosure.
- **SC-005**: Every edge names a relation and a justification; 0 circular justifications.

## Assumptions

- The independent adversarial check and the manuscript update are done by the lead after merging (parent spec).
- Final wording starts from the revised claim in `lit/C10.json` and is shortened to fit the block.
- Phase B starts only after the lead's "proceed"; the node is written after the four evidence features.
