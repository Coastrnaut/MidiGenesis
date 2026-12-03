# Feature Specification: Argument node C19 (provenance and similarity screening: overlap risk, not originality)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-136, P1, kind argument)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-136 Argument C19. After the C19 evidence features RP-110..RP-113, write the C19
argument node to docs/lab/paper/argument-nodes/C19.md (new file; argument-map.md is not edited, the lead merges): final
claim wording, warrant ('C19, because R1-R4'), scope qualifiers, strongest counterargument from counterarguments.md with
rebuttal or concession, experiments X1-X7 bearing on the claim, and edges to other claims. Six-field block about 250
words or fewer; every statement traces to a counted link, counterargument entry or experiment result. Parent spec
specs/rp-002-argument-nodes."

## Context

Parent work package: `specs/rp-002-argument-nodes` (RP-WP2).

- Claim C19 (base wording): "Provenance and similarity screening support auditable overlap-risk assessment, not proof
  of originality."
- The revised claim in `lit/C19.json` adds where the evidence comes from: provenance evidence from scientific-workflow
  studies (a music-score diff shows version differences can be recovered, but is not provenance); licensing evidence
  from a documentation framework and from text-dataset and audio/music-dataset audits; listening results in the cited
  works concern their own systems and listeners.
- Pillar P5 "Bounded operation and honest evaluation" in `argument-map.md`; the map says "C13 and C19 set what may not
  be concluded".

Reasons (evidence features), counted links on 2026-12-03 (`claim-evidence-matrix.csv`):

- R1 (RP-110) provenance traces transformations: 2 counted, 0 direct (Miles et al., Missier et al.; scientific
  workflows). Foscarin et al. (music-score diff) partial, not counted.
- R2 (RP-111) similarity flags possible overlap: 3 counted, 3 direct (Yin et al., Malandrino et al., Velardo et al.).
- R3 (RP-112) licensing metadata documents reference origins: 3 counted, 1 direct (Agnew et al.; plus Longpre et al.,
  Gebru et al.).
- R4 (RP-113) novelty differs from aesthetic merit: 3 counted, 2 direct (Ritchie, Madison and Schiolde; plus
  Peeperkorn et al.).

Experiments (`docs/lab/paper/experiments.md`, `preregistration.json`): the preregistered arm "originality screening
error rates (RQ19)" is deferred (no command-line entry point to the screening). The preregistration scope excludes
aesthetic, creativity and legal-originality endpoints. X1 (determinism: 72/72 and 60/60 byte-identical regenerations
for a fixed build, input and seed) and X4 (stale, locked and invalid edits refused 80/80 per class; accepted edits
change state) bear on R1's premise for MidiGenesis (outputs regenerable from recorded inputs; edits recorded as
validated revisions), not on screening accuracy.

Counterargument register (`counterarguments.md` C19): "Similarity screening can give false assurance: originality is
relative to the reference corpus searched, similarity lacks a ground truth, and legal infringement also depends on
distinctiveness and access, so a clean screen cannot prove originality and a flag cannot prove copying", plus contrary
entries per reason (after-the-fact diff fails on malformed records; no ground truth for melodic similarity; licence
metadata often wrong; a third of music datasets likely infringing).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-002-argument-nodes` reused).

- Q: Which counterargument is the strongest for C19? → A: The register's lead entry (false assurance). It is largely
  conceded, because the claim's own "not proof of originality" qualifier already concedes it; the node answers only
  the residual point: that a screen with stated reference set, detector and error is still useful as an auditable
  risk signal (R2) and that provenance and licence records do not depend on similarity at all (R1, R3). Merged
  contrary evidence on similarity validity (Flexer; Daikoku et al., RP-111) may sharpen the concession only if
  merged and marked provisional.
- Q: Which experiments bear on C19, and how? → A: None tests screening: the RQ19 screening-error arm is deferred and
  the node says so. X1 and X4 are cited only as substrate facts for R1's premise (regenerable outputs; recorded,
  validated edits), never as screening or originality evidence. X5-X7 do not bear on C19 and are not cited.
- Q: Which edges does the node state? → A: Depends on C09 (versioned state is where edit-time provenance is
  recorded); related to C20 (traceable evidence and pinned artifacts; C19-R1 is the per-work counterpart); related to
  C13 (parallel: both set what may not be concluded: metrics are diagnostics, novelty is not merit); related to C18 (C18-R4's
  duplication screen with a measured detection floor is a within-album use of similarity screening). Each edge is
  marked "confirmed" or "flagged for the lead".
- Q: What format does the node file use? → A: The format of the existing nodes (`argument-nodes/C01.md` ..
  `C07.md`): a `### C19 (RP-136) - <short title>` heading, six bold-labelled bullet fields in parent order (Claim
  (final), Warrant, Qualifiers, Strongest counterargument with Response, Experiments, Edges) and a final
  "**Check:** pending adversarial check (lead)" line (dated note 2026-12-03, convergence: now the recorded form
  "- **Check:** review-round5-C19 — pass; closed (adversarial-review.md, Round 2 (node checks))"); heading and check line are outside the word count; the six
  fields total at most 275 words.
