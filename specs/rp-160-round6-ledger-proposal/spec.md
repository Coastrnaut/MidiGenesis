# Feature Specification: RP-160 Round 6 ledger proposal

**Feature Branch**: `claude/research-round6-plan-582249` (research ledger feature RP-160; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: "ledger-proposal.json: Round 6 features in exactly the same schema as .autonomy/ledger.json features, using placeholder IDs R6-001..., with phase, predecessors, scope, acceptance, and evidence expected. Include dependency order and a suggested batch plan for about 6 parallel agents on disjoint files." Owner 2026-12-03: a field per feature pointing to its eight Spec Kit prompts.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: May feature objects carry keys beyond the pending Round 5 record? → A: Yes, only the documented proposal-only keys (speckit_prompts, paper_claims, theme, experiments, evidence_expected, files, kind, cost), listed in the wrapper's warning so engineering can strip them.
- Q: How large is one feature? → A: One scoped, gate-able unit that one agent finishes in one slot with one commit; experiments are separate features from the instruments they use.
- Q: What is the root predecessor? → A: MG-643 (Round 5 integration) for the bootstrap feature R6-001; every other feature depends on R6-001 directly or transitively.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering lead appends Round 6 to the ledger (Priority: P1)

When the owner starts Round 6, the lead converts the proposal into ledger records (assigning MG IDs) the way Round 5
used `docs/round5/ledger-append.json`.

**Why this priority**: the proposal is only useful if it converts without rework.

**Independent Test**: each feature object has exactly the keys of a pending Round 5 record (id, name, phase,
predecessors, slug, spec_path, scope, acceptance, state, attempts, source_revision, started_utc, updated_utc, checks,
evidence, blocker, divergence, notes, real_validation, next_action) plus the documented proposal-only keys.

**Acceptance Scenarios**:

1. **Given** the proposal, **When** a validator compares keys with a pending Round 5 record, **Then** the only extra
   keys are the documented proposal-only keys.
2. **Given** predecessors, **When** a topological sort runs, **Then** there is no cycle and every predecessor exists
   (an R6 ID or MG-643).

---

### User Story 2 - Lead runs about 6 agents in parallel (Priority: P2)

**Independent Test**: the batch plan assigns every feature to one batch; within a batch no two features share a
declared file area, and every predecessor sits in an earlier batch.

### Edge Cases

- A feature that needs an owner cap: `blocker` names the cap; the feature can still be specified and its mock arm built.
- Research/design-only features (no C++ changes): marked so agents skip native builds per CLAUDE.md speed rules.

## Requirements *(mandatory)*

- **FR-001**: The file MUST mirror the Round 5 append wrapper (format, counts, plan, warning, features).
- **FR-002**: Each feature MUST have the pending-record keys with pending defaults, and `scope`, `acceptance`,
  `predecessors`, `phase` filled.
- **FR-003**: Each feature MUST carry proposal-only keys: `speckit_prompts` (path plus anchor `prompts.md#r6-nnn` of the feature section with eight
  anchors), `paper_claims`, `theme`, `experiments`, `evidence_expected`, `files`, `kind` (build / experiment /
  research-only), `cost` (offline / local-model / capped).
- **FR-004**: The file MUST include a batch plan for about 6 parallel agents with disjoint `files` areas per batch.
- **FR-005**: Predecessors MUST form a DAG; MG-643 is the root predecessor.
- **FR-006**: Acceptance text MUST be measurable and name the test or evidence file; no quality or listening claims.
- **FR-007**: Experiment features MUST name their preregistered entry (E-NN, with its falsifier, baselines and ablations) and count as done when the registered analysis ran and its result, including a null or contrary one, is recorded with a manifest (seeds, pinned binary sha256, compiler version) - never when the hypothesis is supported.
- **FR-008**: Features with cost `capped` or `local-model` MUST carry a `blocker` naming the owner decision, state a mock arm, and keep offline default, recorded consent and no silent provider fallback.

### Key Entities

- **Feature record**, **Batch** (index, features, rationale), **Proposal wrapper**.

## Success Criteria *(mandatory)*

- **SC-001**: a validator script reports 0 schema, DAG and batch-disjointness errors.
- **SC-002**: 100% of features reference an existing prompt file with eight skill anchors.
- **SC-003**: every inventory theme T1..T14 has at least one feature.

## Assumptions

- Research writes this proposal only; MG IDs, ledger records and product changes are engineering's after the owner starts Round 6.

- Engineering strips or keeps proposal-only keys when converting; the warning field says so.
- File areas are declared at directory or file granularity from the inventory's citations.
