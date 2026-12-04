# Feature Specification: Argument node C16 (rhythmic and expressive control surfaces)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-133, child of `specs/rp-002-argument-nodes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-133 (`docs/lab/paper/ledger.json`), "Argument C16", priority P1. Claim C16:
"Explicit rhythmic and expressive parameters can improve control of measurable performance attributes." Depends on
the evidence tasks RP-098..RP-101 (C16-R1..R4).

## Context

C16 sits in pillar P2 "Musical control surfaces" (`argument-map.md`) with C15 and C18. The provisional edge in the map
is P1 → P2: the plan is where the control surfaces live (C01 enables C15, C16, C17, C18). The worker's revised claim
(`lit/C16.json`) already narrows C16: meter-aware rhythm representations and velocity/timing parameters make timing,
density and dynamics controllable and measurable; in learned generators, conditioning a part on shared context gives
measurable cross-part relations (beat alignment only in audio; chord agreement, outside the rhythm scope); no
symbolic evidence was found for rhythmic alignment between parts or for rule-based role rhythms; targets must be
style-relative, human-referenced ranges, not maxima; cited listening results concern the cited systems only.

Counted links (matrix): R1 3/3 direct (Pop Music Transformer, Makris 2019, FIGARO), R2 2/0 (PopMAG, JukeDrummer), R3
3/2 (GrooVAE, Cancino-Chacón, Oore), R4 3/1 (Gouyon and Dixon, Dixon et al., Yang and Lerch). All R1-R3 links are
learned models; none tests a rule-based or LLM-planned renderer.

The C16 entry in `counterarguments.md` names the strongest alternative: control over timing and velocity parameters
may be trivially satisfied by a deterministic renderer, so measured adherence reflects the compiler, not rhythm
quality; grid constraints can over-regularise; cross-part coupling can overshoot (MuseGAN). Scout round 3 adds
listening counterevidence (Senn 2016, Datseris 2019: quantized timing rated as well as or better than natural
microtiming), merged under RP-100 and pending re-review.

Experiments (`experiments.md`): X3 parameter control bears directly: `density` levels give monotone notes per bar
(ρ 0.88-0.89 sampled; post hoc ρ 0.97-0.98 over integer levels 1-4), while `energy` is a weak, thresholded density
control and does not control velocity (ρ ≥ 0.8 in 0 of 6). X6 lists `rhythm.accent_alignment` as a misassigned rhythm
metric. X1 (determinism) bears on the "trivially satisfied" counterargument only as a property of the renderer.

The node is written to its own file, `docs/lab/paper/argument-nodes/C16.md`; the lead merges nodes into
`argument-map.md`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: May the node cite links merged in RP-098..RP-101 that still await re-review? → A: No; only links counted in
  `claim-evidence-matrix.csv` at writing time. Pending merged items appear only in an "Open items" block outside the
  six fields, as "counted N + merged pending M" per reason (lead decision: closure counts only reviewed links).
- Q: Which counterargument is "strongest"? → A: The register entry (adherence trivially satisfied by a deterministic
  renderer; grid over-regularisation; coupling overshoot), because it bears on R1, R2 and R3 at once. The pending
  listening counterevidence (Senn, Datseris: quantized timing rated as well or better) is named in Open items and, if
  re-review counts it before writing, folded into the concession.
- Q: Which experiments bear on C16? → A: X3 (for: `density` monotone, ρ 0.88-0.89 sampled, 0.97-0.98 post hoc;
  limit: `energy` thresholded and no velocity control, 0 of 6); X1 bears only on the counterargument (a deterministic
  renderer makes adherence repeatable, which is conceded, not claimed as quality). X2, X4, X5, X6 and X7 are named as
  not bearing, with the claim each tests; X6's `rhythm.accent_alignment` note belongs to C13 (metric validity).
- Q: How are the ~250 words counted? → A: Words in the six field bodies, citation keys included, headings excluded;
  hard limit 275 (10% tolerance), as in the C01 node.
- Q: Which edges and relation labels are used? → A: supports, depends on, qualifies. The provisional "C01 enables
  C16" becomes "C16 depends on C01" (parameters live in the plan) if C01's final node keeps that edge; C16 supports
  C03 (procedural engines expose followed parameters) only if C03's text relies on rhythm/expression parameters;
  C13 qualifies C16 (measures are diagnostics, not quality); C15 and C18 are pillar siblings (no edge unless a
  dependence is stated in their text); C19 has no edge (rights scope). Each provisional edge is confirmed, revised or
  dropped with a one-line reason. (Dated note 2026-12-03, T052: under the RP-002 edge clarification "sibling" is not an
  edge label; the node reads "relates to C17 (energy), C18 (tempo)", non-inferential links with a one-line
  justification each, and drops the C15 sibling note.)
