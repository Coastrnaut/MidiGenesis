# Feature Specification: Argument node C20 (reproducible research instrument, deterministic offline path)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-137, P1, kind argument)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-137 Argument C20. After the C20 evidence features RP-114..RP-117, write the C20
argument node to docs/lab/paper/argument-nodes/C20.md (new file; argument-map.md not edited): final wording, warrant,
qualifiers, strongest counterargument with rebuttal or concession, experiments X1-X7 bearing on the claim, edges.
Six-field block about 250 words or fewer. Blocked by RP-157 red team: every red-team finding (lit/redteam-C20.json)
must be answered before the node closes. Parent spec specs/rp-002-argument-nodes."

## Context

Parent work package: `specs/rp-002-argument-nodes` (RP-WP2).

- Claim C20 (base wording): "An openly documented hybrid platform can serve as a reproducible computational research
  instrument."
- Revised claim in `lit/C20.json`: pinned artifacts, stable interfaces and traceable evidence can make results of the
  deterministic offline path (seeded procedural generation, MGL compilation, export, metrics) more repeatable and
  auditable; LLM-dependent outputs are excluded (hosted versions cannot be pinned; outputs vary at "deterministic"
  settings), and repeatability of one configuration does not establish robustness.
- Pillar P4 "Safe, recorded state" with C07, C08, C09; the map's dependency "P1 + P4 → reproducibility" (C01-R3 and X1
  plus pinned artifacts). Existing nodes already point at C20: C01 (supports C20), C03 (depends on C20), C07 and C08
  (pillar P4), C09 (supports C20 auditability, not repeatability), C11 (C20 qualifies C11).

Reasons (evidence features), counted links on 2026-12-03 (`claim-evidence-matrix.csv`):

- R1 (RP-114) unpinned dependencies are a measured re-execution failure source: 3 counted, 3 direct (Trisovic et al.,
  Pimentel et al., Samuel and Mietchen; research code, not music).
- R2 (RP-115) a fixed shared interface isolates a swapped component: 2 counted, 2 direct (mir_eval, Musgrave et al.);
  MusPy and MARBLE partial.
- R3 (RP-116) negative findings delimit hypotheses: 3 counted, 3 direct (Ferrari Dacrema et al., Melis et al., Musgrave
  et al.); no music link.
- R4 (RP-117) code, documented settings and trails let outsiders inspect results: 3 counted, 1 direct (Pineau et al.;
  plus Raji et al., Raff); no music link.

Experiments (`docs/lab/paper/experiments.md`): X1 is preregistered as supporting C20-R1 system-specifically (72/72 and
60/60 byte-identical regenerations for a fixed build, input and seed on one machine; no environment perturbation).
Other results bear indirectly: X7 is a negative result the paper reports (composite top 3 keeps non-dominated
candidates at the rate of a random ranking), an instance of R3; X5's loss explanation was corrected after full warning
messages were re-captured with the pinned binary, an instance of R4; and the paper's own trail has gaps (deviations.md
items 8 and 9: X4 harness committed after the run; X6/X7 values from unlogged re-runs), which count against R4 for this
paper.

Counterargument register (`counterarguments.md` C20): openness is necessary but not sufficient; LLM outputs cannot be
pinned and vary at temperature 0 (Atil et al., preprint); repeatability is not robustness (Bouthillier et al.);
artifacts do not ensure that they build (Pimentel et al.). Contrary entries: Bouthillier, Atil (R1), mir_eval Sec 5
(R2), Pineau Sec 2.4 and Raff Sec 3.2 (R4).

