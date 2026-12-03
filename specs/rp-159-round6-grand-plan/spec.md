# Feature Specification: RP-159 Round 6 grand plan

**Feature Branch**: `claude/research-round6-plan-582249` (research ledger feature RP-159 in `docs/lab/round6/ledger.json`; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Owner: "Make an implementation plan for requirement engineering changes as a new round of Spec Kit features ... implement ideas and experiments from the paper, to use as evidence for the research argument. If things are discussed in the paper but missing from the software, plan to add all of it ... comprehensive and creative, following the golden principles of sound scientific research." Owner 2026-12-03: Round 5 is at 75%, start phase 2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: Who builds and who runs the Round 6 experiments? → A: Engineering builds the instruments and runs each preregistered experiment as an R6 feature, writing evidence under .autonomy/evidence and a results file; the research lead alone changes the paper.
- Q: Are paid LLM arms in scope? → A: Yes, as separate capped features: every LLM experiment has a mock dry-run arm (0 USD) that must pass first; the paid arm stays blocked until the owner sets a new cap; local Qwen arms run only with the owner's LM Studio approval for that run.
- Q: Can experiments use third-party tools or corpora that must be downloaded? → A: Only as optional arms needing explicit owner approval per download (CLAUDE.md: no automatic downloads); the default acceptance never depends on them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner decides whether to start Round 6 (Priority: P1)

The owner reads `docs/lab/round6/round6-plan.md` and sees, per theme, which paper claims and reasons it would give
evidence for, the hypothesis, what result would falsify it, the baselines and ablations, the cost class (offline 0 USD,
local model, or paid under a cap) and why it is worth building.

**Why this priority**: the round needs an owner start; the plan is the decision document.

**Independent Test**: every theme names at least one claim and reason from the inventory, a hypothesis, a falsifier,
a baseline, and a cost class; every inventory gap of type software-missing, experiment-missing or both maps to at
least one theme or is listed as deliberately excluded with a reason.

**Acceptance Scenarios**:

1. **Given** the inventory's 79 gapped reasons, **When** the owner checks coverage, **Then** each maps to a theme or
   an explicit exclusion.
2. **Given** a theme involving a provider, **When** the owner reads it, **Then** it states that no paid call runs
   without a new owner cap and that an offline or mock arm runs first.

---

### User Story 2 - Engineering lead understands order and parallelism (Priority: P2)

The lead sees phases, dependency order, which features are offline and which wait for a cap, and the batch plan
reference (the ledger proposal).

**Independent Test**: the plan lists phases in order with feature ranges and states the critical path.

**Acceptance Scenarios**:

1. **Given** the plan, **When** the lead looks for blockers, **Then** owner-gated items (spend cap, optional third-party
   reader, second machine) are listed with what runs without them.

---

### User Story 3 - Research lead routes results back to the paper (Priority: P3)

The research lead sees, per theme, which claim wording changes under a supporting, null or contrary outcome.

**Independent Test**: every theme has a "results back to the paper" line covering support, null and contrary.

### Edge Cases

- A gap whose fix belongs to the paper (text drift) is not an engineering theme; it is listed as handed to the
  research lead.
- A Round 5 feature that already closes a gap: the theme builds only on top of it and names it.
- An experiment whose software arm cannot be built offline (paid LLM arms): the plan keeps the mock dry run and the
  capped run separate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan MUST define themes, each with: claims and reasons served, hypothesis, falsifying result,
  baselines and ablations, cost class, why worth building, results back to the paper (support / null / contrary).
- **FR-002**: The plan MUST map every gapped inventory reason (79) to a theme or an explicit exclusion with reason.
- **FR-003**: The plan MUST state the golden principles as binding rules for every Round 6 feature.
- **FR-004**: The plan MUST list owner-gated items and what runs without them.
- **FR-005**: The plan MUST state honest limits: no listening, no participants, metrics are diagnostics, no quality
  claims, results of one build and machine unless the reproducibility theme extends them.
- **FR-006**: The plan MUST reference the ledger proposal (RP-160), prompts (RP-161) and preregistration (RP-162).
- **FR-007**: The plan MUST NOT change product code or engineering records, and MUST pass the quality-gate scan.

### Key Entities

- **Theme**: id, title, claims/reasons, hypothesis, falsifier, baselines/ablations, cost class, features, experiments.
- **Exclusion**: gap, reason (paper-side, out of scope, owner-gated).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of themes carry all FR-001 fields.
- **SC-002**: 79 of 79 gapped reasons are mapped (theme or exclusion).
- **SC-003**: every Round 6 feature in the ledger proposal belongs to exactly one theme.
- **SC-004**: the quality-gate scan reports no finding.

## Assumptions

- Research writes the plan only; it stays backlog until the owner starts Round 6.

- Round 5 is about 75% implemented (owner, 2026-12-03); its merged code is the baseline, credited as merged-not-gated.
- MG IDs are assigned by engineering when the owner starts Round 6; placeholder IDs R6-NNN are used.
- Paid provider runs need a new owner cap; the remaining Round 5 cap is not reused.