- Q: May the node cite links merged in RP-110..RP-113 but not yet re-reviewed? → A: Only marked "provisional (awaiting
  re-review)" and never as the sole support of a sentence; the warrant rests on counted links.
- Q: Where does the sentence-by-sentence trace (statement → matrix link, counterargument entry or X result) live? → A:
  In the feature directory, `specs/rp-136-c19-argument/trace.md`, not in the node file or `docs/lab/paper`.
- Q: Which counted-link snapshot does the node use? → A: `claim-evidence-matrix.csv` as it stands when Phase B starts
  (re-read then); links merged by RP-110..RP-113 are "merged pending" and handled by FR-010.
- Q: R1 has no direct link; how does the node handle it? → A: It states in the qualifiers that all counted provenance
  evidence is non-music (scientific workflows) and that the music-score diff is not provenance.

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered node, `trace.md` and
`lit/review-round3/4/5-C19.json` were read).

- Q: Red team RP-156 later replaced the register's lead C19 entry; is "false assurance" still the strongest
  counterargument? → A: No. The first Clarification above is superseded: `counterarguments.md` now leads C19 with the
  RP-156 objection (material imported by the planning language model is invisible to provenance, not recovered by
  attribution and checked by similarity only against user-chosen references), which would defeat R1, R2 and R3 if
  true and subsumes the false-assurance entry. FR-005 picks it by the defeats-the-most-reasons rule, and the node
  concedes it.
- Q: The lead's Phase B decision 3 marks two edges "proposed"; does that meet FR-013? → A: Yes. "Proposed" is the
  lead's wording for "flagged for the lead" (recorded in `trace.md`, "Edge status wording"); "confirmed" and
  "proposed"/"flagged for the lead" are the two statuses.
- Q: The node is at the 275-word limit; where do edge justifications and code facts go? → A: The node names each edge's
  relation and status; the one-clause justification of each edge may sit in `trace.md` (rows 21-24) when the word limit
  binds. Facts about the MidiGenesis code (for example that no shipped GUI, CLI or MCP path runs the screen, or the 35%
  6-gram flag) trace to a `file:line` locator recorded in `trace.md` or in `lit/C19.json`, and are worded as system
  facts, never as literature.
- Q: How is the word count taken? → A: With the `specs/rp-136-c19-argument/quickstart.md` command: the six field
  bodies only, heading and Check line excluded; at most 275 (about 250 is the target).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader can see what C19 allows and forbids concluding (Priority: P1)

A reviewer opens the C19 node and finds the final wording, why the four reasons jointly entail it, its scope limits
(non-music provenance evidence, no tested screening error, novelty not merit), the strongest objection and its
concession, what the paper's experiments do and do not show, and how C19 connects to the other claims.

**Why this priority**: the node is the deliverable of RP-136 and the input the lead merges into the argument map.

**Independent Test**: `docs/lab/paper/argument-nodes/C19.md` contains exactly the six fields, the block is about 250
words or fewer, and each statement traces to a matrix link, a `counterarguments.md` entry or an X result.

**Acceptance Scenarios**:

1. **Given** RP-110..RP-113 are implemented, **When** the node is written, **Then** it states the final wording, a
   "C19, because R1-R4" warrant, qualifiers, the strongest counterargument with concession, the bearing experiments
   with actual results, and edges.
2. **Given** the RQ19 screening arm is deferred, **When** the experiments field is written, **Then** it says that no X
   experiment measures screening error and cites X1/X4 only as substrate facts.
