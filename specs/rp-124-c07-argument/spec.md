# Feature Specification: Argument node C07 (revision-aware edit contracts preserve accepted state)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-124)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-124 Argument C07. After the C07 evidence tasks RP-062..RP-065, write the C07 node to
docs/lab/paper/argument-nodes/C07.md (create it; do not edit argument-map.md). Six fields, about 250 words or fewer:
final wording; warrant; qualifiers; strongest counterargument with rebuttal or concession; experiments X1-X7 bearing on
it (X4 transactional edit safety); edges to other claims (C05 -> C07, C09, C20 pillar P4). Adversarial check and
manuscript update are done by the lead."

## Context and baseline

Umbrella: `specs/rp-002-argument-nodes` (node = six-field block of about 250 words or fewer; strongest counterargument
= the entry in `counterarguments.md` that would defeat the most reasons, ties to the one with music evidence).
`argument-map.md` row C07 (task RP-124) is `pending`; C07 sits in pillar P4 "Safe, recorded state" with C08, C09, C20,
and the provisional edge "P3 needs P4: tool proposals are safe only because edits are transactional (C05 -> C07)".
The current revised claim in `lit/C07.json` (after f274dff4) already narrows C07: revision-aware, atomic edit contracts
with lock checks keep accepted state unchanged when proposals are stale or touch protected units, at the cost of
refusing some valid proposals; mechanism by analogy from transaction, recovery and groupware research; direct music
evidence narrow (SeraEdit, IteraSong, MOODS); no crash-time or persistent-lock study; Gray, Haerder and Reuter, and
Pillai also support C09. `counterarguments.md` C07: preservation may come from conservatism, so the protection-versus-
completion tradeoff (SeraEdit 34/110 erroneous refusals, 73 vs 105 produced scores) is the relevant metric; optimistic
schemes degrade under contention; merging (OT, CRDTs) preserves concurrent work without rejection. Experiment bearing on
C07 in `experiments.md`: X4 transactional edit safety (stale 80/80, locked 80/80, invalid 80/80 refused with state
unchanged, controls 80/80 accepted; cluster level 8/8, Wilson 0.68-1.00; single process, no AI actor, no concurrency,
no crash test, false refusals under locks untested). Stale data: the claim's `closest_work` and `gaps` fields still say
SeraEdit is abstract-only, which the round-2 review marks as false.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is the final wording the original claim or a narrowed one? → A: Narrowed, based on the current revised claim:
  revision-aware, atomic edit contracts with lock checks keep accepted composition state unchanged when proposals are
  stale or touch protected units, at the cost of refusing some valid proposals. Exact sentence is set after Phase B.
- Q: Which counterargument is strongest? → A: The `counterarguments.md` C07 entry (preservation by conservatism;
  protection-versus-completion tradeoff; merging alternatives), which bears on all four reasons and carries music
  evidence (SeraEdit 34/110). Conceded on cost; answered on scope (the claim is preservation, not completion), with
  Bailis et al. (unreviewed, if merged by RP-062) as the principled source of over-refusal.
- Q: Which experiments are listed? → A: X4 only, with its result and limits. X1-X3 and X5-X7 do not test edit
  contracts per `experiments.md`; the node says "X4 only bears".
- Q: Which edges are named? → A: C05 (depends on C07: tool proposals are safe because edits are transactional), C06
  (bounded revision relies on preserved accepted state), C09 (shares Gray, Haerder-Reuter and Pillai, so not independent
  corroboration; versioning complements refusal), C20 (pillar P4 reproducible state); each confirmed or corrected.
- Q: What is the file format? → A: Markdown, heading `### C07 (RP-124) - <title>` (updated 2026-12-03, RP-002 T049: was `## C07`; all 20 nodes now use this heading form), six bold-labelled fields in the `argument-map.md`
  order (final wording, warrant, qualifiers, counterargument, experiments, edges), "(unreviewed)" after each revision-3
  merged work, ready for the lead to paste.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q (checklist review 2026-12-03): What does "preservation only" exclude? → A: Durability after a crash (crash-time
  atomicity is not claimed), completion (refused valid proposals are a cost, not a success), merging (concurrent work
  is refused or kept apart, not merged as OT or CRDTs would), fit of a new span to the piece, and better music. The
  final wording may claim only that accepted state stays unchanged at the checked granularity.
- Q (checklist review 2026-12-03): Does the node follow the Context and Clarification texts above after later rounds?
  → A: No; it follows `lit/C07.json` as reconciled after the RP-144 red team and review rounds 3-5. The final wording
  follows the current `revised_claim` (workspace-enforced contracts at the checked granularity, plus typed region
  operations that change only their target, R4 edit locality); the warrant covers R1-R4 as now worded (the former R4
  is a corollary inside R2, so "R4 derivative of R1/R2" in User Story 1 applies to the former R4 only); the strongest
  counterargument is the red team's `strongest_counterargument` in `lit/redteam-C07.json` (checks see only what they
  compare; coarse checks refuse valid disjoint work), which supersedes the `counterarguments.md` entry under the
  literature red-team rule because it bears on all four reasons with verified evidence.
- Q (checklist review 2026-12-03): Which sources may a statement trace to? → A: A link or `contrary` entry of
  `lit/C07.json` (including red-team merges with `merged_from: "redteam-RP-144"`), a finding of
  `lit/redteam-C07.json`, the C07 entry of `counterarguments.md`, an X result in `experiments.md` (X4), or a code fact
  recorded in a C07 reason `note` with its source file (read, not measured). The stale `closest_work` and `gaps` text
  (since corrected by the RP-062..RP-065 worker) is never a source.