- Q: When does an edge whose other end is lead-owned count as decided for SC-004? → A: When the node states its
  relation and a one-line reason and marks it "proposed"; the reciprocation it awaits is listed in Open items. An
  edge with neither a relation nor a reason is undecided.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C16 holds and how far (Priority: P1)

A reviewer opens the C16 node and finds the claim as finally worded, why the four reasons together entail it, its
limits, the strongest objection with its answer or concession, the paper's own experiments with their actual results,
and the edges to other claims.

**Why this priority**: The node is the deliverable of RP-133 and the input for the manuscript's C16 sentences.

**Independent Test**: The node has all six fields, about 250 words or fewer, and every factual statement traces to a
counted link in `claim-evidence-matrix.csv`, the C16 entry in `counterarguments.md` or an X1-X7 result.

**Acceptance Scenarios**:

1. **Given** RP-098..RP-101 are implemented, **When** the node is written, **Then** the final wording says no more
   than the revised claim and the warrant is in "claim, because ..." form.
2. **Given** R2 has no direct counted link, **When** the warrant is written, **Then** cross-part rhythmic alignment is
   stated as unshown in symbolic music (or pending re-review if the Makris 2022 merge stands).
3. **Given** X3 shows `energy` does not control velocity, **When** experiments are cited, **Then** the node reports
   that result as a limit, next to the `density` result.

### User Story 2 - The counterargument is answered or conceded (Priority: P1)

**Independent Test**: The node names the "trivially satisfied by a deterministic renderer" alternative, concedes that
adherence is not quality, and rebuts only the part about measurability (the literature measures these attributes on
learned generators where adherence is not trivial).

### User Story 3 - Edges are explicit and non-circular (Priority: P2)

**Independent Test**: Each edge names the other claim, the relation (supports, depends on, qualifies) and a one-line
justification; no edge is used as support in both directions.

### Edge Cases

- Merged links from RP-098..RP-101 are still unreviewed: the node cites only counted links; merged items may be named
  as pending, never counted.
- The evidence tasks change C16's revised wording later: the node is reopened.
- An experiment result is ambiguous (X3 truncated levels): the post hoc result and its deviation note are both cited.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST contain six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The node's six field bodies MUST total 250 words or fewer (hard limit 275, headings excluded).
- **FR-003**: The warrant MUST explain why the reasons jointly entail the claim in "claim, because ..." form.
- **FR-004**: Every factual statement MUST trace to a counted matrix link, the C16 counterargument entry or an
  experiment result; repository experiments MUST NOT be presented as literature.
- **FR-005**: Bearing experiments MUST be cited with their actual results (X3 density and energy) and MUST NOT be read
  as quality or listening evidence; experiments that do not bear are named with the claim each tests.
- **FR-006**: The strongest counterargument MUST be the register entry that would defeat the most reasons.
- **FR-007**: Edges MUST be listed with relation and justification and confirm, revise or drop the provisional
  C01 → C16 edge in `argument-map.md`.
- **FR-008**: The node MUST be written only to `docs/lab/paper/argument-nodes/C16.md`; `argument-map.md`,
  `.specify/feature.json` and git state MUST NOT be touched.
- **FR-009**: The node MUST NOT claim better music, better groove or perceived quality.
- **FR-010**: The node MUST NOT be written before the lead's "proceed" and before RP-098..RP-101 are implemented.
- **FR-011**: Pending merged items MUST be listed in an "Open items" block outside the six fields, as "counted N +
  merged pending M" per reason.
- **FR-012**: The bearing-experiments field MUST cite X3 (density for, energy as limit) and X1 (counterargument only)
  with results, and name X2, X4-X7 as not bearing with the claim each tests.
- **FR-013**: The node MUST cite only matrix-counted links as support.
- **FR-014**: The qualifiers (in the qualifiers field or, where the revised claim already states them, in the final
  wording) MUST cover: evidence for metre and expression effects comes from learned models only; cross-part
  rhythmic alignment is shown only in audio, not between symbolic parts or for rule-based role rhythms; targets are
  style- and tempo-relative ranges, not maxima; cited listening results concern the cited systems, with no
  MidiGenesis listening claim.

### Key Entities

- **Claim node C16**: final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from C16, to claim, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: The six field bodies total 250 words or fewer (hard limit 275).
- **SC-003**: 0 untraced factual statements in a line-by-line trace check.
- **SC-004**: 100% of the provisional C16 edges in `argument-map.md` are confirmed, revised or dropped with a reason.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply (node form, strongest-counterargument rule, adversarial check by
  a separate reviewer).
- The adversarial check and manuscript alignment (ledger acceptance) are done by the lead after the node is delivered;
  this feature delivers the node file.
- Edges to C01, C03, C13, C15, C18 and C19 are checked against those claims' current text in `lit/C##.json`.
