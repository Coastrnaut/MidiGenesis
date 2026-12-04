# Feature Specification: Argument node C08 (editable symbolic outputs support roundtrip and cross-tool inspection)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-125)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-125 Argument C08. After the C08 evidence tasks RP-066..RP-069, write the C08 node to
docs/lab/paper/argument-nodes/C08.md (create it; do not edit argument-map.md). Six fields, about 250 words or fewer:
final wording; warrant; qualifiers; strongest counterargument with rebuttal or concession; experiments X1-X7 bearing
on it; edges to other claims. Adversarial check and manuscript update are done by the lead."

## Context and baseline

Umbrella: `specs/rp-002-argument-nodes` (node = six-field block of about 250 words or fewer; strongest counterargument
= the entry in `counterarguments.md` that would defeat the most reasons, ties to the one with music evidence).
`argument-map.md` row C08 (task RP-125) is `pending`; C08 sits in pillar P4 "Safe, recorded state" with C07, C09, C20.
Current revised claim in `lit/C08.json`: editable symbolic outputs in standard formats (MIDI, MusicXML) can support
cross-tool inspection and measurable roundtrip comparison, but each format omits information the other carries, so
lossless roundtrip holds only for the shared subset and losses must be measured after canonicalization.
`counterarguments.md` C08 (strongest): deterministic roundtrip is a property of an exporter/importer pair, not of the
formats; different tools implement the same format differently, so cross-tool inspection can surface tool artefacts.
The RP-068/RP-069 scout candidate "Encoding Matters" (exporter-dependent MusicXML, measured translation losses) may
strengthen it. Experiments in `experiments.md` bearing on C08: X5 roundtrip compile → decompile → compile (21 of 44
identical; MGL fixtures 19/20; `generate` projects 2/24; all 2,521 lost events are same-pitch overlaps dropped by the
decompiler with a warning; the MIDI export/re-import and tempo/metre comparisons were not run) and X1 determinism
(byte-identical MIDI and canonical events for a fixed build, input and seed on one machine).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is the final wording the original claim or the narrowed one? → A: The narrowed revised claim (standard formats
  support cross-tool inspection and measurable roundtrip comparison; lossless only for the shared subset; losses
  measured after canonicalization), shortened to one sentence; "deterministic roundtrip" is not asserted for formats.
  Exact sentence is set after Phase B.
- Q: Which counterargument is strongest? → A: The `counterarguments.md` C08 entry (roundtrip is a property of the tool
  pair), strengthened by "Encoding Matters" if RP-068/RP-069 merge it; answered by concession (tool-pair dependence) and
  by rebuttal of scope (the paper measures its own pair in X5 and reports losses rather than assuming them away).
- Q: How are unreviewed links shown? → A: A "(unreviewed)" marker after each work merged in revision 3.
- Q: Which experiments are listed? → A: X5 (with its negative 2/24 result, the overlap-drop cause and the unrun MIDI
  re-import) and X1 (determinism, one machine); others only if `experiments.md` attributes a result to export or
  roundtrip.
- Q: What is the file format? → A: Markdown, heading `### C08 (RP-125) - <title>` (updated 2026-12-03, RP-002 T049: was `## C08`; all 20 nodes now use this heading form), six bold-labelled fields in the `argument-map.md` order
  (final wording, warrant, qualifiers, counterargument, experiments, edges), ready for the lead to paste.
- Q: Which counterargument is used if RP-068/RP-069 drop "Encoding Matters"? → A: The `counterarguments.md` C08 entry
  alone (tool-pair dependence, with mir_eval as its analogy), answered the same way.
- Q (checklist review): Does the final wording follow the Context text above? → A: No; it follows the `revised_claim`
  in `lit/C08.json` current when the node is written or re-reviewed (review rounds 3-5 and the RP-145 reconcile narrowed
  it to "formats that named tools read" and "differences enumerable after normalisation for a named tool and metric").
  The Context paragraph is the 2026-12-03 baseline only.
- Q (checklist review): Which counterargument is strongest after the red team? → A: Under the literature red-team rule,
  the RP-145 red-team result (`lit/redteam-C08.json`, `strongest_counterargument`: cross-tool inspection measures the
  tools, not the music, and no MIDI or MusicXML roundtrip ran) supersedes the `counterarguments.md` entry because it
  defeats all four reasons and carries measured music evidence; the earlier two answers apply only before RP-145.
- Q (checklist review): What must the warrant cover? → A: All four reasons, each with its contribution: R1 and R3 make
  outputs inspectable in other tools, R2 makes event-level comparison well defined, R4 makes differences countable for
  a named tool and metric (research.md decision 1), each naming its counted works.
