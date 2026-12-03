# Feature Specification: Argument node C06, bounded critique and revision (RP-123)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-123, kind argument, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-123 Argument C06. Write the C06 argument node to
docs/lab/paper/argument-nodes/C06.md (new file; the lead merges it into argument-map.md). Six fields: final wording,
warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments X1-X7, edges. About
250 words. Depends on RP-058..RP-061. Reuse the definitions of specs/rp-002-argument-nodes."

## Context

- Original claim: "Bounded critique and revision can improve specified constraints without necessarily improving
  aesthetics."
- Revised claim (lit/C06.json): bounded revision driven by specific, preferably external feedback can raise checkable
  constraint satisfaction with diminishing returns over a few rounds; intrinsic self-critique without external checks
  can degrade correct content; much of the benefit may come from a sound verifier plus resampling; the aesthetics half
  is untested.
- Reasons: R1 specific feedback reveals repairable omissions; R2 confined changes damage less than unrestricted
  revision; R3 most benefit in 1-3 rounds; R4 checks independent of the reviser catch regressions.
- Strongest counterargument (counterarguments.md, C06): gains credited to critique may come from extra samples or from
  information moved into feedback (Huang et al.; Kamoi et al.), resampling matches repair at matched budget (Olausson
  et al.), and with a sound verifier critique content barely matters (Stechly et al.).
- Pillar P3 (grounded collaboration) with C04, C05. Provisional edges: C06 → C09 (revision is bounded because state is
  versioned), C06 → C13 (diagnoses rest on metrics that are diagnostics, not quality).
- Experiments X1-X7 include no language model; none tests a critique-revision loop. The revision arm is listed as
  blocked in experiments.md §1.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: How long is the final wording, given the revised claim runs to a paragraph? → A: One sentence: bounded revision
  driven by specific, preferably independent feedback can raise satisfaction of checkable constraints, with most gain
  in the first few rounds; its effect on aesthetic quality is untested. The verifier-plus-resampling caveat moves to
  qualifiers and the counterargument field.
- Q: Which experiments does the node cite? → A: It states that no X experiment tests a critique-revision loop (the
  LLM arms are blocked, experiments.md §1) and cites only substrate properties the reasons rely on: X4 (stale, locked
  and invalid edits refused with state unchanged, 80/80 per class) for confining and refusing changes (R2, R4), and X6
  (metric behaviour under predeclared perturbations) for whether the checks detect what they target (R4, via C13). Both
  are labelled substrate evidence, not revision evidence.
- Q: Which edges does the node propose? → A: Depends on C05 (executable tools supply the specific feedback of R1),
  depends on C09 (versioned state lets a bad round be rolled back, map P3 → P4), qualified by C13 (the checks are
  diagnostics, not quality). Each is marked for confirmation in the lead's thesis step.
- Q: How are statements resting on links still awaiting re-review handled? → A: They are marked "(pending re-review)";
  no statement rests on such a link alone.
- Q: How is the word limit counted? → A: All node text including field labels; target about 250, hard limit 275.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what was delivered and with the later review rounds (`lit/review-round3-C06.json` ..
`lit/review-round6-C06.json`) and the RP-143 red team; they do not change the delivered node.

- Q (checklist review 2026-12-03): Which final wording governs? → A: A one-sentence shortening of the current
  `revised_claim` in `lit/C06.json` and of the four reason `revised_text` values after RP-058..RP-061 and their
  red-team reconciliation (sound deterministic check the reviser cannot edit; gains often within a few rounds depending
  on constraint family; model dependence; resampling as a competitive baseline; musical quality untested). The first
  Clarification's sentence is the planning baseline. Review round 5 checked the node's claim as a faithful shortening.
- Q (checklist review 2026-12-03): Which counterargument does the node use? → A: The RP-143 red-team
  `strongest_counterargument` in `lit/redteam-C06.json` (the gain belongs to checker and reviser; imperfect checks accept
  wrong outputs; resampling matches repair), because if true it undercuts all four reasons, more than the
  `counterarguments.md` C06 entry (intrinsic self-critique is unreliable), so FR-004's rule selects it. It is the same
  "defeats the most" rule RP-061 applies per reason; RP-061's Kamoi et al. was the strongest for R4 alone before the
  red team. The response concedes it largely and answers it where a sound check exists (Ding 2026; Stechly et al.).
- Q (checklist review 2026-12-03): Which experiments and other facts may the node cite? → A: X results from
  `experiments.md` (no X run tests revision; X4 refused 80/80 stale and locked edits, cited as a substrate property,
  never as revision or quality evidence) and code facts about the shipped reviser checked in a review's
  `code_alignment` (review rounds 5-6: the reviser reseeds a window against a self-median check, studios run one pass,
  the multi-round loop is test-only). X6 is not cited in the delivered node; "substrate evidence" means a
  property of the workspace the reasons rely on, "revision evidence" a measured effect of revising, and only the former
  is claimed.
- Q (checklist review 2026-12-03): Which edges and relations are allowed? → A: supports, depends on and qualifies, with
  "supported by" and "qualified by" as their inverse readings. The delivered edges are: depends on C05 and C09;
  supported by C07 (locks); qualified by C10 (consent), C12 (bounds), C13 (check validity) and C14 (candidate
  selection). They replace the three planned edges and match the reconciled edge table of `argument-map.md` (each
  reciprocated by the other node). No edge pair may form circular support (FR-010).