Red team: RP-157 (pending) will attack C20 blind and then audit its selection; its directness test for C20 is
reproducibility or documentation tested on research software or music-computing instruments. The ledger lists RP-157
as a blocker of RP-137.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-002-argument-nodes` reused).

- Q: Which counterargument is the strongest for C20? → A: The register's lead entry ("openness and documentation are
  necessary but not sufficient": LLM outputs cannot be pinned, repeatability is not robustness, artifacts may not
  build), because if true it defeats R1 and R4 and limits R2. It is conceded through the scope (deterministic offline
  path; one pinned configuration; LLM outputs only recorded, not reproduced) and rebutted only for the residual: X1
  shows the offline path repeats byte-identically for a fixed build, input and seed, and R1's studies show that a
  pinned environment targets the measured leading failure source. A red-team finding replaces it if RP-157 shows a
  stronger one.
- Q: Which experiments bear on C20, and how? → A: X1 (preregistered for C20-R1): 72/72 and 60/60 byte-identical
  regenerations, one machine, fixed build, no environment perturbation. X7 is cited as an instance of R3 (the paper
  reports that its composite keeps non-dominated candidates at a random ranking's rate). X5's corrected loss
  explanation (full warnings re-captured with the pinned binary) is an instance of R4. Deviations 8 and 9 (X4 harness
  committed after the run; X6/X7 values from unlogged re-runs) are conceded as gaps in the paper's own trail. X2, X3,
  X4 and X6 results are not cited as C20 evidence.
- Q: Which edges does the node state? → A: Depends on C01 (C01-R3 deterministic compilation; matches C01's "supports
  C20"); supported by C09 (auditability, not repeatability; matches C09's node); qualifies C11 (LLM outputs are not
  reproducible; matches C11's node); related to C19 (C19-R1 provenance is the per-work counterpart of R4); related to
  C14 (X7 negative result); pillar P4 with C07 and C08. C03's "depends on C20" is checked against C03's node and
  flagged for the lead if its direction or basis is unclear. Each edge is marked "confirmed" or "flagged for the lead".
- Q: What format and length does the node use, and where is the trace? → A: The existing node style
  (`### C20 (RP-137) - <short title>`, six bold-labelled bullet fields in parent order, a final "**Check:**" line);
  heading and check line outside the count; the six fields total at most 275 words. The sentence trace and the
  red-team answer table live in `specs/rp-137-c20-argument/trace.md`.
- Q: How is the RP-157 blocker handled in Phase B? → A: If `lit/redteam-C20.json` exists when Phase B starts, every
  finding is answered in the node or in `lit/C20.json` (via the lead, since this feature writes only the node) and
  recorded in the trace. If it does not exist, the node is written with the check line "pending adversarial check
  (lead); awaiting RP-157 red-team findings", the feature ends "implemented, blocked on RP-157", and converge appends
  a task to answer the findings. Links merged by RP-114..RP-117 but not re-reviewed are "provisional", never sole
  support; the matrix snapshot is the one at Phase B start. The final wording drops "hybrid" or limits it so that the
  LLM half is not called reproducible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees what "reproducible instrument" covers and what it does not (Priority: P1)

A reviewer opens the C20 node and finds the final wording, why the four reasons jointly entail it, its scope limits
(deterministic offline path only; one machine; analogical, mostly non-music evidence), the strongest objection and its
concession, what the paper's experiments show, and how C20 connects to the other claims.

**Why this priority**: the node is the deliverable of RP-137 and the input the lead merges into the argument map.

**Independent Test**: `docs/lab/paper/argument-nodes/C20.md` holds exactly the six fields, the block is about 250 words
or fewer, and each statement traces to a counted link, a `counterarguments.md` entry, a red-team finding or an X
result.

**Acceptance Scenarios**:

1. **Given** RP-114..RP-117 are implemented, **When** the node is written, **Then** it states the final wording, a "C20,
   because R1-R4" warrant, qualifiers, the strongest counterargument with concession, the bearing experiments with
   actual results, and edges.
2. **Given** X1 tested one machine and no environment perturbation, **When** the experiments field is written, **Then**
   it says cross-machine, cross-compiler and LLM-dependent repeatability are untested.
3. **Given** the paper's own trail has documented gaps (deviations 8 and 9), **When** qualifiers or the counterargument
   are written, **Then** these gaps are conceded rather than omitted.

### User Story 2 - Every red-team finding is answered (Priority: P1)

**Independent Test**: for each finding in `lit/redteam-C20.json`, the node or `lit/C20.json` contains a rebuttal with
evidence, a narrowed wording, a concession or a dropped reason, recorded in the feature's trace file; the node cannot
be marked closed while any finding is unanswered.

**Acceptance Scenarios**:

1. **Given** RP-157 has not delivered, **When** Phase B writes the node, **Then** the node's check line says it awaits
   RP-157, and closure is left open.
2. **Given** RP-157 delivers a "narrow" or "drop" verdict for a reason, **When** answered, **Then** the warrant and
   wording follow it or the trace records the rebuttal evidence.

### User Story 3 - Edges are consistent with the combined thesis (Priority: P2)

**Independent Test**: each edge names its relation (supports, depends on, qualifies, qualified by, related to) and a
one-clause justification, agrees with the existing nodes that point at C20, and is marked "confirmed" or "flagged for
the lead".

### Edge Cases

- Evidence counts change after the lead's re-review of links merged in RP-114..RP-117: the node is reopened.
- A sentence relies on a merged link still awaiting re-review: marked "provisional", never the sole support.
- RP-115 does not reach 3 links: the warrant says R2 rests on two links.
- Existing nodes disagree about C20's edges (C01 "supports C20", C03 "depends on C20"): the node states one direction
  per pair and flags disagreements for the lead.