- Q (checklist review): How is "every statement traces to a source" checked? → A: Each sentence of the warrant,
  qualifiers, counterargument and experiments fields names a work that is a link or contrary entry of `lit/C08.json`, a
  reason ID (R1-R4), the red team (`redteam-C08.json`) or `counterarguments.md`, or an X ID from `experiments.md`; the
  lead checks this by reading the node against those files. Words are counted by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded), at most 275 (updated 2026-12-03, RP-002 T049: was `wc -w` on the whole file, heading included).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C08 holds and how far (Priority: P1)

A reviewer opens the C08 node and sees the final claim wording, why the four reasons jointly support it, its scope
limits, the strongest objection with its answer or concession, the paper's own tests that bear on it, and how it
connects to the other claims.

**Why this priority**: The node is the deliverable of RP-125 and feeds the lead's merge into `argument-map.md`.

**Independent Test**: `docs/lab/paper/argument-nodes/C08.md` contains the six fields, about 250 words or fewer, and
every statement traces to a counted or newly merged link in `lit/C08.json`, an entry in `counterarguments.md`, or an X
result in `experiments.md`.

**Acceptance Scenarios**:

1. **Given** RP-066..RP-069 are implemented, **When** the node is written, **Then** its warrant uses only their final
   links and argument notes.
2. **Given** no generator-roundtrip study exists in the literature, **When** the warrant is written, **Then** it says
   the roundtrip evidence for MidiGenesis is the paper's own X5.
3. **Given** X5 found only 2 of 24 `generate` projects identical, **When** experiments are listed, **Then** that
   negative result and the unrun MIDI re-import are stated alongside the 19/20 MGL result.

### User Story 2 - The node's edges fit the combined thesis (Priority: P2)

The lead needs the node's edges to name other claims by ID, so the dependency structure in `argument-map.md` can be
confirmed or corrected.

**Independent Test**: The edges field names each linked claim ID with a one-phrase relation, and each edge matches or
explicitly corrects a provisional dependency in `argument-map.md`.

**Acceptance Scenarios**:

1. **Given** the provisional pillar P4 and "P1 + P4 → reproducibility", **When** the node is written, **Then** C08's
   edges to C07, C09, C20 (P4), C01 (compiled output is what is exported) and C13 (counts are diagnostics) are confirmed
   or corrected with a reason.

### Edge Cases

- An evidence task narrows a reason further: the node uses the narrowed wording.
- A merged link is later rejected by the lead's re-review: the node marks which statements rest on unreviewed links.
- The 250-word limit cannot hold all six fields: fields are shortened, not dropped; "about" allows at most 10% over.
- X1 shows determinism only for one machine and build: the node says so.
- X5 tests MGL compile/decompile, not MIDI or MusicXML re-import: the node does not present it as a format roundtrip.
- "Encoding Matters" is dropped by both evidence features: the counterargument field cites only `counterarguments.md`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C08.md` (new file) and MUST NOT edit
  `argument-map.md`, `counterarguments.md` or the manuscript.
- **FR-002**: The node MUST have exactly six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-003**: The node MUST be about 250 words or fewer (at most 275).
- **FR-004**: Every factual statement MUST trace to a counted or newly merged link of C08, a `counterarguments.md`
  entry, a `lit/redteam-C08.json` finding or an X1-X7 result; unreviewed links MUST be marked as such.
- **FR-005**: The final wording MUST NOT claim lossless or deterministic roundtrip as a property of the formats.
- **FR-006**: The counterargument MUST be chosen by the umbrella rule and answered or conceded explicitly.
- **FR-007**: Experiments MUST include X5 and X1 with their scope limits and every result against the claim.
- **FR-008**: Edges MUST name claim IDs and a relation each.
- **FR-009**: No git writes; quotes under 15 words.

### Key Entities

- **Node**: claim ID, final wording, warrant, qualifiers, counterargument (+ response type: rebuttal or concession),
  experiments (ID, result, bearing), edges (claim ID, relation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present; word count at most 275.
- **SC-002**: 100% of cited works are counted or newly merged C08 links (unreviewed ones marked).
- **SC-003**: At least 2 experiments (X5, X1) stated with scope limits, including X5's 2/24 result.
- **SC-004**: At least 4 edges named by claim ID.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply.
- The node is written only after RP-066..RP-069 implement steps (Phase B); the adversarial check and manuscript update
  belong to the lead.
- Pillar and provisional dependencies come from `argument-map.md` as of 2026-12-03.
