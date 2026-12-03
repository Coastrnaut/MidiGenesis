# Feature Specification: Argument node C05 (executable musical tools)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-122, umbrella `specs/rp-002-argument-nodes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-122 Argument C05 (P1). Write the argument node for claim C05 'Executable musical tools
can reduce unsupported revision diagnoses' to docs/lab/paper/argument-nodes/C05.md (new file; the lead merges it into
argument-map.md): six fields - final wording, warrant, qualifiers, strongest counterargument with rebuttal or
concession, experiments X1-X7 bearing on it, and edges (C05 -> C07, C05 -> C13, pillar P3). About 250 words or fewer;
every statement traces to a counted link, counterargument entry or experiment result. Depends on RP-054..RP-057.
Research only; adversarial check and manuscript alignment are the lead's."

## Context and baseline

- Ledger: RP-122, kind argument, priority P1, status pending; acceptance in `docs/lab/paper/ledger.json`.
- Inputs: `lit/C05.json` (revised claim, 4 reasons, argument notes, contrary lists, counterargument, gaps), the C05
  rows of `claim-evidence-matrix.csv` (11 counted links at baseline), `counterarguments.md` section C05,
  `experiments.md` (X4 transactional edit safety; blocked RQ05 arm; exploratory P1a provider observations), and
  `argument-map.md` (pillar P3; provisional edges C05 → C07 and C05 → C13).
- The current revised claim is already heavily qualified: no musical tool test, reversal for non-local edits,
  unreliable step attribution.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: May the node cite links merged in RP-054..RP-057 that still await the lead's re-review? → A: Only as "(pending
  re-review)" qualifiers or counterevidence; the warrant rests on links counted in `claim-evidence-matrix.csv`.
- Q: Which counterargument is the strongest? → A: Apply the rule (defeats the most reasons if true; ties: music
  evidence) to the C05 register entries plus contrary entries merged in Phase B. Default expectation: "tools add their
  own failure modes and do not by themselves prevent hallucinated or invalid actions" (ReAct search errors; ToolBeHonest
  and tau-bench if merged), which bears on R1, R3 and the claim itself, ahead of "gains come from extra information"
  (Kamoi et al.; R1, R3). The choice and its count are recorded in the node's counterargument field.
- Q: How strong may the final wording be? → A: No stronger than the revised claim in `lit/C05.json`, condensed to at most
  60 words; it keeps "can", the text/code-agent scope, and the untested-for-music clause (softened only by a counted
  music link).
- Q: Which edges does the node state? → A: The two provisional edges of `argument-map.md`, both as "depends on":
  C05 → C07 (proposals are safe to apply only because edits are transactional) and C05 → C13 (diagnoses rest on metrics
  that are diagnostics, not quality); plus membership of pillar P3. No new edges without a justification from evidence.
- Q: How do the experiments bear? → A: X4 supports only the system-specific part of R3 (stale, locked and invalid edits
  refused, with the 24-of-80 semantic-refusal caveat, no AI actor); the RQ05 tool-grounded diagnosis arm is blocked
  (needs provider calls), so no experiment tests the claim's core; P1a tool-call counts are exploratory, one run per
  cell, and are not evidence for or against the claim. X1-X3, X5-X7 are stated as not bearing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader gets the complete C05 argument in one block (Priority: P1)

The integration lead needs one node, about 250 words or fewer, that states the claim as finally worded and why the four
reasons together support it, so the C05 sentences of the manuscript can be aligned to it.

**Why this priority**: The node is the ledger deliverable and the input to the adversarial check.

**Independent Test**: `argument-nodes/C05.md` has six labelled fields; each factual statement can be traced to a
counted link, a counterargument entry or an experiment result.

**Acceptance Scenarios**:

1. **Given** the four C05 evidence features are implemented (merged links awaiting re-review), **When** the node is
   written, **Then** its warrant cites only counted links, and any newly merged unreviewed link is marked as pending
   re-review.
2. **Given** that no study tests note-inspection tools for musical diagnoses (or only one unreviewed study does),
   **When** the final wording is set, **Then** it is no stronger than the revised claim in `lit/C05.json`.

### User Story 2 - Counterargument answered or conceded (Priority: P1)

**Independent Test**: The node names the counterargument that would defeat the most reasons if true (ties: the one
with music evidence) and gives a rebuttal or an explicit concession.

**Acceptance Scenarios**:

1. **Given** the C05 counterarguments (extra information rather than grounding; strict formats lower quality; tools add
   failure modes; diff edits lose for non-local edits; unreliable attribution), **When** the strongest is chosen,
   **Then** the choice rule (reasons defeated) is applied and stated in the feature's notes.

### User Story 3 - Experiments and edges stated honestly (Priority: P1)

**Independent Test**: X4 is cited with its actual result and scope (refusals of stale, locked and invalid edits; no AI
actor; single process); the blocked RQ05 arm and the non-confirmatory P1a observations are not presented as support;
edges C05 → C07 and C05 → C13 are each justified in one line.

### Edge Cases

- An evidence feature's re-review later rejects a merged link: the node is reopened (umbrella edge case).
- No experiment tests tool-grounded diagnosis: the node says so (RQ05 blocked) rather than citing X4 as diagnosis
  evidence.
- Circular support with C07 (C07 relying on C05): one direction is labelled "depends on".
- `argument-nodes/` does not exist yet: the node file creates it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST have six fields: final wording, warrant, qualifiers, counterargument with rebuttal or
  concession, bearing experiments, edges.
- **FR-002**: The warrant MUST explain in "claim, because ..." form why R1-R4 jointly entail the claim.
- **FR-003**: Every factual statement MUST trace to a counted link, a counterargument entry or an experiment result;
  repository experiments MUST NOT be presented as literature.
- **FR-004**: The strongest counterargument MUST be the register entry that would defeat the most reasons if true
  (ties: music evidence).
- **FR-005**: Experiments MUST be cited with their actual result and scope and MUST NOT be read as quality or listening
  evidence.
- **FR-006**: The node MUST be about 250 words or fewer and MUST NOT claim better music.
- **FR-007**: The node MUST be written only after RP-054..RP-057 are implemented (Phase B).
- **FR-008**: Writes are limited to `docs/lab/paper/argument-nodes/C05.md`; `argument-map.md` is not edited.
- **FR-010**: Links awaiting re-review MUST be marked "(pending re-review)" and MUST NOT carry the warrant.
- **FR-011**: The final wording MUST be at most 60 words and no stronger than the revised claim in `lit/C05.json`.
- **FR-012**: Edges MUST be labelled with a relation (depends on, supports, qualifies) and a one-line justification.
- **FR-009**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- **Claim node**, **Edge**, **Pillar**: as in `specs/rp-002-argument-nodes/data-model.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: Node length at most about 250 words (target 250, hard limit 275).
- **SC-003**: 100% of factual statements traceable to a named source (link key, counterargument entry or X id).
- **SC-004**: At least 2 edges, each with a one-line justification.
- **SC-005**: 0 statements of better music or listening quality.

## Assumptions

- The adversarial check, edge confirmation in the combined thesis and manuscript updates are the lead's steps.
- The node reflects the C05 evidence state after Phase B, with unreviewed links marked.
