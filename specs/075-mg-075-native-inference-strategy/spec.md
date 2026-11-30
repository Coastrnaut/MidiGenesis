# Feature Specification: MG-075 Native inference strategy

**Feature Branch**: `main` (spec directory `075-mg-075-native-inference-strategy`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-075 Native inference strategy: Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities. Acceptance: Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What was measured? → A: GPU via nvidia-smi; CPU composition timing; mock IPC overhead. No backend installed, so no model benchmark.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Native inference strategy (Priority: P1)

Backends are evaluated with measured numbers that distinguish real hardware, CPU fallback and mock overhead; core and GUI stay native MSVC.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Evidence: nvidia-smi CSV, bench-compose-release.json (p50 8.63 ms), bench-worker-mock-release.json (labelled mock), backend probe.

**Acceptance Scenarios**:

1. **Given** bench_tool compose 10, **When** run in Release, **Then** p50/p95 recorded

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Benchmarks MUST distinguish installed backend, mock and CPU fallback.
- **FR-002**: The chosen architecture MUST keep GUI/core native.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 measured artifacts.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
