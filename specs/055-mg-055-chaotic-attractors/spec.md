# Feature Specification: MG-055 Chaotic attractors

**Feature Branch**: `main` (spec directory `055-mg-055-chaotic-attractors`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-055 Chaotic attractors: Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters. Acceptance: Finite trajectories, reproducible reference tolerances and safe note mapping."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Integrator and bounds? → A: Classic RK4; dt in (0, 0.05]; ≤ 1e6 steps; parameters finite and |v| ≤ 1000; divergence refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chaotic attractors and maps (Priority: P1)

Lorenz/Rossler (RK4) and logistic/tent/Henon maps produce finite reproducible trajectories mapped safely to scale pitches.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Lorenz 1000 steps and Rossler 2000 steps within 1e-6 of the independent Python oracle; logistic/Henon within 1e-9; unstable dt and budgets refused.

**Acceptance Scenarios**:

1. **Given** Lorenz σ=10 ρ=28 β=8/3, **When** 1000 RK4 steps, **Then** final point matches oracle to 1e-6

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Trajectories MUST be finite and reproducible to stated tolerances.
- **FR-002**: Unsafe parameters MUST be refused.
- **FR-003**: Note mapping MUST stay in scale and range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 oracle comparisons pass.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
