# Feature Specification: Argument node C03 (procedural generators complement LLMs without training)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-120)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-120 Argument C03. After the C03 evidence tasks RP-046..RP-049, write the C03 node to
docs/lab/paper/argument-nodes/C03.md (create it; do not edit argument-map.md). Six fields, about 250 words or fewer:
final wording; warrant; qualifiers; strongest counterargument with rebuttal or concession; experiments X1-X7 bearing
on it; edges to other claims. Adversarial check and manuscript update are done by the lead."

## Context and baseline

Umbrella: `specs/rp-002-argument-nodes` (node = six-field block of about 250 words or fewer; strongest counterargument
= the entry in `counterarguments.md` that would defeat the most reasons, ties to the one with music evidence).
`argument-map.md` row C03 (task RP-120) is `pending`; C03 sits in pillar P1 "Plan, then realise" with C01, C02, C17.
Current revised claim in `lit/C03.json` already concedes: training-free generators encode constraints and expose
parameters whose adherence is measured (affect settings, one tension example); a corpus-trained non-deep model rated
on par with a deep one is not evidence for training-free ones; almost all algorithmic composition falls short of
professional composers; no study measures complementarity of procedural engines with general LLMs.
`counterarguments.md` C03: trained end-to-end models match or exceed hand-built systems; knowledge engineering is
costly and can sound generic; complementarity with LLMs is unshown. The scout-contra candidate (Yeh et al. 2021:
deep harmonizers preferred over non-deep ones by listeners) may strengthen it after RP-046. Experiments bearing on
C03 in `experiments.md`: X1 determinism (names C03-R4) and X3 parameter control (density strong, energy weak).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is the final wording the original claim or a narrowed one? → A: Narrowed: training-free procedural generators
  supply encoded constraints, followed parameters and seed-reproducible realisation without model training; their
  complementarity with general LLMs is argued from these properties, not measured. Exact sentence is set after Phase B.
- Q: Which counterargument is strongest? → A: The `counterarguments.md` C03 entry (trained end-to-end models match or
  exceed hand-built systems; complementarity unshown), strengthened by Yeh et al. 2021 if RP-046 merges it; answered by
  scope (the claim is about control and checkability, not quality) and conceded on quality.
- Q: How are unreviewed links shown? → A: A "(unreviewed)" marker after each work merged in revision 3.
- Q: Which experiments are listed? → A: X1 (determinism, one machine) and X3 (density strong, energy weak); another X
  only if `experiments.md` attributes its result to procedural engines.
- Q: What is the file format? → A: Markdown, heading `### C03 (RP-120) - <title>` (updated 2026-12-03, RP-002 T049: was `## C03`; all 20 nodes now use this heading form), six bold-labelled fields in the `argument-map.md`
  order (final wording, warrant, qualifiers, counterargument, experiments, edges), ready for the lead to paste.

### Session 2026-12-03 (checklist review, after delivery)

- Q: Where does each field's content come from? → A: Final wording: `revised_claim` in `lit/C03.json` (shortened, not
  changed in meaning). Warrant and qualifiers: the counted links, argument notes and `revised_text` of C03-R1..R4 in
  `lit/C03.json`. Counterargument: the C03 section of `counterarguments.md` plus contrary entries and
  `redteam_response` in `lit/C03.json` (red team RP-140). Experiments: X results in `experiments.md`. Edges: the
  provisional dependencies in `argument-map.md` and the other claims' nodes.
- Q: Must the warrant cover every reason? → A: Yes: it names each of R1-R4 by ID and states in one clause what each
  contributes; a reason that was replaced (C03-R3, now checkability; the old R3 is in `displaced_reasons`) is cited
  in its current form.
- Q: When is the "(unreviewed)" marker removed? → A: When a `review-round*-C03.json` file records the independent
  re-review of that work; the delivered node carries none because every cited work was reviewed by round 8.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C03 holds and how far (Priority: P1)

A reviewer opens the C03 node and sees the final claim wording, why the four reasons jointly support it, its scope
limits, the strongest objection with its answer or concession, the paper's own tests that bear on it, and how it
connects to the other claims.

**Why this priority**: The node is the deliverable of RP-120 and feeds the lead's merge into `argument-map.md`.

**Independent Test**: `docs/lab/paper/argument-nodes/C03.md` contains the six fields, about 250 words or fewer, and
every statement traces to a counted or newly merged link in `lit/C03.json`, an entry in `counterarguments.md`, or an
X result in `experiments.md`.

**Acceptance Scenarios**:

1. **Given** RP-046..RP-049 are implemented, **When** the node is written, **Then** its warrant uses only their final
   links and argument notes.
2. **Given** no study measures complementarity with LLMs, **When** the final wording is set, **Then** the wording does
   not assert measured complementarity, or the node concedes it explicitly.
3. **Given** X3 shows `energy` is a weak, thresholded control, **When** experiments are listed, **Then** that negative
   result is stated alongside the strong `density` result.

### User Story 2 - The node's edges fit the combined thesis (Priority: P2)

The lead needs the node's edges (supports, depends on) to name other claims by ID, so the dependency structure in
`argument-map.md` can be confirmed or corrected.

**Independent Test**: The edges field names each linked claim ID with a one-phrase relation, and each edge matches or
explicitly corrects a provisional dependency in `argument-map.md`.

**Acceptance Scenarios**:

1. **Given** the provisional edges P1 -> P2 and P1 + P4 -> reproducibility, **When** the node is written, **Then** C03's
   edges to C01, C02, C17, the P2 claims (C15, C16, C18) and C20 are confirmed or corrected with a reason.

### Edge Cases

- An evidence task ends with a reason narrowed further: the node uses the narrowed wording.
- A merged link is later rejected by the lead's re-review: the node marks which statements rest on unreviewed links.
- The 250-word limit cannot hold all six fields: fields are shortened, not dropped; "about" allows at most 10% over.
- X1 shows determinism only for one machine and build: the node says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C03.md` (new file) and MUST NOT edit
  `argument-map.md`, `counterarguments.md` or the manuscript.
- **FR-002**: The node MUST have exactly six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-003**: The node MUST be about 250 words or fewer (at most 275).
- **FR-004**: Every factual statement MUST trace to a counted or newly merged link of C03, a `counterarguments.md`
  entry or an X1-X7 result; unreviewed links MUST be marked as such.
- **FR-005**: The final wording MUST not claim better music or measured complementarity with LLMs, and MUST agree in
  meaning with `revised_claim` in `lit/C03.json` at the time of writing.
- **FR-006**: The counterargument MUST be chosen by the umbrella rule and answered or conceded explicitly.
- **FR-007**: Experiments MUST include X1 and X3 with their scope limits and any result against the claim.
- **FR-008**: Edges MUST name claim IDs and a relation each.
- **FR-009**: No git writes; quotes under 15 words.

### Key Entities

- **Node**: claim ID, final wording, warrant, qualifiers, counterargument (+ response type: rebuttal or concession),
  experiments (ID, result, bearing), edges (claim ID, relation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present; word count at most 275.
- **SC-002**: 100% of cited works are counted or newly merged C03 links (unreviewed ones marked).
- **SC-003**: At least 2 experiments (X1, X3) stated with scope limits.
- **SC-004**: At least 4 edges named by claim ID.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply.
- The node is written only after RP-046..RP-049 implement steps (Phase B); the adversarial check and manuscript update
  belong to the lead.
- Pillar and provisional dependencies come from `argument-map.md` as of 2026-12-03.
