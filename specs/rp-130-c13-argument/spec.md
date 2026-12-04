# Feature Specification: Argument node C13 (symbolic metrics are diagnostics)

**Feature Branch**: none (research ledger task RP-130; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-130 "Argument C13" (kind argument, priority P1) from `docs/lab/paper/ledger.json`,
under the umbrella work package `specs/rp-002-argument-nodes` (RP-WP2). Claim C13: "Symbolic metrics are diagnostics
rather than universal musical-quality measures." Depends on the C13 evidence features RP-086..RP-089
(`specs/rp-086-c13-r1-evidence` .. `specs/rp-089-c13-r4-evidence`).

## Context

- The revised claim in `lit/C13.json` already concedes that some symbolic metric sets agree directionally with
  listening tests in narrow settings (Jazz Transformer; Sequence Tutor; partial agreement in Yang and Lerch), so
  "diagnostic" means construct-specific, reference-relative and exploitable under strong pressure, not unrelated to
  quality.
- Reasons: R1 metrics capture selected constructs (supported); R2 metric distributions differ across genres and
  corpora, so values need a matched reference (narrowed; encoding gap conceded); R3 strong optimisation against a proxy
  can raise it while lowering the target, not inevitable for finite-pool selection (narrowed); R4 uncertainty and
  missingness change interpretation (supported; missingness evidence non-music).
- Counted links (`claim-evidence-matrix.csv`): 12 (3 per reason); direct: R1 2, R2 2, R3 1, R4 1.
- Pillar P5 "Bounded operation and honest evaluation" (C10-C14, C19) in `argument-map.md`; provisional dependencies:
  "P3 needs P5: diagnoses rest on metrics that are diagnostics, not quality (C05, C06 → C13)"; "C13 and C19 set what
  may not be concluded"; selection keeps trade-offs (C14).
- Experiments: X6 tests metric construct behaviour under perturbations (5 of 5 testable pitch metrics passed, 2
  misassigned, 1 not measurable; velocity invariance partly failed; "no metric here is a quality measure"); X7 found a
  composite score no better than a random ranking at keeping non-dominated candidates. X1-X5 bear on other claims.
- Counterargument register (`counterarguments.md` § C13): metric bundles agree directionally with listening tests;
  diagnostics still need perceptual validation that MidiGenesis has not done; finite-pool selection is less exposed to
  proxy hacking.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-002-argument-nodes` (not re-asked): a node is a fixed six-field block of about
250 words or fewer; the strongest counterargument is the register entry that would defeat the most reasons if true
(ties go to the one with music evidence); the adversarial check and the manuscript update are done by the lead.

Standing lead decisions (recorded, not re-asked):

- The node goes to `docs/lab/paper/argument-nodes/C13.md`; `argument-map.md` is not edited (the lead merges nodes).
- The trace table is kept at `specs/rp-130-c13-argument/trace.md` (inside the feature directory, not scratch).
- Directness follows the round-2 review labels; for C13 "direct" = mechanism tested on symbolic music or LLM music
  generation; the node states the music-domain gaps separately.
- Only reviewed (counted) links support node statements; links merged by RP-086..RP-089 end "awaiting re-review".
- The reviewer checklist (`checklists/argument.md`) stays open for the independent reviewer.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is the node's "final wording" the long revised claim in `lit/C13.json` or a short form? → A: A one- or
  two-sentence form distilled from the revised claim (construct-specific, reference-relative, exploitable under strong
  pressure; not unrelated to quality); `lit/C13.json` is not edited by this feature.
- Q: May the node cite scout links merged in RP-086..RP-089 that still await re-review? → A: Only as "pending
  re-review" and only where it changes a concession (e.g. NotaGen for R3, Wu et al. 2026 as a second music-direct R3
  link); no warrant statement rests on them.
- Q: Which counterargument is strongest? → A: Metric bundles that agree directionally with listening tests (Jazz
  Transformer, Sequence Tutor, partial Yang and Lerch), because if metrics were valid quality measures it would defeat
  R1 and weaken R3 and R4; it has music evidence. It is conceded in part ("diagnostic" does not mean "unrelated to
  quality") and answered by R2 (agreement holds only against matched references in narrow styles) and by the lack of
  perceptual validation of MidiGenesis metrics.
- Q: Which experiments does the node cite? → A: X6 (construct checks: pitch metrics behave as constructs predict, but
  2 preregistered expectations were misassigned, velocity invariance partly failed and 71 of 110 metrics were not
  reported through the CLI, which bears on R1 and R4) and X7 (composite no better than random at keeping
  non-dominated candidates, which bears on reading a single score as quality); X1-X5 are stated as not bearing on C13.
  Own experiments are consistency checks, not literature support.
- Q: Which edges does the node propose? → A: C13 qualifies C05 and C06 (diagnoses and critique rest on metrics that are
  diagnostics), C13 supports C14 (a single composite is not a quality measure, so trade-offs are kept), and C13 with C19
  sets what may not be concluded (P5); each edge is checked against the other claim's text at implementation and
  dropped with a reason in `trace.md` if it does not hold.
- Q (checklist review 2026-12-03): How is "about 250 words" counted? → A: the RP-002 rule: words of the six field
  lines, bold labels included; heading, bullet markers and Check excluded; hard limit 275 (the lead's limit, recorded
  in `trace.md`). Dated note 2026-12-03 (convergence T040): replaces "`wc -w` on the node file without its heading line
  and its `Check:` line", which also counted bullet markers and the Open items (281); by the RP-002 rule the node is 275.
- Q (checklist review 2026-12-03): When does each edge relation apply? → A: `qualifies` = C13 limits what the other
  claim may conclude from metrics (its diagnoses, critique or checks rest on metrics); `supports` = C13 is a reason for
  the other claim (C14: a single composite is not a quality measure, so trade-offs are kept); `jointly with` = both
  claims together set a pillar's limit (C19 in P5). Each edge row in `trace.md` records the other claim's file and
  field it was checked against and whether it was kept or dropped.
- Q (checklist review 2026-12-03): What is a "statement" for SC-002? → A: Each sentence, or each semicolon-separated
  clause, of the six fields; each has one row in `trace.md` naming its source type and id.
- Q (checklist review 2026-12-03): Against which field is SC-004 checked? → A: The other claim's `revised_claim` in
  `lit/CNN.json` and, where it exists, the Edges field of `argument-nodes/CNN.md`; an edge contradicting either is
  dropped with a reason in `trace.md`.
- Q (checklist review 2026-12-03): What if an evidence feature changes a reason's wording or count before the node is
  written? → A: The node follows `lit/C13.json` and `claim-evidence-matrix.csv` as re-read at writing time, and
  `trace.md` records the change against research.md (as delivered: "Change against research.md D3").
- Q (checklist review 2026-12-03): Do later review rounds change these rules? → A: The rules above govern the node as
  first written. Review rounds 3-5 (`lit/review-round3-C13.json`..`review-round5-C13.json`), the adversarial review
  and the RP-150 red team later revised it under their review files: merged links that the re-review counted now
  support warrant statements (FR-004 counts them once `counted = True`), the strongest counterargument is the red
  team's (system-level ranking agreement, Lehmkuhl et al. 2025, Grotschla et al. 2025, MuQ-Eval) under the literature
  red-team rule, and the edges were widened to the claims whose nodes depend on C13; the `Check:` line and `trace.md`
  record each revision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The claim has a complete argument node (Priority: P1)

A reader or reviewer of the paper opens the C13 node and sees why symbolic metrics should be read as diagnostics, how
far that holds, the strongest objection and how it is answered, which of the paper's own experiments bear on it, and
how C13 connects to the other claims.

**Why this priority**: The node is the deliverable of ledger task RP-130, and C13 bounds what every other metric-based
statement in the paper may conclude.

**Independent Test**: `docs/lab/paper/argument-nodes/C13.md` contains all six fields within about 250 words; every
statement traces to a counted link, a counterargument entry or an experiment result.

**Acceptance Scenarios**:

1. **Given** the C13 evidence features are implemented, **When** the node is written, **Then** it states the final
   wording, a warrant joining R1-R4, qualifiers, the strongest counterargument with rebuttal or concession, the bearing
   X results and the edges.
2. **Given** a reason is narrowed or rests on non-music evidence (R2 encoding gap, R3 one music-direct link, R4
   missingness), **When** the node is written, **Then** the qualifiers state it; nothing is overstated.
3. **Given** an experiment result bears on the claim (X6 partial failures, X7 composite equal to random), **When** the
   node is written, **Then** it is stated as consistent with, or limiting, the claim, and not used as literature
   support.

### User Story 2 - Edges are justified (Priority: P2)

The lead can merge the node into the combined thesis: each proposed edge names the other claim and the reason it
holds, so the provisional P5 dependencies can be confirmed, revised or dropped.

**Independent Test**: Each edge names a claim ID and a one-clause reason that matches that claim's current text.

### Edge Cases

- Evidence features still await re-review when the node is written: the node cites only links with
  `counted = True` in `claim-evidence-matrix.csv`; a merged, unreviewed link is named only as "pending re-review"
  where it changes a concession.
- X6's earlier note "supports C13-R2" was withdrawn: our own data are not literature support; the node uses X6 only as
  a construct check of MidiGenesis metrics.
- An edge in `argument-map.md` does not hold against the other claim's text: it is dropped with a reason in the
  feature's trace table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C13.md` (created) as a six-field block of
  about 250 words or fewer: final wording, warrant, qualifiers, strongest counterargument with rebuttal or concession,
  bearing experiments (X1-X7), edges.
- **FR-002**: The final wording MUST be distilled from the revised claim in `lit/C13.json` without new content.
- **FR-003**: The warrant MUST say why R1-R4 jointly entail the claim and pass the "why?" and "because" tests.
- **FR-004**: Every cited source MUST be a counted link in `claim-evidence-matrix.csv`, a `counterarguments.md` entry,
  an `experiments.md` result or (after RP-150) a `lit/redteam-C13.json` finding; a merged link not yet counted may be
  named only as "pending re-review" where it changes a concession, never as warrant support.
- **FR-005**: The strongest counterargument MUST be chosen by the umbrella rule (defeats most reasons if true; ties to
  the one with music evidence) and answered or conceded.
- **FR-006**: The node MUST state which X results bear on C13 and which do not, with no claim of better music.
- **FR-007**: A trace table mapping each node statement to its source MUST be kept inside the feature directory.
- **FR-008**: The feature MUST NOT edit `argument-map.md`, `lit/C13.json`, the manuscript or any file outside
  `docs/lab/paper/argument-nodes/C13.md` and this feature directory; no git writes.

### Key Entities

- **Argument node C13**: six fields; at most about 250 words.
- **Trace row**: node statement, source (counted link, counterargument entry, experiment), locator.
- **Edge**: other claim ID, direction (supports, depends on, qualifies), one-clause reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The node has 6 of 6 fields and at most about 250 words.
- **SC-002**: 100% of node statements trace to a counted link, a counterargument entry or an experiment result.
- **SC-003**: The strongest counterargument is answered or conceded in the node, not omitted.
- **SC-004**: Each edge names a claim and a reason; 0 edges contradict the other claim's current text.
- **SC-005**: 0 writes outside the node file and this feature directory.

## Assumptions

- The lead's "proceed" gates implementation, after RP-086..RP-089 are implemented.
- The adversarial check and manuscript update are done by the lead, not this feature.
- Direct = mechanism tested on symbolic music or LLM music generation (C13 is not in the LLM-application group).
