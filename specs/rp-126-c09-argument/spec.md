# Feature Specification: Argument node C09, versioned persistence for recoverability and provenance (RP-126)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-126, kind argument, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-126 Argument C09. Write the C09 argument node to
docs/lab/paper/argument-nodes/C09.md (new file; the lead merges it into argument-map.md). Six fields: final wording,
warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments X1-X7, edges. About
250 words. Depends on RP-070..RP-073. Reuse the definitions of specs/rp-002-argument-nodes. Claim: Versioned workspace
persistence can improve computational recoverability and provenance."

## Context

- Original claim: "Versioned workspace persistence can improve computational recoverability and provenance."
- Revised claim (lit/C09.json, after 560379dd): transactional, versioned persistence can improve crash recoverability
  and reconstruction of prior states, provided the storage engine and file system honour durability and ordering
  assumptions; versioned stores (Git, Mercurial) and databases (SQLite) failed under injected faults, so
  recoverability must be verified by fault injection; archives need descriptive metadata; versioning records change
  provenance but does not guarantee long-term reproducibility; R1 and R4 rest on analogy, R2 and R3 have qualitative
  music-domain support (MOODS 2002, SHARP 2024, IteraSong 2026) without measured reconstruction fidelity.
- Reasons: R1 logged transactions with crash recovery (narrowed, 0 direct); R2 revision history supports
  reconstruction (3 direct, qualitative); R3 branches isolate alternatives (2 direct, qualitative); R4 self-contained
  archives enable transfer (narrowed, 0 direct; scout candidates under review in RP-073).
- Strongest counterargument (counterarguments.md, C09): recoverability may come from the database engine rather than
  from versioning; versioned stores themselves have crash vulnerabilities (Pillai et al. 2014); versioning records
  provenance only of changes made through the workspace, not of external influences (model versions, prompts).
- Pillar P4 (safe, recorded state) with C07, C08, C20. Map dependency: C06 → C09 (revision is bounded because state is
  versioned). The Gray / Haerder-Reuter / Pillai trio supports both C07 and C09 (not independent across claims).
- Experiments: none of X1-X7 tests crash recovery, history reconstruction, branching or archive transfer. X4 scope
  states crash recovery and concurrent writers were not tested; X4 shows stale-revision edits refused with state
  unchanged (80/80), which is revision checking (C07), not recovery. X1 determinism (72/72, 60/60) bears on
  reproducing a state from a recorded plan and seed (C20), not on stored history.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: How long is the final wording, given the revised claim runs to a paragraph? → A: One or two sentences:
  transactional, versioned persistence can improve recovery to the last committed state and reconstruction of earlier
  states, if the storage stack honours its durability and ordering assumptions (to be verified by fault injection); it
  records the provenance of changes made through the workspace only. Study details move to qualifiers.
- Q: What does the node say about the "provenance" half, which no counted link measures directly? → A: Provenance is
  scoped to change history (R2: a recorded history reconstructs any version) and limited to changes made through the
  workspace (counterarguments.md); the partial provenance survey is not cited as support.
- Q: Which experiments does the node cite? → A: It states that no X experiment tests crash recovery, reconstruction,
  branching or archive transfer (X4 scope excludes crash recovery). It cites X4 (stale-revision edits refused with state
  unchanged, 80/80) as a neighbouring property (refusal keeps the committed revision intact, a C07 result) and X1
  (byte-identical regeneration, 72/72 and 60/60) as bearing on reproducing a state from a recorded plan and seed (C20),
  both labelled as not recovery evidence.
- Q: Which edges does the node propose? → A: Supports C06 (a damaging revision round can be rolled back, map P3 → P4);
  depends on C07 (atomic, revision-checked commits produce the versions C09 stores; the Gray / Haerder-Reuter / Pillai
  sources are shared, so not independent corroboration); supports C20 (recorded, reconstructable state for a research
  instrument); supports C19 (change history is part of the provenance record; argument-map.md has no C09 → C19 edge yet, so this
  one is new and kept as proposed per lead decision 2026-12-03). Each marked "proposed, for the lead's
  thesis step".
- Q: How is the word limit counted? → A: All node text including field labels; target about 250, hard limit 275.
- Q (checklist review 2026-12-03): Which counterargument is strongest after the red team? → A: Under the literature
  red-team rule, the RP-146 result (`lit/redteam-C09.json`, `strongest_counterargument`: measured fault-injection and
  re-execution studies find each mechanism failing when its assumptions are not verified, and C09 measures nothing)
  supersedes the `counterarguments.md` C09 entry, because it bears on all four reasons with measured evidence; the
  register entry applies only to the node as first written before RP-146.
- Q (checklist review 2026-12-03): Which text does the final wording follow? → A: The `revised_claim` and reason texts
  in `lit/C09.json` current when the node is written or re-reviewed (after RP-146 and review rounds 3-5: "designed (not
  measured)" recovery, exact restoration of stored score states, isolation until promotion, data-only transfer); the
  Context paragraph and research D1 are the pre-red-team baseline.
- Q (checklist review 2026-12-03): Are the shared C07/C09 sources still Gray, Haerder-Reuter and Pillai? → A: No.
  After the RP-146 reconcile Pillai et al. is contrary in both C07 and C09 (`lit/review-round4-C09.json`,
  node_review); the Edges field discloses Gray and Haerder-Reuter as shared premises (count once) and Pillai as
  contrary in both. FR-011 is read that way.
