# Feature Specification: Argument node C15 (harmonic context and motifs as melody-structure controls)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-132, child of `specs/rp-002-argument-nodes`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-132 (`docs/lab/paper/ledger.json`), "Argument C15", priority P1. Claim C15:
"Explicit harmonic context and motifs can improve defined melody-structure measures." Depends on the evidence tasks
RP-094..RP-097 (C15-R1..R4).

## Context

C15 sits in pillar P2 "Musical control surfaces" (`argument-map.md`) with C16 and C18. The map's provisional edge is
P1 → P2: the plan is where the control surfaces live (C01 enables C15). Nodes already written: C01 ("supports
C15-C18, confirmed") and C03 ("supports C15, C16, C18").

The worker's revised claim (`lit/C15.json`) narrows C15: explicit harmonic context and motif/theme plans make defined
melody-structure measures (chord-tone and consonance ratios, theme recurrence, repetition structure) controllable and
checkable; explicit per-part ranges make registral separation and part crossing checkable design constraints; the
literature does not show that higher values mean better music, nor that range bounds reduce collisions in generated
music; listening results in cited works concern their own systems.

Counted evidence (`claim-evidence-matrix.csv`): R1 3 counted / 2 direct (Yeh, Choi direct; Dai indirect); R2 3/3
(Theme Transformer, MeloForm, SIARCT-CFP); R3 3/3 (Dai, Jazz Transformer, MeloForm); R4 3/1 (Fischer direct;
DeepBach, McAdams indirect). The `counterarguments.md` C15 entry names circularity: the measures rise because the
plan hard-codes them, and good melodies depart from chords and literal repetition, so gains show control, not merit.

Experiments (`experiments.md`): X6 (RQ13) shows `harmony.chord_tone_ratio`, `melody.motif_recurrence` and
`melody.phrase_development` drop under a within-track pitch shuffle and stay invariant to tempo, velocity and
transposition (construct checks only, not quality). X7 (RQ14) reports chord-tone ratio among five objectives, with
near-zero pairwise correlation. X1-X5 test other claims.

The node is written to its own file, `docs/lab/paper/argument-nodes/C15.md`; the lead merges nodes into
`argument-map.md`.

## Clarifications

### Session 2026-12-03

- Q: (Lead decision) May the node cite links merged in RP-094..RP-097 that await re-review? → A: No; closure and
  support count only reviewed (matrix-counted) links. Merged links may be named once as "pending re-review", never
  as support.
- Q: How are the "about 250 words" counted? → A: Words in the six field bodies, citation keys included, headings
  excluded; hard limit 275 (10% tolerance), as for the C01 node.
- Q: The ledger claim says "improve"; what may the final wording say? → A: No more than the revised claim in
  `lit/C15.json`: explicit harmonic context and motif/theme plans make defined melody-structure measures
  controllable and checkable, and per-part ranges make registral separation and crossing checkable; "improve" is
  kept only in the sense "move a defined measure toward a stated target", never "better music".
- Q: Which experiments bear on C15? → A: X6 bears (for measurability): chord-tone ratio, motif recurrence and phrase
  development fell under a pitch shuffle in 24/24, 24/24 and 19/24 pieces and were invariant to tempo, velocity and
  transposition; construct checks only. X7 is named as touching (chord-tone ratio is one of five objectives with
  near-zero correlation to the others) but not bearing on improvement. X1-X5 are named as not bearing, each with
  the claim it tests (X1 C01/C03/C20, X2 C01/C17, X3 C03/C16, X4 C07, X5 C08). No experiment tests whether an
  explicit chord or motif plan moves these measures.
- Q: Which edges are expected? → A: Depends on C01 and C03 (both nodes already list "supports C15"; P1 → P2
  confirmed); qualified by C13 (the measures are diagnostics, not quality); candidate edges to C17 (section-level
  repetition, R3) and C14 (chord-tone ratio as one Pareto objective) are confirmed or dropped at implement against
  those claims' current text in `lit/C##.json`.
- Q: Which counterargument is "strongest"? → A: The `counterarguments.md` C15 entry (circularity: the measures rise
  because the plan hard-codes them; good melodies depart from chords and literal repetition), because it bears on
  R1-R3; the R4 absence (no collision evidence) is stated as a qualifier.
- Q: (Closing checklist pass) Is the word limit 250 or 275? → A: 250 words is the target; the six field bodies MUST
  NOT exceed 275 words (10% tolerance). A node between 251 and 275 passes; above 275 fails.
- Q: (Closing checklist pass) Which counterargument applies after the red team? → A: Under the owner's red-team rule
  (literature-red-teams), the blind red team RP-152 (`lit/redteam-C15.json`) replaces the register entry when its
  objection bears on more reasons; its "not monotone in merit" objection bears on R1-R3 like circularity and adds
  verified evidence, so later rounds made it the node's counterargument. FR-006 is read as "the strongest objection
  from the register or the red team". Statements added by later rounds are traced in those rounds' review files
  and must also be added to `trace.md`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C15 holds and how far (Priority: P1)

A reviewer opens the C15 node and finds the claim as finally worded, why the four reasons together entail it, its
limits, the strongest objection with its answer or concession, the paper's own experiments with their actual results,
and the edges to other claims.

**Why this priority**: The node is the deliverable of RP-132 and the input for the manuscript's C15 sentences.

**Independent Test**: The node has all six fields, about 250 words or fewer, and every factual statement traces to a
counted link, the C15 entry in `counterarguments.md` or an X1-X7 result.

**Acceptance Scenarios**:

1. **Given** RP-094..RP-097 are implemented, **When** the node is written, **Then** the final wording says no more
   than the revised claim ("controllable and checkable", not "better melodies").
2. **Given** X6 is a construct check, **When** experiments are cited, **Then** the node states the shuffle and
   invariance results as evidence that the measures respond to pitch structure, not as quality or improvement.

### User Story 2 - The counterargument is answered or conceded (Priority: P1)

**Independent Test**: The node names the circularity objection, concedes that the measures show control rather than
merit, and answers it by scope: the claim is that the measures are defined and controllable with human-referenced
target ranges, not that maxima are better.

### User Story 3 - Edges are explicit and non-circular (Priority: P2)

**Independent Test**: Each edge names the other claim, the relation (supports, depends on, qualifies) and a one-line
justification; edges agree with the already written C01 and C03 nodes or say why not.

### Edge Cases

- Merged links are still unreviewed: cite only counted links; merged items named as pending, or omitted.
- The evidence tasks change C15's revised wording later: the node is reopened.
- An experiment bears only on the metrics (X6), not on the claim's "improve" verb: stated as such.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST contain six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The six field bodies SHOULD total 250 words or fewer and MUST NOT exceed 275 (headings excluded).
- **FR-003**: The warrant MUST explain why the four reasons jointly entail the claim in "claim, because ..." form.
- **FR-004**: Every factual statement MUST trace to a counted matrix link, the C15 counterargument entry or an
  experiment result; repository experiments MUST NOT be presented as literature.
- **FR-005**: Bearing experiments MUST be cited with their actual result and MUST NOT be read as quality or
  listening evidence; experiments that do not bear MUST be named as such.
- **FR-006**: The strongest counterargument MUST be the register or red-team (RP-152) objection that would defeat
  the most reasons.
- **FR-007**: Edges MUST be listed with relation and justification and confirm, revise or drop the provisional P1 →
  P2 edge in `argument-map.md`.
- **FR-008**: The node MUST be written only to `docs/lab/paper/argument-nodes/C15.md`; `argument-map.md`,
  `.specify/feature.json` and git state MUST NOT be touched.
- **FR-009**: The node MUST NOT claim better music.
- **FR-010**: The node MUST NOT be written before the lead's "proceed" and before RP-094..RP-097 are implemented.
- **FR-011**: The bearing-experiments field MUST cite X6 with its results as a construct check, name X7 as touching
  but not bearing on improvement, name X1-X5 as not bearing with the claim each tests, and state that no
  experiment tests whether an explicit plan moves the measures.
- **FR-012**: The node MUST cite only matrix-counted links as support; merged links awaiting re-review may be named
  only as pending.

### Key Entities

- **Claim node C15**: final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from C15, to claim, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: The six field bodies total 275 words or fewer (target 250).
- **SC-003**: 0 untraced factual statements in a line-by-line trace check.
- **SC-004**: 100% of the provisional C15 edges in `argument-map.md` are confirmed, revised or dropped with a reason.

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply (node form, strongest-counterargument rule, adversarial check
  by a separate reviewer).
- The adversarial check and manuscript alignment (ledger acceptance) are done by the lead after the node is
  delivered; this feature delivers the node file.
