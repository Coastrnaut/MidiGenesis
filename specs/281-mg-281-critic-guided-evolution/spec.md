# Feature Specification: MG-281 Critic-guided evolution

**Feature Branch**: `worktree-agent-a1d3e992cc6fb61ad` (spec directory `281-mg-281-critic-guided-evolution`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-281 Critic-guided evolution: Convert structured Claude critique to localized candidate operators, compare to random mutation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Ablation with equal budgets; real provider results separately. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: How are bar numbers in a finding counted? → A: 0-based start bar and a bar count, matching the mutation catalog's target; a region past the last bar of the piece is `bad_region`. Provider prompts that use 1-based bars must convert before submitting the JSON.
- Q: Which mutation family serves each critique area? → A: melody → motif, rhythm → rhythm, harmony → harmony, arrangement → arrangement, expression → expression; for a named non-pitched (drum) track, pitched-only mutations are dropped and the finding is `no_operator` if none remain.
- Q: What counts toward the equal budget? → A: proposals. Each proposal (applied or refused by the operator) consumes one unit in both arms; the fitness is evaluated once per applied proposal. The report lists proposals and evaluations per arm.
- Q: How are wins, ties and losses defined? → A: per seed, guided improvement minus random improvement; |difference| <= 1e-9 is a tie. No significance test is claimed for the synthetic ablation; the preregistered statistics (MG-145) apply only to the owner-run study.
- Q: Where do real provider results go and what is stored about them? → A: only a critique with source "model" fills the separate real-provider section, with provider and model names; critique text is kept, no credentials, prompts or endpoints are stored. No provider call happens in this feature, so this run reports the real-provider section as "not run".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn a critique into targeted edits (Priority: P1)

A producer receives a structured critique of a piece: a list of findings, each naming a part (track or all
tracks), a bar range, a musical area (melody, rhythm, harmony, arrangement, expression), a severity and a short
explanation. The critique may come from the offline metric critic, from a test double, or from Claude when the
owner has enabled it. The system turns every usable finding into a localized candidate operator: the bar range
and track it may touch and the catalog mutations that fit its musical area. Findings that cannot be used (bars
outside the piece, a locked track, an unknown area, no fitting mutation) are kept in the report with a reason
instead of being silently dropped.

**Why this priority**: Converting free-form critique into bounded, lock-respecting edits is the core of the
feature; the comparison in Story 2 is meaningless without it.

**Independent Test**: a critique with one usable finding per area and one finding of each unusable kind yields
exactly the expected operators (regions, operator families) and the expected rejection reasons.

**Acceptance Scenarios**:

1. **Given** a finding "melody, lead track, bars 5-6, severity 0.8", **When** converted, **Then** one operator targets the lead track, bars 5-6, with melodic (motif) mutations only and weight 0.8.
2. **Given** a finding on a locked track or bars past the end of the piece, **Then** it is rejected with reason `locked` or `bad_region` and no operator is produced.
3. **Given** critique JSON that breaks the schema (missing fields, severity outside 0..1, more than 64 findings, unknown source), **Then** parsing fails with `critique.invalid` and nothing is converted.

---

### User Story 2 - Compare critic-guided search with random mutation on an equal budget (Priority: P1)

A researcher wants to know whether following the critique helps. They run an ablation: from the same start
piece, with the same fitness function, the same seeds and exactly the same number of proposals, one arm draws
mutations from the critique's localized operators (weighted by severity) and the other draws uniformly from the
whole mutation catalog over the whole piece. Both arms keep a proposal only when the fitness rises. The report
lists, per seed, the start fitness, the final fitness and the improvement of each arm, plus means and the
guided arm's wins, ties and losses. The fitness is a metric or critic score and the report says so; it is never
presented as musical quality.

**Why this priority**: The acceptance criterion of the feature is this ablation with equal budgets.

**Independent Test**: on a fixture where the fitness only depends on the bars the critique points at, the guided
arm improves more than the random arm on average over 8 seeds, both arms use exactly the same number of
proposals, and repeated runs are identical.

**Acceptance Scenarios**:

1. **Given** any ablation, **Then** both arms report the same proposal count for every seed.
2. **Given** the same configuration twice, **Then** the reports are identical.
3. **Given** every arm's result, **Then** locked notes, chords and tracks are unchanged and the piece validates.

---

### User Story 3 - Keep real provider results separate (Priority: P2)

The project owner may later run the ablation with a critique produced by Claude. Results obtained with a real
model must never be mixed with offline or test-double results, and test doubles must never be reported as real
models.

**Acceptance Scenarios**:

1. **Given** an offline or mock critique, **Then** the report section for real provider results states "not run" with the reason (consent, credentials and budget required) and the mock source is labelled as a protocol test.
2. **Given** a critique whose source is "model", **Then** its results are reported in the real-provider section only, together with provider and model names.

### Edge Cases

- A critique with no usable finding: the guided arm has nothing to draw from; the ablation reports `critic.no_operators` instead of running an unfair comparison.
- Every proposal of an operator refused (for example everything in its region locked): refusals count against the budget and are logged.
- A finding with track -1 covers every unlocked track in its bars (automatic track choice by seed).
- Overlapping findings are kept as separate operators; their weights add up in the draw.
- Cancellation before or during a run stops with stop reason "cancelled"; the ablation reports `critic.cancelled`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST accept a structured critique (schema `midigenesis.critique`, version 1) with source (offline, mock or model), optional provider and model names, and 0..64 findings; each finding has an id, an area (melody, rhythm, harmony, arrangement, expression), a track index or -1, a 0-based start bar, a bar count >= 1, a severity in [0, 1], an optional registered metric id and a text of at most 500 characters. Invalid input MUST fail with `critique.invalid` and name the first problem.
- **FR-002**: The system MUST publish the critique JSON schema so a provider's structured output can be requested in exactly this shape.
- **FR-003**: The system MUST convert each finding to a localized operator (target region and the catalog mutations of the matching family that fit the target) or a rejection with one reason: `bad_region`, `locked`, `no_operator`, `zero_severity`.
- **FR-004**: The system MUST offer an offline critic that derives findings deterministically from the existing per-bar and per-track metric localization of chosen registered metrics (flagged slices become findings, the flag confidence becomes the severity).
- **FR-005**: Critic-guided search MUST draw one finding per proposal with probability proportional to severity, then one of its mutations uniformly, apply it to a copy inside the finding's region and keep it only when the fitness rises by more than 1e-12.
- **FR-006**: The random-mutation baseline MUST use the same loop, budget, seed, start piece and fitness, drawing uniformly from the whole catalog with an automatic whole-piece target.
- **FR-007**: The ablation MUST run both arms for every listed seed with the same proposal budget and report per seed and in summary: start, final and improvement per arm, proposals and accepted counts, mean improvement per arm, guided wins/ties/losses (tie within 1e-9), the fitness label, the critique source and a statement that the fitness is not a measure of musical quality.
- **FR-008**: Real provider results MUST be reported separately: only a critique with source "model" fills the real-provider section; otherwise the section states "not run" with its reason. Mock critiques are labelled as protocol tests.
- **FR-009**: Every returned piece MUST keep locked notes, chords, tracks and sections unchanged and pass validation.
- **FR-010**: Errors: `critique.invalid`, `critic.bad_config` (budget outside 1..100 000, no seeds, more than 64 seeds, no fitness), `critic.no_operators`, `critic.cancelled`.
- **FR-011**: Deterministic per seed; no time measurement in results; no network and no GUI toolkit in this code; existing evolution, mutation and refinement behaviour unchanged.

### Key Entities

- **Critique** and **Finding** (input), **LocalizedOperator** and **Rejection** (conversion), **SearchRun** (one arm, one seed), **AblationReport** (both arms, all seeds, provider separation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of ablation rows have equal proposal counts in both arms.
- **SC-002**: On the reference fixture, the guided arm's mean improvement over 8 seeds exceeds the random arm's.
- **SC-003**: 100% of returned pieces keep locked material unchanged and validate.
- **SC-004**: Every malformed critique case is rejected with `critique.invalid`; every unusable finding is reported with its reason.
- **SC-005**: Two identical runs produce byte-identical reports; mock critiques never appear as real-model results.

## Non-Goals

- No claim that critic-guided pieces sound better; the comparison is on the supplied fitness only.
- No provider call is made by this feature; a real Claude critique is supplied as JSON by the owner-enabled orchestration path. Real-provider ablation results are not produced in this run.
- No change to the round-1 evolution loop, the mutation catalog or local refinement.

## Assumptions

- The mutation catalog (MG-277) and metric localization (MG-272) are the move set and the offline critic's evidence.
- Proposal count is the budget unit: each proposal costs at most one fitness evaluation in both arms.