- Q (checklist review 2026-12-03): Must the warrant end with a separate "Together ..." sentence (contract)? → A: The
  joint entailment may be stated either as a "Together ..." clause or by one "C09, because R1 ...; R2 ...; R3 ...;
  R4 ..." sentence that joins all four reasons; under the 275-word limit the delivered node uses the second form, which
  review rounds 4 and 5 accepted.
- Q (checklist review 2026-12-03): Do later review rounds and thesis steps govern node revisions? → A: Yes. The node
  as first written follows this spec; revisions from review rounds 3-5 (`lit/review-round3-C09.json`..
  `review-round5-C09.json`), the RP-146 red-team response and the lead's thesis step (for example further edges) are
  governed by those files, while FR-001, FR-003, FR-006 (word limit counted by the RP-002 rule: six field lines, bold labels included; heading, bullet markers and
  Check excluded; hard limit 275; dated note 2026-12-03, T034: replaces the whole-file `wc -w` count, by which the
  node is 297 against 274 by the RP-002 rule) and FR-007
  apply to every revision. Engineering tests named in the Experiments field (labelled "not experiments") trace to the
  `engineering_citation_audit` of review rounds 4 and 5. Edge conflicts with other nodes stay for the lead (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete C09 node (Priority: P1)

A reader or reviewer opens the C09 node and sees the final claim wording, why the four reasons jointly entail it, its
limits, the strongest objection with its answer, what the paper's own tests do and do not show, and how C09 connects
to other claims.

**Why this priority**: The node is the deliverable of RP-126.

**Independent Test**: `docs/lab/paper/argument-nodes/C09.md` contains six labelled fields, about 250 words or fewer,
and each factual statement traces to a counted or merged link in `lit/C09.json`, a counterarguments.md entry or an
experiments.md result.

**Acceptance Scenarios**:

1. **Given** RP-070..RP-073 are implemented, **When** the node is written, **Then** it uses their final reason texts
   and argument notes.
2. **Given** no X experiment tests recovery or history, **When** the experiments field is written, **Then** it says so
   and any X result cited (X4, X1) is labelled as bearing on a neighbouring property, not as recovery evidence.
3. **Given** the strongest counterargument, **When** written, **Then** it is conceded in part (recoverability is an
   engineering property to verify by fault injection) and answered where the evidence allows (history and branches
   give reconstruction and isolation that the engine alone does not).
4. **Given** R1 and R4 rest on analogy, **When** qualifiers are written, **Then** they say so.

### User Story 2 - Edges consistent with the combined thesis (Priority: P2)

**Independent Test**: Each edge names its target claim, relation (supports, depends on, qualifies) and a one-line
justification; no circular support; the shared C07/C09 transaction sources are disclosed.

### Edge Cases

- RP-073 merges a music-domain archive link: the R4 qualifier is updated to reflect it, marked pending re-review.
- A merged link is rejected at the lead's re-review: no node statement rests on it alone.
- An edge conflicts with another claim's node (C06, C07, C20): recorded for the lead's thesis step, not resolved here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST have six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The warrant MUST explain in "claim, because ..." form why R1-R4 jointly entail the claim.
- **FR-003**: Every factual statement MUST trace to a link in `lit/C09.json`, a counterarguments.md entry, a
  `lit/redteam-C09.json` finding or an experiments.md result; repository experiments MUST NOT be presented as
  literature.
- **FR-004**: The strongest counterargument MUST be the register entry that would defeat the most reasons if true;
  once RP-146 has run, the red-team `strongest_counterargument` in `lit/redteam-C09.json` replaces it (Clarifications).
- **FR-005**: Bearing experiments MUST be cited with actual results and MUST state that none tests crash recovery,
  reconstruction, branching or archive transfer.
- **FR-006**: The node MUST be about 250 words or fewer and MUST NOT claim guaranteed recoverability or reproducibility.
- **FR-007**: The node is written only to `docs/lab/paper/argument-nodes/C09.md`; `argument-map.md` is not edited; no
  git writes; no `.specify/feature.json` edits.
- **FR-008**: The node MUST NOT be written before RP-070..RP-073 are implemented.
- **FR-009**: Statements resting on merged links that await re-review MUST be marked "(pending re-review)" and MUST NOT
  rest on such a link alone.
- **FR-010**: The provenance half MUST be scoped to change history made through the workspace and MUST NOT rest on the
  non-counted provenance survey.
- **FR-011**: Edges MUST disclose that C07 and C09 share transaction sources (Gray, Haerder-Reuter, Pillai); after
  the RP-146 reconcile, Gray and Haerder-Reuter as shared premises and Pillai as contrary in both (Clarifications).

### Key Entities

- **Claim node**: claim ID, final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from, to, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: 0 untraced factual statements in a self-audit of the node.
- **SC-003**: Word count about 250 or fewer (hard limit 275).
- **SC-004**: 0 statements claiming guaranteed recovery, measured reconstruction fidelity or long-term reproducibility.
- **SC-005**: Every edge names relation and justification.

## Assumptions

- The adversarial check and manuscript alignment are done by the lead after merging, not here.
- Definitions of `specs/rp-002-argument-nodes` apply unchanged.
- Implementation waits for the lead's "proceed" and for RP-070..RP-073.