3. **Given** R1 has no counted direct link, **When** qualifiers are written, **Then** the non-music provenance basis is
   stated.

### User Story 2 - Edges are consistent with the combined thesis (Priority: P2)

The lead can merge the node's edges into the dependency structure without contradictions.

**Independent Test**: each edge names its relation (supports, depends on, qualifies, qualified by, related to) and a
one-clause justification; no edge is circular as justification.

**Acceptance Scenarios**:

1. **Given** the map's "C13 and C19 set what may not be concluded", **When** C19's edges are written, **Then** they
   state C19's own relations (C09, C13, C18, C20), each confirmed or flagged for the lead.

### Edge Cases

- Evidence counts change after the lead's re-review of links merged in RP-110..RP-113: the node is reopened.
- A sentence relies on a merged link still awaiting re-review: it is marked provisional or avoided, never the sole
  support.
- RP-113 merges inverted-U findings (novelty related to liking non-monotonically): the R4 part of the warrant says
  "not a monotonic proxy" only if those links are counted; otherwise it rests on Ritchie, Peeperkorn and Madison.
- An evidence feature drops all its new candidates: the node rests on that reason's counted links only.
- Product wording ("originality screening") must not imply a validated detector: the node says the screening's error
  rates are untested here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C19.md` (created by this feature);
  `argument-map.md` MUST NOT be edited.
- **FR-002**: The node MUST contain six fields: final wording; warrant; qualifiers; strongest counterargument with
  rebuttal or concession; bearing experiments; edges.
- **FR-003**: The warrant MUST be in "C19, because ..." form and explain why R1-R4 jointly entail the claim.
- **FR-004**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv`, an entry in
  `counterarguments.md` (including the RP-156 red-team entry), an X1-X7 result, the preregistration's deferred-arm
  record, or a MidiGenesis code fact with a `file:line` locator; the trace row is in `trace.md`; repository tests and
  code facts MUST NOT be presented as literature.
- **FR-005**: The strongest counterargument MUST be the `counterarguments.md` C19 entry (register or red-team RP-156)
  that would defeat the most reasons if true; on a tie, the one the red team marked `must_answer`.
- **FR-006**: Bearing experiments MUST be cited with their actual results, including that no X experiment measures
  screening error (RQ19 deferred), and MUST NOT be read as originality, quality or legal evidence.
- **FR-007**: The block MUST be about 250 words or fewer (at most 275).
- **FR-008**: The node MUST NOT be written before RP-110..RP-113 are implemented (Phase B order).
- **FR-009**: No git writes, no product code, no MG IDs, no provider spend; no edits to the manuscript, the ledger,
  `lit/` files, other nodes or `.specify/feature.json`.
- **FR-010**: Links merged but not yet re-reviewed MAY appear only marked "provisional" and never as the sole support
  of a statement.
- **FR-011**: The node file MUST use the existing node style: a `### C19 (RP-136) - <short title>` heading, six
  bold-labelled fields in parent order and a "**Check:**" line, heading and check line excluded from the word count.
- **FR-012**: The node MUST state that no legal judgement, originality proof or aesthetic judgement is claimed.
- **FR-013**: Each edge MUST be marked "confirmed" or "flagged for the lead" (the lead's wording "proposed" counts as
  flagged).
- **FR-014**: The statement trace MUST be kept in `specs/rp-136-c19-argument/trace.md`.

### Key Entities

- **Claim node C19**: final wording, warrant, qualifiers, counterargument plus rebuttal or concession, experiments,
  edges.
- **Edge**: from C19, to claim, relation, justification, status (confirmed or flagged for the lead).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields are present and non-empty.
- **SC-002**: 0 untraced factual statements, checked by tracing every sentence.
- **SC-003**: The six fields total at most 275 words.
- **SC-004**: The experiments field states explicitly that no X experiment measures screening error.
- **SC-005**: Every edge names a relation and a status in the node and has a justification in the node or in
  `trace.md`; 0 circular justifications.

## Assumptions

- The independent adversarial check and the manuscript update are done by the lead after merging (parent spec).
- Final wording starts from the revised claim in `lit/C19.json` and is shortened to fit the block.
- Phase B starts only after the lead's "proceed"; the node is written after the four evidence features.