- "Hybrid" in the base wording: the final wording must not imply the LLM half is reproducible.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C20.md` (created by this feature);
  `argument-map.md` MUST NOT be edited.
- **FR-002**: The node MUST contain six fields: final wording; warrant; qualifiers; strongest counterargument with
  rebuttal or concession; bearing experiments; edges.
- **FR-003**: The warrant MUST be in "C20, because ..." form and explain why R1-R4 jointly entail the claim: R1 lets
  the offline path be repeated, R2 lets components be compared, R3 lets negative results delimit hypotheses, R4 lets
  outsiders inspect (research.md D2). A work supporting two reasons (Musgrave et al., R2 and R3) is named under each
  but counted once in any claim-level tally.
- **FR-004**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv`, a verified
  `contrary` entry or the `revised_claim`/`revised_text` of `lit/C20.json`, an entry in `counterarguments.md`, a
  red-team finding in `lit/redteam-C20.json`, or an X1-X7 result in `experiments.md` or a deviation in
  `deviations.md`; repository tests MUST NOT be presented as literature. SC-002 is checked by matching each node
  statement to a row of the statement trace in `trace.md` whose source resolves in one of these files.
- **FR-005**: The strongest counterargument MUST be the register entry (or red-team finding) that would defeat the
  most reasons if true; a red-team finding replaces the register entry when it would defeat at least as many reasons
  and also limits the claim-level wording (delivered: the RP-157 objection "reproducible only where nothing of
  research interest happens").
- **FR-006**: Bearing experiments MUST be cited with their actual results and scope (X1 one machine, fixed build), and
  MUST NOT be read as cross-environment, LLM or quality evidence.
- **FR-007**: The block MUST be about 250 words or fewer (at most 275).
- **FR-008**: The node MUST NOT be written before RP-114..RP-117 are implemented (Phase B order).
- **FR-009**: Writes are limited to the node file and `specs/rp-137-c20-argument/`; no edits to `argument-map.md`,
  `lit/`, the matrix or the ledger (answers that belong in `lit/C20.json` go through the lead); no git writes, no
  product code, no MG IDs, no provider spend.
- **FR-010**: Links merged but not yet re-reviewed MAY appear only marked "provisional" and never as the sole support.
- **FR-011**: The node file MUST use the existing node style: `### C20 (RP-137) - <short title>` heading, six
  bold-labelled fields in parent order and a "**Check:**" line; heading and check line are excluded from the count.
- **FR-012**: Each edge MUST be marked "confirmed" or "flagged for the lead".
- **FR-013**: Every RP-157 finding MUST be answered before the node is closed, with one answer type: rebut (cite
  verified evidence that defeats the finding), narrow (reword the claim or reason so the finding no longer applies),
  concede (keep the wording and state the limit in qualifiers or the response), or drop (remove the reason). Each
  answer is a row (finding id, verdict, answer type, evidence, where applied) of the red-team answer table in
  `trace.md`; while RP-157 is pending, the check line says so.
- **FR-014**: The statement trace and the red-team answer table MUST be kept in `specs/rp-137-c20-argument/trace.md`.
- **FR-015**: The node MUST concede the paper's own documented trail gaps (deviations 8 and 9) wherever it cites X5,
  X6 or X7 (contract item 5).
- **FR-016**: The final wording MUST NOT call LLM-dependent outputs reproducible ("hybrid" dropped or limited).
- **FR-017**: If RP-157 has not delivered at Phase B, the feature MUST end "implemented, blocked on RP-157" and converge
  MUST append the task of answering its findings. The node is "closed" only after every finding is answered (FR-013)
  and the lead's adversarial check is done (states as in data-model.md: pending, written, closed).

### Key Entities

- **Claim node C20**: final wording, warrant, qualifiers, counterargument plus rebuttal or concession, experiments,
  edges.
- **Edge**: from C20, to claim, relation, justification, status.
- **Red-team finding**: reason, verdict (stands, narrow, concede, drop), evidence, answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields are present and non-empty.
- **SC-002**: 0 untraced factual statements.
- **SC-003**: The six fields total at most 275 words.
- **SC-004**: The experiments field states X1's scope (one machine, fixed build, no perturbation) explicitly.
- **SC-005**: 100% of RP-157 findings have an answer before closure (0 while pending is reported as "awaiting RP-157").
- **SC-006**: Every edge names a relation and a justification; 0 contradictions with existing nodes left unflagged.

## Assumptions

- The independent adversarial check and manuscript update are done by the lead after merging (parent spec).
- Final wording starts from the revised claim in `lit/C20.json` and is shortened to fit the block.
- Phase B starts only after the lead's "proceed"; the node is written after the four evidence features.
