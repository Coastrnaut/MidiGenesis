# Feature Specification: Argument node C17, section-level plans and full-song structure (RP-134)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-134, kind argument, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-134 Argument C17. Write the C17 argument node to
docs/lab/paper/argument-nodes/C17.md (new file; the lead merges it into argument-map.md). Six fields: final wording,
warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments X1-X7, edges. About
250 words. Depends on RP-102..RP-105. Reuse the definitions of specs/rp-002-argument-nodes. Claim: Section-level plans
can improve measurable full-song brief adherence."

## Context

- Original claim: "Section-level plans can improve measurable full-song brief adherence."
- Revised claim (`lit/C17.json`): because end-to-end generators show weak long-range structure and repeated,
  boundary-marked sections are pervasive in popular songs, explicit section-level plans are a plausible route to
  measurable full-song structure (section counts, recurrence, boundary cadences, tension curves); direct evidence that
  section plans improve brief adherence is limited to trained hierarchical systems, and no study measures full-song
  brief adherence for LLM-authored section plans.
- Reasons (matrix counts, 2026-12-03): R1 local generators lose long-range repetition (supported, 3 counted, 0
  direct); R2 repeated material as anchors (narrowed, 2 counted, 1 direct, correlational); R3 seams generated from both
  sides and checked (narrowed, 3 counted, 1 direct, null listener result); R4 tension targets per bar at fixed length
  (narrowed, 3 counted, 2 direct, approximately separable at short lengths, tonal tension only).
- Strongest counterargument (`counterarguments.md`, C17): full-song structure may emerge from scale and better
  attention (Music Transformer, Museformer, Text2midi) without section plans; measured brief-adherence gains could
  reflect the metric matching the plan format (circularity); no study shows LLM-authored section plans fix long-range
  structure. RP-102 adds NotaGen (scout-contra) as a further scale-based challenge, pending re-review.
- Pillar P1 (plan, then realise) with C01, C02, C03. Map dependency: C01 enables C15-C18 (plan layer).
- Shared sources across claims (not independent corroboration): Dai et al. 2022 (C02-R3 and C17-R1), Wang et al. 2024
  whole-song (C02 closest work), MorpheuS (C03-R1/R2 and C17-R4), Museformer (C02-R1 and C17-R1 contrary), Yin et al.
  2023 (C02-R1 and C17-R1 contrary).
- Experiments (`experiments.md`): none of X1-X7 generates or scores section plans, full-song form, recurrence across
  sections, seams or tension curves. Neighbouring results: X2 brief adherence tied at ceiling on tempo, key and metre;
  duration was never scored in the structured arm (preset defaults, e.g. 77.8 s for a 180 s request); X3 `energy` is a
  weak, thresholded control of density and does not control velocity in 8-bar previews; X6 `melody.motif_recurrence`
  dropped under pitch shuffle in 24 of 24 pieces (a construct check of a recurrence metric, not a quality result); X1
  determinism (72/72, 60/60) bears on reproducing a planned realisation.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: How long is the final wording? → A: One or two sentences: explicit section-level plans give checkable full-song
  structure targets (section count and order, recurrence, boundary cadences, per-section tension), which local
  generation does not reliably produce; whether they improve brief adherence for LLM-authored plans is untested. Study
  details move to qualifiers.
- Q: Does the node keep "brief adherence" in the claim? → A: Only as the untested target: the node states
  "measurable full-song structure" as supported and "brief adherence" as open, to avoid the circularity objection.
- Q: Which experiments does the node cite? → A: It states that no X experiment tests section plans or full-song
  structure. It cites X2 (ceiling on tempo/key/metre; duration not scored in the structured arm) as limiting any
  adherence reading, X3 (`energy` weak and thresholded) as limiting an "energy" section field (the literature concerns
  tonal tension), X6 (`motif_recurrence` falls under shuffle, 24/24) as a construct check that recurrence is measurable,
  and X1 only for repeatable realisation; each labelled as not evidence for the claim itself. X4, X5, X7 do not bear.
- Q: Which edges does the node propose? → A: Depends on C01 (plan layer); sibling of C02 (hierarchical plans; shared
  sources disclosed, so not independent); depends on C03 (engines realise sections; MorpheuS shared); qualified by
  C13 (structure metrics are diagnostics; circularity); supports C18 (album plans build on section plans); related to
  C16 (energy and expression parameters; X3). Each marked "proposed, for the lead's thesis step".
- Q: How are links awaiting re-review used? → A: Statements resting on merged links are marked "(pending re-review)"
  and never rest on such a link alone; closure language uses counted links only ("counted N + merged pending M").
- Q: How is the word limit counted? → A: The six fields including their labels (heading, "Open items" and "Check" lines excluded); target about 250,
  hard limit 275.
  Open items (merged links not used, cross-claim key issues) go in an "Open items" block outside the six fields, as in
  the C01 node.
- Q: Which register entry is "strongest" when the C17 entry bundles two objections? → A: Emergence by architecture
  or scale (Museformer, Music Transformer, NotaGen pending re-review), because if true it defeats R1 and removes the
  need that R2-R4 serve; circularity is handled under qualifiers and the C13 edge, not as the main counterargument.
- Q: Which link counts does the node quote? → A: The matrix counts at write time (counted links only), each reason as
  "counted N + merged pending M" where merged links exist; no count includes unreviewed links.