- Q (checklist review 2026-12-03): How are revision-3 merges marked? → A: "(unreviewed)" follows any work merged with
  `revision: 3`, supporting link or contrary entry alike (Bailis et al. included), until a later review file lists its
  work key; once review rounds 3-5 reviewed every merged work, the marks were removed. A merged work rejected at
  re-review is removed from the node and the word count rechecked.
- Q (checklist review 2026-12-03): How are the success criteria checked? → A: SC-001: six bold-labelled fields in the
  order of `argument-map.md`; words counted by the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded), at most 275 (updated 2026-12-03, RP-002 T049: was `wc -w` on the whole file, heading included). SC-002:
  each sentence names a source of the kinds above; the lead checks it by reading the node against those files.
  SC-003: the X4 field names at least 3 of: no AI actor, no concurrency, no crash, no false-refusal test. SC-004: each
  edge names a claim ID and a relation phrase.
- Q (checklist review 2026-12-03): Which edges did the node end with? → A: Six: supports C04 (parallel edits), C05
  (transactional proposals), C06 (locks, scopes); pillar P4 with C08, C09 (shared sources: Gray, Haerder and Reuter,
  Pillai et al., so not independent corroboration, consistent with the C07-R2 note written by RP-063) and C20. The
  expected four (C05, C06, C09, C20) are all present; C04 was added and the labels were set by the RP-002 cross-node
  edge reconcile (commit e78113c6, allowed labels and reciprocal edges).
- Q (checklist review 2026-12-03): What governs later edits of the node? → A: Review rounds 3-5 (`node_review` in
  `lit/review-round3-C07.json`..`review-round5-C07.json`) and the RP-144 response; FR-003 (at most 275 words) still
  binds every version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C07 holds and how far (Priority: P1)

A reviewer opens the C07 node and sees the final claim wording, why the four reasons (stale detection, atomic commit,
unit locks, preservation by refusal) jointly support it, its scope limits, the strongest objection with its answer or
concession, the paper's own test (X4), and how it connects to the other claims.

**Why this priority**: The node is the deliverable of RP-124 and feeds the lead's merge into `argument-map.md`.

**Independent Test**: `docs/lab/paper/argument-nodes/C07.md` has the six fields, about 250 words or fewer, and every
statement traces to a counted or newly merged C07 link, a `counterarguments.md` entry or an X result.

**Acceptance Scenarios**:

1. **Given** RP-062..RP-065 are implemented, **When** the node is written, **Then** its warrant uses only their final
   links and argument notes, and R4 is presented as derivative of R1/R2.
2. **Given** no study tests crash-time atomicity or persistent user locks in music, **When** the final wording is set,
   **Then** it claims preservation only, not durability or usefulness.
3. **Given** X4 refused all faulty edits but never tested concurrency, crashes, AI actors or false refusals under
   locks, **When** experiments are listed, **Then** these limits are stated with the result.

### User Story 2 - The node's edges fit the combined thesis (Priority: P2)

The lead needs the node's edges to name other claims by ID, so the "C05 -> C07" dependency and the P4 grouping can be
confirmed or corrected.

**Independent Test**: The edges field names each linked claim ID with a one-phrase relation, matching or correcting the
provisional dependencies.

**Acceptance Scenarios**:

1. **Given** the provisional C05 -> C07 edge and P4 membership, **When** the node is written, **Then** edges to C05,
   C06, C09 and C20 are confirmed or corrected with a reason, and the shared Gray/Haerder-Reuter/Pillai support with
   C09 is flagged as non-independent.

### Edge Cases

- An evidence task narrows a reason further: the node uses the narrowed wording.
- A merged link (for example Bailis et al. as contrary) is unreviewed: the node marks it "(unreviewed)".
- The 250-word limit cannot hold all six fields: fields are shortened, not dropped; at most 275 words.
- The stale `closest_work`/`gaps` text in `lit/C07.json` is not a node source; the node uses the reviewed facts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C07.md` (new file) and MUST NOT edit
  `argument-map.md`, `counterarguments.md`, `lit/C07.json` or the manuscript.
- **FR-002**: The node MUST have exactly six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-003**: The node MUST be about 250 words or fewer (at most 275).
- **FR-004**: Every factual statement MUST trace to a counted or newly merged C07 link or contrary entry, a
  `lit/redteam-C07.json` finding, a `counterarguments.md` entry, an X1-X7 result or a code fact recorded in a C07 reason
  note; unreviewed links MUST be marked.
- **FR-005**: The final wording MUST claim preservation of accepted state only, keep the refusal cost, and not claim
  crash durability, persistent-lock evidence or better music.
- **FR-006**: The counterargument MUST be chosen by the umbrella rule and answered or conceded explicitly.
- **FR-007**: Experiments MUST include X4 with its scope limits; other X experiments are listed only if
  `experiments.md` ties them to C07.
- **FR-008**: Edges MUST name claim IDs and a relation each.
- **FR-009**: No git writes; quotes under 15 words.

### Key Entities

- **Node**: claim ID, final wording, warrant, qualifiers, counterargument (+ response type), experiments (ID, result,
  bearing), edges (claim ID, relation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present; word count at most 275.
- **SC-002**: 100% of cited works are counted or newly merged C07 links (unreviewed ones marked).
- **SC-003**: X4 stated with at least 3 of its scope limits (no concurrency, no crash, no AI actor, false refusals
  under locks untested).
- **SC-004**: At least 3 edges named by claim ID (expected 4: C05, C06, C09, C20).

## Assumptions

- Definitions from `specs/rp-002-argument-nodes` apply.
- The node is written only after RP-062..RP-065 implement (Phase B); the adversarial check and manuscript update
  belong to the lead.
- Pillar and provisional dependencies come from `argument-map.md` as of 2026-12-03.
