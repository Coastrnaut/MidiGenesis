# Tasks: Album motif rule (MG-2599)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/motif-rule.md](contracts/motif-rule.md)

## Phase 1: Setup

- [X] T001 Register `backlog.r8_326.ac03` and `backlog.r8_326.ac04` in tests/core/CMakeLists.txt with their rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 1 - See which song leaves the album motifs out (P1)

**Independent test**: `backlog.r8_326.ac04`.

- [X] T002 [US1] The rule (FR-001, FR-002, FR-003, FR-006) in src/composer/album_metrics.cpp
- [X] T003 [US1] The option `--motifs` (FR-004) in src/cli_ws/ws_cli.cpp, with docs/cli/README.md and a check in tests/scripts/album_cli_check.cpp
- [X] T004 [US1] Planted albums in tests/core_standalone/album_motif_rule_check.cpp

## Phase 3: User Story 2 - Check the arc on the real songs (P2)

**Independent test**: `backlog.r8_326.ac03`.

- [X] T005 [US2] Quiet opener (FR-005) in tests/core_standalone/album_motif_rule_check.cpp

## Phase 4: Polish

- [X] T006 Energy inputs (FR-007), test `backlog.mg_2599.ac05_energy_inputs`, in tests/core_standalone/album_motif_rule_check.cpp
- [ ] T007 Run the album tests; report the proposed splits

## Dependencies

T001 to T007 in order; T004 and T005 share one file.