- Q (checklist review 2026-12-03): How are words counted? → A: As the review files count them (`word_count_six_fields`
  in `lit/review-round5-C06.json` and `lit/review-round6-C06.json`): the text of the six fields, excluding the `###`
  heading and the bold field labels (274 in round 6; a plain label-stripped `wc -w` gives 269). Target about 250, hard
  limit 275. This supersedes "all node text including field labels" above and quickstart step 3 (whole file).
- Q (checklist review 2026-12-03): How is "0 untraced statements" checked? → A: Each sentence of the warrant,
  qualifiers, counterargument, experiments and edges names a link or contrary entry of `lit/C06.json`, the red team
  (`redteam-C06.json`), a `counterarguments.md` entry, an X ID of `experiments.md` or a code fact checked in a review's
  `code_alignment`; the reviewer reads the node against those files (quickstart step 4) and records the result in the
  review file's `node_review` (`follows_from_counted_links`).
- Q (checklist review 2026-12-03): How is "no claim of better music" checked? → A: Quickstart step 5's grep finds no
  hit, and no sentence states or implies that revised output sounds better or has better musical or aesthetic quality;
  stating that musical quality is untested, or citing contrary quality evidence (Pan et al.), is allowed.
- Q (checklist review 2026-12-03): What happened to "(pending re-review)" marks and to reason changes after drafting?
  → A: Marks apply only while a link awaits re-review; review round 4 removed the marks for links that were counted
  (Ding 2026) and dropped a statement whose link did not count yet, and round 5 counted ImpossibleBench. Each change of
  a reason's wording in review rounds 3-6 reopened the node, as the Edge Cases require.
## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete C06 node (Priority: P1)

A reader or reviewer opens the C06 node and sees the final claim wording, why the four reasons jointly entail it, its
limits, the strongest objection with its answer, what the paper's own tests do and do not show, and how C06 connects to
other claims.

**Why this priority**: The node is the deliverable of RP-123.

**Independent Test**: `docs/lab/paper/argument-nodes/C06.md` contains six labelled fields, about 250 words or fewer,
and each factual statement traces to a counted or merged link in `lit/C06.json`, a counterarguments.md entry or an
experiments.md result.

**Acceptance Scenarios**:

1. **Given** RP-058..RP-061 are implemented, **When** the node is written, **Then** it uses their final reason texts and
   argument notes.
2. **Given** no X experiment tests revision, **When** the bearing-experiments field is written, **Then** it says so and
   names the blocked arm, and any X result cited is stated as a substrate property, not as revision evidence.
3. **Given** the aesthetics half has no evidence, **When** the final wording is written, **Then** it is stated as
   untested, not as supported.
4. **Given** the strongest counterargument, **When** written, **Then** it is conceded in part (verifier plus resampling
   may carry most of the gain) and answered where the evidence allows.

### User Story 2 - Edges consistent with the combined thesis (Priority: P2)

**Independent Test**: Each edge names its target claim, relation (supports, depends on, qualifies) and a one-line
justification; no circular support.

### Edge Cases

- RP-058..RP-061 change a reason's wording after the node is drafted: the node is reopened.
- A merged link is rejected at the lead's re-review: the node must not depend on it alone; statements resting on
  unreviewed links are marked provisional.
- Edge to C09 or C13 conflicts with those claims' nodes: recorded for the lead's thesis step, not resolved here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST have six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The warrant MUST explain in "claim, because ..." form why R1-R4 jointly entail the claim.
- **FR-003**: Every factual statement MUST trace to a link or contrary entry in `lit/C06.json`, a `lit/redteam-C06.json`
  finding, a counterarguments.md entry, an experiments.md result or a code fact checked in a review's `code_alignment`;
  repository experiments MUST NOT be presented as literature.
- **FR-004**: The strongest counterargument MUST be the register entry that would defeat the most reasons if true.
- **FR-005**: Bearing experiments MUST be cited with actual results, including that none tests revision, and MUST NOT
  be read as quality or listening evidence.
- **FR-006**: The node MUST be about 250 words or fewer and MUST NOT claim better music or improved aesthetics.
- **FR-007**: The node is written only to `docs/lab/paper/argument-nodes/C06.md`; `argument-map.md` is not edited; no
  git writes; no `.specify/feature.json` edits.
- **FR-009**: Statements resting on merged links that await the lead's re-review MUST be marked "(pending
  re-review)" and MUST NOT rest on such a link alone.
- **FR-008**: The node MUST NOT be written before RP-058..RP-061 are implemented (Phase B order).
- **FR-010**: No pair of edges may form circular support (C06 supporting a claim that supports C06); inverse readings
  ("supported by", "qualified by") restate the other node's edge and are not new support.

### Key Entities

- **Claim node**: claim ID, final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from, to, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: 0 untraced factual statements in a self-audit of the node.
- **SC-003**: Word count of the six field lines by the RP-002 rule (bold labels included; heading, bullet markers and
  Check line excluded) at most about 250 (hard limit 275). Updated 2026-12-03 (RP-123 T041): was "heading and bold
  labels excluded, as the review files count"; quickstart.md step 3 and the lead's node_words.py use the RP-002 rule.
- **SC-004**: 0 statements claiming improved aesthetics or music quality.
- **SC-005**: Every edge names relation and justification.

## Assumptions

- The adversarial check and manuscript alignment (RP-002 FR-007, FR-008) are done by the lead after merging, not here.
- Definitions of `specs/rp-002-argument-nodes` apply unchanged.
- Implementation waits for the lead's "proceed" and for RP-058..RP-061.
