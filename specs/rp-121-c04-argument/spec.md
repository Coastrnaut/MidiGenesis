# Feature Specification: Argument node C04 (specialized agents and multitrack coordination)

**Feature Branch**: none (research ledger task RP-121; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-121 "Argument C04" (kind argument, priority P1) from `docs/lab/paper/ledger.json`,
under the umbrella work package `specs/rp-002-argument-nodes` (RP-WP2). Claim C04 (original): "Specialized agents may
improve multitrack coordination under matched inference budgets." Depends on the C04 evidence features RP-050..RP-053
(`specs/rp-050-c04-r1-evidence` .. `specs/rp-053-c04-r4-evidence`).

## Context

- The revised claim in `lit/C04.json` already concedes that published multi-agent gains came at higher inference
  budgets, that a single strong agent matched multi-agent systems in the one budget-matched study found (Tran and
  Kiela 2026, preprint), and that in symbolic music a single GPT-4o agent scored above ComposerX (CoComposer Table 2).
- Reasons: R1 role prompts partition a task (narrowed); R2 an explicit upstream plan helps downstream roles
  (narrowed); R3 critics that bring independent information expose errors (narrowed); R4 explicit scheduling exposes
  declared conflicts in concurrent work (replaced; weakest, one single-author preprint).
- Pillar P3 "Grounded collaboration" (C04, C05, C06) in `argument-map.md`; provisional dependencies: P3 needs P4
  (C05 → C07, C06 → C09) and P5 (C05, C06 → C13; C10-C12 bound the cost of P3).
- Experiments: X1-X7 contain no language model; the "roles vs generalist" arm (RQ04) is blocked for want of provider
  calls (`preregistration.json`, `experiments.md` §1). Exploratory provider observations (§4) are one run per cell and
  not matched comparisons.
- Counterargument register (`counterarguments.md` § C04): budget-matched single-agent parity; CoComposer in-domain
  contrary; MAST misalignment; debate no better than self-consistency; failure attribution 14.2%.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-002-argument-nodes` (not re-asked): a node is a fixed six-field block of about
250 words or fewer; the strongest counterargument is the register entry that would defeat the most reasons if true
(ties go to the one with music evidence); the adversarial check and the manuscript update are done by the lead, not
this feature.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is the node's "final wording" the long revised claim in `lit/C04.json` or a short form? → A: A one- or
  two-sentence form distilled from the revised claim (no new content); `lit/C04.json` is not edited by this feature.
- Q: May the node cite scout links merged in RP-050..RP-053 that still await the lead's re-review? → A: No; only
  links with `counted = True` in `claim-evidence-matrix.csv`; a pending link may be named only as "pending
  re-review" where it changes a concession.
- Q: Which counterargument is "strongest"? → A: Budget-matched single-agent parity (the claim-level counterargument in
  `lit/C04.json` and the C04 entries of `counterarguments.md`: Tran and Kiela; CoComposer in music), because if true it
  defeats R1, R2 and R3 as reasons for separate agents; it has in-domain music evidence (CoComposer).
- Q: Which experiments does the node cite? → A: It states that no X1-X7 run includes a language model and that the
  roles-vs-generalist arm (RQ04) is blocked; it may cite X4's scope (single-process, sequential; concurrent writers
  untested) as a system limit bearing on R4; exploratory provider observations are not cited as evidence.
- Q: Which edges does the node propose? → A: The provisional P3 edges, each checked against the other claims' text at
  implementation: C04 depends on C05 (critics bring tool feedback, R3), depends on C07 (transactional edits make
  parallel role edits safe, R4), is qualified by C12 (budget bounds, matched-budget wording) and C13 (critic signals
  are diagnostics); any edge that does not hold is dropped with a reason.

### Session 2026-12-03 (lead decisions at "proceed")

- Q: Where is the trace table kept? → A: `specs/rp-121-c04-argument/trace.md` (inside the feature directory, not scratch).
- Q: How does the node treat directness? → A: Round-2 rule for C04 ("direct" = mechanism tested in LLM agents or applications); the node states the music-domain gap separately.
- Q: Does the unchecked argumentation checklist block implement? → A: No; waived as a gate by the lead, left for the independent reviewer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader sees why C04 holds and how far (Priority: P1)

A reviewer of the paper opens the C04 node and sees the claim as finally worded, why the four reasons jointly
support it, its scope limits, the strongest objection with an honest rebuttal or concession, the experiments that bear
on it, and its links to other claims.

**Why this priority**: C04 is the paper's most contested claim; the node decides whether it is stated as a benefit or
as a testable hypothesis.

**Independent Test**: `docs/lab/paper/argument-nodes/C04.md` contains all six fields, at most about 250 words, and
every statement traces to a counted link (matrix row), a `counterarguments.md` entry or an X result.

**Acceptance Scenarios**:

1. **Given** the evidence features are closed (implemented, awaiting re-review), **When** the node is written,
   **Then** the claim wording follows the revised claim in `lit/C04.json` and states no benefit at matched budgets
   that the evidence does not show.
2. **Given** budget-matched single-agent parity defeats the most reasons (R1, R2 and R3 by extension), **When** the
   counterargument field is written, **Then** it is that entry, and the response concedes it or narrows the claim.
3. **Given** no X experiment includes a language model and RQ04 is blocked, **When** the experiments field is written,
   **Then** it says no experiment tests C04 and names the blocked arm, without citing provider observations as
   evidence.

### User Story 2 - The node's edges fit the combined thesis (Priority: P1)

The lead, merging nodes into `argument-map.md`, sees C04's edges stated with a relation (supports, depends on,
qualifies) and a one-clause justification, consistent with the provisional P3 dependencies.

**Independent Test**: Each edge names another claim, a relation and a reason; no circular support.

**Acceptance Scenarios**:

1. **Given** C05 (tool-grounded proposals) and C06 (bounded revision), **When** edges are written, **Then** C04-R3's
   critic-with-tools reasoning is shown as supporting or depending on them, with direction stated.

### Edge Cases

- Evidence features change R4's wording or retire it at implement time: the node follows the final `lit/C04.json`.
- Merged scout links still await re-review: the node cites only counted links, or marks pending ones as pending.
- A provisional edge does not hold: the node drops it and states why.
- Word limit pressure: qualifiers and edges are shortened before warrant or counterargument.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST be written to `docs/lab/paper/argument-nodes/C04.md` as one six-field block: final wording,
  warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments, edges (plus a
  "Check: pending (lead)" line as in the contract).
- **FR-002**: The warrant MUST be in "claim, because R1 ...; R2 ...; R3 ...; R4 ..." form and say why the four together
  entail the claim as worded.
- **FR-003**: Every factual statement MUST trace to a counted link in `claim-evidence-matrix.csv` (`counted = True`), a
  `counterarguments.md` entry or an X result; links awaiting re-review are not cited as support; repository
  experiments are not literature.
- **FR-004**: The node MUST NOT be written before RP-050..RP-053 are implemented (Phase B order).
- **FR-005**: The experiments field MUST state that X1-X7 contain no language model and that RQ04 is blocked; any X
  cited MUST be cited with its actual result and not as quality evidence.
- **FR-006**: The strongest counterargument MUST be chosen by the umbrella rule and answered or conceded.
- **FR-007**: The node MUST be about 250 words or fewer and make no music-quality claim.
- **FR-008**: The feature MUST NOT edit `argument-map.md`, the manuscript or `adversarial-review.md`; the lead merges
  and checks.
- **FR-009**: Research only: no product code, no MG IDs, no provider spend, no git writes.

### Key Entities

- **Claim node C04**: final wording, warrant, qualifiers, counterargument and response, experiments, edges, check
  status.
- **Edge**: from C04, to claim, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present in the node.
- **SC-002**: 0 untraced statements in a sentence-by-sentence audit of the node, recorded in `specs/rp-121-c04-argument/trace.md`.
- **SC-003**: Node length at most about 250 words.
- **SC-004**: Every edge has a relation and a justification; 0 circular supports.
- **SC-005**: 0 writes outside `docs/lab/paper/argument-nodes/C04.md` and this feature directory.

## Assumptions

- The `argument-nodes/` directory does not exist yet; this feature creates it.
- The adversarial check (FR-007 of the umbrella) and manuscript alignment are the lead's steps after merging.
- Final claim wording is expected to read as a hypothesis ("may", with budget-matched baselines required).