- Q: (checklist review 2026-12-03) Which text is the source of the final wording once review rounds have changed
  `lit/C17.json`? → A: The current `revised_claim` and reason texts in `lit/C17.json` (after RP-102..RP-105, review
  rounds 3-6 and the RP-154 red-team answers), shortened to the node's budget; the Context paragraph above is the
  baseline at specification time, not the target.
- Q: (checklist review 2026-12-03) The RP-154 red team replaced the register entry as the strongest objection. Which
  one does the node use? → A: The red-team objection (plan-shaped metrics are circular and the plan is not shown to
  help: TOMI's shared section sequence, Museformer's plan-free full-song structure, M6(GPT)3 without a plan
  ablation). It absorbs both halves of the register entry (emergence by architecture or scale, and circularity), so
  circularity may appear in the counterargument field as well as under qualifiers. FR-004 is worded accordingly.
- Q: (checklist review 2026-12-03) Which edge set is final when the lead's thesis step changed the proposed edges?
  → A: The edges recorded in `argument-map.md` by the lead win (C02 supports C17; C15 supports C17; C17 supports
  C18; qualified by C13; relates to C16; depends on C01 and C03); the "sibling of C02" proposal above is superseded.
  Each edge in the node still names target, relation and a one-line justification (SC-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete C17 node (Priority: P1)

A reader or reviewer opens the C17 node and sees the final claim wording, why the four reasons jointly entail it, its
limits, the strongest objection with its answer, what the paper's own tests do and do not show, and how C17 connects
to other claims.

**Why this priority**: The node is the deliverable of RP-134.

**Independent Test**: `docs/lab/paper/argument-nodes/C17.md` contains six labelled fields, about 250 words or fewer,
and each factual statement traces to a counted or merged link in `lit/C17.json`, a `counterarguments.md` entry or an
`experiments.md` result.

**Acceptance Scenarios**:

1. **Given** RP-102..RP-105 are implemented, **When** the node is written, **Then** it uses their final reason texts
   and argument notes.
2. **Given** no X experiment tests section plans, **When** the experiments field is written, **Then** it says so and
   any X result cited is labelled as bearing on a neighbouring property.
3. **Given** the strongest counterargument, **When** written, **Then** it is conceded in part (architecture and scale
   narrow the gap; brief adherence untested) and answered where the evidence allows (checkable targets that local
   generation does not reliably produce over full-song spans).
4. **Given** R2 is correlational and R3's listener result is null, **When** qualifiers are written, **Then** they say
   so.

### User Story 2 - Edges consistent with the combined thesis (Priority: P2)

**Independent Test**: Each edge names its target claim, relation (supports, depends on, qualifies, sibling) and a
one-line justification; no circular support; shared sources with C02 and C03 are disclosed.

### Edge Cases

- A merged link is rejected at the lead's re-review: no node statement rests on it alone.
- An RP-102..RP-105 feature changes a reason's wording proposal: the node uses the text in `lit/C17.json` and notes the
  proposal as an open item.
- An edge conflicts with another claim's node (C01, C02, C18): recorded for the lead's thesis step, not resolved here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST have six fields with these exact labels, in this order: "Claim (final)", "Warrant",
  "Qualifiers", "Strongest counterargument" (its rebuttal or concession introduced by "Response"), "Experiments",
  "Edges (proposed)".
- **FR-002**: The warrant MUST explain in "claim, because ..." form why R1-R4 jointly entail the claim.
- **FR-003**: Every factual statement MUST trace to a link in `lit/C17.json`, a `counterarguments.md` entry or an
  `experiments.md` result; repository experiments MUST NOT be presented as literature.
- **FR-004**: The strongest counterargument MUST be the objection that would defeat the most reasons if true: at
  specification time the register entry (emergence by architecture or scale, circularity under qualifiers); after
  RP-154, the red-team objection that bundles circularity with the missing plan effect (TOMI, Museformer, M6(GPT)3).
- **FR-005**: Bearing experiments MUST be cited with actual results and MUST state that none tests section plans or
  full-song structure.
- **FR-006**: The node MUST be about 250 words or fewer (hard limit 275) and MUST NOT claim measured brief-adherence
  gains, better music or listener preference.
- **FR-007**: The node is written only to `docs/lab/paper/argument-nodes/C17.md`; `argument-map.md` is not edited; no
  git writes; no `.specify/feature.json` edits.
- **FR-008**: The node MUST NOT be written before RP-102..RP-105 are implemented.
- **FR-009**: Statements resting on merged links that await re-review MUST be marked "(pending re-review)" and MUST NOT
  rest on such a link alone.
- **FR-010**: Edges MUST disclose shared sources with C02 and C03.

### Key Entities

- **Claim node**: claim ID, final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from, to, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: 0 untraced factual statements in a self-audit of the node (kept in the feature's trace table).
- **SC-003**: Word count of the six fields (labels included; heading, Open items and Check excluded) about 250 or fewer
  (hard limit 275).
- **SC-004**: 0 statements claiming measured brief-adherence gains, quality or listener preference.
- **SC-005**: Every edge names relation and justification.

## Assumptions

- The adversarial check and manuscript alignment are done by the lead after merging, not here.
- Definitions of `specs/rp-002-argument-nodes` apply unchanged.
- PDF cache is `docs/pdf/` (standing lead decision; the node cites no new PDFs).
- Implementation waits for the lead's "proceed" and for RP-102..RP-105.
