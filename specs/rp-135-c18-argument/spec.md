# Feature Specification: Argument node C18 (shared album plan and cross-track constraints)

**Feature Branch**: none (research ledger task RP-135; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-135 "Argument C18" (kind argument, priority P1) from `docs/lab/paper/ledger.json`,
under the umbrella work package `specs/rp-002-argument-nodes` (RP-WP2). Claim C18 (original): "A shared album plan can
coordinate measurable cross-track constraints while retaining diversity." Depends on the C18 evidence features
RP-106..RP-109 (`specs/rp-106-c18-r1-evidence` .. `specs/rp-109-c18-r4-evidence`).

## Context

- The revised claim in `lit/C18.json` already narrows C18: a shared album plan can encode and check explicit
  cross-track constraints (sound palette, transformed motif reuse, user-chosen order or position profiles, duplication
  thresholds); the literature shows these are measurable properties of real collections, not that satisfying them
  yields perceived album coherence; no single arc template is established; palette evidence is audio and partly
  production imprint.
- Reasons: R1 shared palette as measurable within-collection timbral consistency (narrowed; 4 counted, audio only);
  R2 transformed motif recurrence across pieces is a recognised, computationally detectable link with error
  (narrowed; 3 counted); R3 track order shows measurable position regularities, so order constraints are user-chosen
  settings (narrowed; 3 counted); R4 diversity screening detects duplication (supported; 3 counted, all
  corpus-to-output).
- Pillar P2 "Musical control surfaces" (C15, C16, C18) in `argument-map.md`; provisional dependency P1 → P2 (C01
  enables C15, C16, C17, C18).
- Experiments: X1-X7 contain no language model and no album-level run; the album-plan arm (RQ18) is blocked because
  the product has no album layer (`experiments.md` §1, `preregistration.json`). X6 tested `melody.motif_recurrence`
  within single pieces (invariant to tempo, velocity and transposition; lower after a pitch shuffle in 24/24 pieces).
- Counterargument register (`counterarguments.md` § C18): album effect may be production imprint (Kim et al.);
  leitmotif detectors exploit confounds; rare transformations; consecutive-track contrast not found and arc shapes
  disagree; no key ordering effect; SSIMuse baseline and FAD failures.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-002-argument-nodes` (not re-asked): a node is a fixed six-field block of about
250 words or fewer; the strongest counterargument is the register entry that would defeat the most reasons if true
(ties go to the one with music evidence); the adversarial check and the manuscript update are done by the lead, not
this feature.

Standing lead decisions (2026-12-03, recorded here, not re-asked):

- Closure counts only reviewed (counted) links; the node cites only matrix rows with `counted = True`.
- The trace table is kept inside the feature directory: `specs/rp-135-c18-argument/trace.md`.
- For C18, "direct" means measured on music (symbolic preferred; audio noted); the node states the audio-only basis of
  R1 and the audio/playlist basis of R3 as qualifiers.
- The reviewer checklist (`checklists/argumentation.md`) stays open for the independent reviewer; when implement flags
  it, note it and proceed.
- `argument-map.md`, `lit/C18.json` and the ledger are not edited; ledger baselines are lead-owned.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is the node's "final wording" the long revised claim in `lit/C18.json` or a short form? → A: A one- or
  two-sentence form distilled from the revised claim (no new content): a shared album plan can encode and check
  explicit cross-track constraints that are measurable properties of real collections; perceived album coherence is
  not claimed.
- Q: May the node cite scout links merged in RP-106..RP-109 that still await re-review? → A: No; only counted links.
  A pending link may be named once as "pending re-review" only where it changes a concession (e.g. Choi et al.'s
  within-collection symbolic duplicate screening for R4, Vall et al.'s order result for R3).
- Q: Which counterargument is "strongest"? → A: The claim-level counterargument in `lit/C18.json`: album coherence may
  come mostly from shared production and performer identity that a MIDI plan cannot capture, and order effects are
  small, so measured constraint satisfaction does not establish perceived coherence. If true it defeats R1 (Kim et al.
  production imprint) and R3 (arcs disagree, no consecutive-track contrast effect) and weakens the claim's point; it
  has music evidence. Response: concede perceived coherence; answer by narrowing to "encode and check".
- Q: Which experiments does the node cite? → A: It states that no X1-X7 run includes an album-level plan and that RQ18
  is blocked (no album layer in the product); it may cite X6's within-piece `melody.motif_recurrence` result
  (invariant to tempo, velocity and transposition; lower after a pitch shuffle in 24/24 pieces) as evidence that one
  motif measure behaves as designed within a piece, not across tracks; no provider observations.
- Q: Which edges does the node propose? → A: Checked against the other claims' revised text at implementation:
  depends on C01 (the typed plan is where album-level constraints would live; P1 → P2); depends on C15 (motif plans
  and theme-recurrence measures supply R2's cross-track motif check); depends on C19 (similarity screening and its
  audit limits supply R4's duplication check); qualified by C13 (cross-track metrics are diagnostics, not album
  quality). A possible C14 edge (consistency vs diversity as a trade-off) is included only if C14's text supports it;
  otherwise dropped with a reason in the trace.

Checklist review 2026-12-03 (before closing; reconciles the spec with review rounds 3-6):

- Q: Which file governs the node after the first draft? → A: The node was rewritten in review rounds 3-6
  (`lit/review-round3..6-C18.json`, `node_review`), each recorded in `trace.md`. Where those reviews changed a rule
  of this spec, the review wins; the points below record the changes.
- Q: How are words counted? → A: Whitespace tokens of the whole node block including the heading and the Check line
  (`wc -w`, as in `node_review.word_count` of rounds 5-6); 250 is the target and 275 the hard limit. The delivered
  node has 275. Superseded 2026-12-03 (T047): counted by the RP-002 rule (six field lines, bold labels included;
  heading, bullet markers and Check excluded); see FR-007 and SC-003.
- Q: Is the strongest counterargument still the register entry? → A: No. Red team RP-155 (`lit/redteam-C18.json`,
  `lit/C18.json` counterargument) produced an objection that defeats more reasons (R1, R2 and R4 through the
  similarity screens, and the claim's diversity half): palette and motif constraints raise similarity while screens
  catch only near-verbatim copies and agree poorly with listeners, and no album plan has run. By the umbrella rule
  (defeats the most reasons; music evidence) it replaces the production-imprint entry, which stays in the
  qualifiers. Response: conceded.
- Q: Which edges stand? → A: An edge stands only if the other claim's node reciprocates it or it is marked
  "proposed". Round 4 dropped "depends on C15" and "qualified by C13" (not reciprocated in C15.md or C13.md) and
  "depends on C19" became "related to C19 (proposed)"; C03 and C17 ("supported by") and C16 ("sibling") were added
  from reciprocating nodes; C14 stays dropped. Because of the word limit the node shows each edge's relation, and its
  one-clause justification is kept in `trace.md` (edge tables); an edge with a relation in the node and a reason in
  the trace counts as justified for SC-004.
- Q: What does "circular support" mean? → A: Two claims that each list the other as "supports" or "depends on" in
  the same direction of support (C18 depends on X while X depends on C18). "Sibling" and "related to" are not support
  relations.
- Q: Does FR-005's "RQ18 is blocked" still hold? → A: No. Since the build pinned for the paper an album layer was
  merged (MG-629/630, passed, not evaluated here); `experiments.md` and `handoff.md` now say the RQ18 offline arms are
  runnable but not run and an LLM-planned arm needs a provider cap. FR-005 is read as: no X1-X7 run and no album plan
  has run; RQ18's state is stated as the current `experiments.md` gives it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C18 holds and how far (Priority: P1)

A reviewer of the paper opens the C18 node and sees the claim as finally worded, why the four reasons jointly
support it, its scope limits, the strongest objection with an honest rebuttal or concession, the experiments that bear
on it, and its links to other claims.

**Why this priority**: C18 is a forward-looking claim about a feature the product does not yet have; the node decides
how it is stated so the paper does not imply a tested album capability.

**Independent Test**: `docs/lab/paper/argument-nodes/C18.md` contains all six fields, at most about 250 words, and
every statement traces to a counted link (matrix row), a `counterarguments.md` entry or an X result.

**Acceptance Scenarios**:

1. **Given** the evidence features are closed (implemented, awaiting re-review), **When** the node is written,
   **Then** the claim wording follows the revised claim in `lit/C18.json` and states that the constraints are
   measurable and checkable, not that they produce perceived album coherence.
2. **Given** production imprint and weak order effects would defeat R1 and R3 if true, **When** the counterargument
   field is written, **Then** that objection is chosen and conceded or answered by narrowing.
3. **Given** no X experiment tests an album plan and RQ18 is blocked, **When** the experiments field is written,
   **Then** it says no experiment tests C18 as a whole and names the blocked arm; X6's within-piece motif result is
   cited only for what it measured.

### User Story 2 - The node's edges fit the combined thesis (Priority: P1)

The lead, merging nodes into `argument-map.md`, sees C18's edges stated with a relation (supports, depends on,
qualifies) and a one-clause justification, consistent with the provisional P1 → P2 dependency.

**Independent Test**: Each edge names another claim, a relation and a reason; no circular support.

**Acceptance Scenarios**:

1. **Given** C01 (structured plans), C15 (motifs), C19 (similarity screening) and C13 (metrics as diagnostics),
   **When** edges are written, **Then** each holds against the other claim's text or is dropped with a reason.

### Edge Cases

- Evidence features or review rounds change a reason's wording at implement time: the node follows the final
  `lit/C18.json` and the warrant is rewritten for all four reasons in their current form.
- Merged scout links still await re-review: the node cites only counted links, or names a pending one as "pending
  re-review" where it changes a concession (e.g. a within-collection symbolic duplication study for R4).
- A provisional edge does not hold: the node drops it and states why in the trace.
- Word limit pressure: qualifiers and edges are shortened before warrant or counterargument.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C18.md` as one six-field block: final
  wording, warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments, edges
  (plus a "Check: pending (lead)" line as in the existing nodes; dated note 2026-12-03, convergence: now the recorded
  form "- **Check:** review-round6-C18 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks))").
- **FR-002**: The warrant MUST be in "claim, because R1 ...; R2 ...; R3 ...; R4 ..." form and say why the four
  together entail the claim as worded.
- **FR-003**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv` (`counted = True`),
  a `counterarguments.md` entry or an X result; links awaiting re-review are not cited as support; repository
  experiments are not literature.
- **FR-004**: The node MUST NOT be written before RP-106..RP-109 are implemented (Phase B order).
- **FR-005**: The experiments field MUST state that X1-X7 include no album-level run and give RQ18's current state
  (blocked when written; later "offline arms runnable, not run", see Clarifications); any X cited MUST be cited with
  its actual result and not as quality evidence.
- **FR-006**: The strongest counterargument MUST be chosen by the umbrella rule and answered or conceded.
- **FR-007**: The node MUST be at most 275 words (target 250), counted by the RP-002 rule (whitespace tokens of the
  six field lines, bold labels included; heading, bullet markers and Check excluded), and make no music-quality or
  perceived-coherence claim. (Amended 2026-12-03, T047: replaces the whole-block `wc -w` count, which gave 294 for a
  node of 274 by the RP-002 rule.)
- **FR-008**: The feature MUST NOT edit `argument-map.md`, the manuscript, `adversarial-review.md`, `lit/C18.json`
  or the ledger; the lead merges and checks.
- **FR-009**: Research only: no product code, no MG IDs, no provider spend, no git writes.
- **FR-010**: The qualifiers (or, for the album plan, the response) MUST state, for each evidence basis: R1 is audio and largely production imprint with no
  symbolic counterpart (0 direct for the MIDI claim); R3 has 0 direct links (audio features and playlists); R2 has no
  study of motif reuse across album tracks; R4 screens catch near-verbatim copies with method-dependent recall and
  agree poorly with listeners; and the album plan's status (no album layer in the pinned build; the later album layer
  unevaluated).

### Key Entities

- **Claim node C18**: final wording, warrant, qualifiers, counterargument and response, experiments, edges, check
  status.
- **Edge**: from C18, to claim, relation, justification.
- **Trace row**: node sentence, source (matrix row, counterargument entry or X result).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present in the node.
- **SC-002**: 0 untraced statements in a sentence-by-sentence audit of the node, recorded in
  `specs/rp-135-c18-argument/trace.md`.
- **SC-003**: Node length at most 275 words by the RP-002 rule (six field lines, bold labels included; heading,
  bullet markers and Check excluded; target 250). (Amended 2026-12-03, T047: was `wc -w` over the whole block.)
- **SC-004**: Every edge has a relation in the node and a justification in the node or `trace.md`; 0 circular
  supports (definition in Clarifications).
- **SC-005**: 0 writes outside `docs/lab/paper/argument-nodes/C18.md` and this feature directory.

## Assumptions

- `docs/lab/paper/argument-nodes/` exists (C01-C07 nodes present); this feature adds `C18.md`.
- The adversarial check and manuscript alignment are the lead's steps after merging.
- The pinned build had no album layer (RQ18 blocked); the album layer merged later (MG-629/630) is unevaluated, so the
  final wording reads as a design that could state and check constraints, not as a tested album feature.
