# Feature Specification: MG-2338 Close threats T01 and T20 with semantic validation (extends MG-150)

**Feature Branch**: `feat/r7-g012-privacy` (spec directory `2338-mg-2338-extends-mg-150-semantic-validation-privacy-provider-consent`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2338 Extends MG-150 Semantic validation (privacy, provider, consent or spend), rule-8
addition (R8-065, R-IDEA-6218). AC-1: implement mitigation threat t01 t20 @ threat-model-register [extension]. Test
backlog.r8_065.ac01 [fail: planted: MG-150 behaviour reverted to its passed state, so this ask fails]."

**Extends**: MG-150 (pass, semantic validation), with MG-159 (pass, transactional MGL patches) and MG-166 (pass, MGL
robustness). The threat register still lists three mitigations as planned:
- T01 (prompt text widening a plan): "MGL semantic validation of every model-authored change before it reaches the score",
  owned by MG-150.
- T20 (hostile MGL input crashes the compiler or applies a partial patch): "Transactional MGL patches" (MG-159) and "MGL
  robustness fuzzing" (MG-166).
The privacy guide therefore calls T01 and T20 open. This feature proves each mitigation on every path where a model's MGL
can reach the score, records the proof in the register, and closes both threats.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: If the audit finds a model path that skips semantic validation, does this feature add the guard? → A: Yes, when the
  guard is one call to the existing MG-150 validation before staging; anything larger is split into its own id (Notes).
- Q: Does a semantic warning (not an error) refuse a model change? → A: No; only error diagnostics refuse, as in MG-150;
  warnings travel with the proposal.
- Q: Which tests does the T20 entry cite? → A: The registered MG-159 transactional-patch tests and MG-166 robustness and
  fuzz tests as they exist in the test lists; the plan names them after reading the CMake registrations.

- Q (checked against main before the build): Does the register sentence "every model-authored change" hold? → A: Only for
  MGL. A model may also propose notes directly (`song.propose`); there is no plan to validate there, and those proposals
  pass the score and lock checks of T30. The sentence is corrected to "every model-authored MGL plan or patch".
- Q: What did the path audit find? → A: Every path uses one of two functions that already validate first; no guard is
  missing. The feature is the proof per path, the register and the guide.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No model-authored change reaches my score without semantic validation (Priority: P1)

A role model (Claude, local Qwen or a mock in tests) proposes an MGL change that names an unknown track, a key that does
not exist or an out-of-range bar. On every path a model change can take (a role task proposal, a musical tool call from a
model, the studio's MGL commands used by an agent), the change is checked by semantic validation before anything is
written to the score. An invalid change is refused with its diagnostics, and the score is unchanged.

**Why this priority**: This is the planned T01 mitigation; without it the threat stays open.

**Independent Test**: Plant one invalid model-authored change at each model entry path with a mock provider: each is
refused with a semantic diagnostic, the branch head is unchanged, and a valid control change on the same path is
accepted as a proposal.

**Acceptance Scenarios**:

1. **Given** a mock role task that returns MGL naming an unknown track, **When** its result is recorded, **Then** it is
   refused with the unknown-reference diagnostic and no candidate reaches the score.
2. **Given** a model tool call that applies a patch with contradictory constraints, **When** it runs, **Then** it is
   refused before staging and the score is unchanged.
3. **Given** a valid model change on each path, **When** it runs, **Then** it is accepted as a proposal (nothing is
   applied without the person's approval, as before).

---

### User Story 2 - Hostile MGL never crashes or half-applies (Priority: P1)

A hostile or damaged MGL document or patch (from a person or a model) never crashes the compiler and never leaves a
partly applied patch. This is what MG-159 and MG-166 built; the register must cite their tests so the threat model shows
T20 as mitigated.

**Why this priority**: The threat model is the reviewer's evidence; listing finished work as planned misreports security.

**Independent Test**: The register's T20 mitigations name registered tests; the threat-model check passes; the generated
threat model lists T01 and T20 as mitigated; a planted register that cites an unregistered test name fails the check.

**Acceptance Scenarios**:

1. **Given** the updated register, **When** the threat-model check runs, **Then** it passes and the generated threat
   model is current.
2. **Given** the privacy guide, **When** it is read, **Then** it no longer calls T01 and T20 open and names the tests.

### Edge Cases

- A model entry path that cannot reach the score (read-only analysis tools): listed in the plan as out of scope with the
  reason, not silently skipped.
- A valid change that only fails semantic validation because of a locked track: refused with the lock diagnostic (locks
  are checked as before; this feature does not change lock rules).
- Stored projects with earlier accepted changes are not re-validated or changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every path by which model-authored MGL can reach the score MUST run semantic validation (the MG-150 checks)
  before the change is staged or recorded as a candidate; the plan MUST list each path.
- **FR-002**: An invalid model-authored change MUST be refused with its diagnostics and MUST leave the score and branch
  heads unchanged.
- **FR-003**: Valid model-authored changes MUST still become proposals only (no automatic apply).
- **FR-004**: The register's T01 mitigation MUST read "MGL semantic validation of every model-authored MGL plan or patch
  before it reaches the score" (no claim about notes proposed without a plan) and MUST be marked implemented and cite the registered tests that prove FR-001..FR-003, including `backlog.r8_065.ac01`.
- **FR-005**: The register's T20 mitigations MUST be marked implemented and cite registered tests of MG-159 (transactional
  patches) and MG-166 (robustness fuzzing).
- **FR-006**: The generated threat model MUST be regenerated from the register and the threat-model check MUST pass.
- **FR-007**: The privacy guide MUST stop calling T01 and T20 open and MUST name the tests for each.
- **FR-008**: The acceptance test `backlog.r8_065.ac01` MUST fail when semantic validation is removed from any one listed
  path (planted reversion).
- **FR-009**: Tests MUST use mock providers only; no provider call; mocks MUST NOT count as real models.
- **FR-010**: Previously accepted changes in stored projects MUST NOT be re-validated, refused or rewritten.
- **FR-011**: Only error diagnostics refuse a model change; warnings travel with the proposal (as in MG-150).

### Key Entities

- **Model entry path**: a route by which a model's MGL can reach the score (role task receipt, model tool call, agent
  MGL command), with where validation happens.
- **Register mitigation**: description, status, tests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of listed model entry paths refuse the planted invalid change, with zero branch-head changes.
- **SC-002**: The threat model lists 0 open mitigations for T01 and T20.
- **SC-003**: Removing validation from any one path makes the acceptance test fail (one planted case per path).

## Assumptions

- No new MGL rule is added; the MG-150 checks are reused as they are.
- The register is engineering-owned documentation read by the threat-model check; no metric registry or CHART change.

## Notes

- Size: about 2-3 hours (path audit, one test, register and guide update). If the path audit finds a path without
  validation that needs real code changes beyond one guard call, split that path into its own id.
