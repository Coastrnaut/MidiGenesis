---

description: "Task list for MG-3608 audibility receipts (implemented and gated; tasks map to the built files and tests)"
---

# Tasks: Audibility receipts for low velocities (MG-3608)

**Input**: Design documents from `specs/3608-mg-3608-audibility-receipts/`

**Prerequisites**: plan.md, spec.md (gated), amendments/001.md, research.md, data-model.md, contracts/audibility.md

**Tests**: Requested by the success criteria: `analysis.audibility_*` and `cli.audibility`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register `mg_core_tests audibility_check` and the seven `analysis.audibility_<case>` tests (organ_plateau, plateau_after_window, recorded_floor, receipt_stable, new_lows, tail_window, key_cells) in tests/analysis/CMakeLists.txt, and `cli.audibility` (tests/cli/audibility.cmake, simulated render) in tests/cli/CMakeLists.txt
- [X] T002 Add src/analysis/audibility.cpp to mg_core (Qt-free) and src/cli/studio/studio_audibility.cpp to the studio CLI in src/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Define cells (`mg.audibility.cell/1`, id = sha256 of canonical JSON, closed keys, ranges: key 0..127, velocity 1..127, gate_s (0..60], bend 0..16383), cell lists (duplicates collapse) and setups (trigger = key + shift, keyswitch = last listed trigger at or before the attack) in include/midigenesis/analysis/audibility.h and src/analysis/audibility.cpp
- [X] T004 Define the rule `mg.audibility.rule/2` with the decision 110 defaults and window attack + max(gate, 0.4 s); refuse a version 1 rule file, in src/analysis/audibility.cpp
- [X] T005 Implement WAV read/write and `measure` (sample peak, pre-roll peak, rail samples, EBU R128 momentary frames of 0.4 s every 0.1 s) in src/analysis/audibility.cpp

## Phase 3: User Story 1 - Refuse unproven low velocities (P1)

- [X] T006 [US1] Implement `newLows` (below the parent minimum on the same track and written key, or a key the parent never plays) in src/analysis/audibility.cpp
- [X] T007 [US1] Implement `studio audibility check CANDIDATE --parent --setup --receipts [--cells [--overwrite]]`: proven only by a passing `wav` receipt of the exact cell with no contrary receipt; reasons name a different template, kit/FX state or REAPER version, a non-passing receipt or disagreeing receipts, in src/cli/studio/studio_audibility.cpp
- [X] T008 [US1] Test US1 AC1-AC4 in tests/analysis/audibility_check.cpp (new_lows) and tests/cli/audibility.cmake

## Phase 4: User Story 2 - Render proof cells in REAPER and receipt them (P1)

- [X] T009 [US2] Implement `studio audibility plan` (permit sha in `MG_AUDIBILITY_PERMIT`, offline, expiry later than now and at most 2 h ahead, cell list sha and count, template; identities of template, kit and mix; no lease; root never inside `build/funk-coordination`; exit 7 refusals) in src/cli/studio/studio_audibility.cpp
- [X] T010 [US2] Write tools/daw/audibility_probe.lua (refuse without matching permit or with a lease, hold lease.lock, append journal.jsonl, render each cell and repeats, write probe.wav, measurement.json and fx-state.tsv, never save the template, `stop-now` and `done.flag`)
- [X] T011 [US2] Implement `judge` and `makeReceipt` and `studio audibility receipt --root [--receipts] [--rule]` (receipts at `receipts/<first 16 hex of cell id>/<sha256 of body without created_utc>.json`, never overwritten, pins per amendment 001, schema_version 2) in src/analysis/audibility.cpp and src/cli/studio/studio_audibility.cpp
- [X] T012 [US2] Test US2 AC1-AC4 (permit and root refusals, organ plateau pass/fail/fail, rerun stability) in tests/analysis/audibility_check.cpp (organ_plateau, receipt_stable) and tests/cli/audibility.cmake

## Phase 5: User Story 3 - Never pass what was not measured (P2)

- [X] T013 [US3] Return `unavailable` for every Edge Cases condition (silence at -180 dBFS, short render, pre-roll under 0.3 s or above -60 dBFS, readback problems, REAPER version or template drift, unbound render, missing fx-state.tsv, window ending before the CC11 plateau or unknown plateau) and `fail` for full-scale samples, in src/analysis/audibility.cpp
- [X] T014 [US3] Test US3 AC1-AC2 and the decision 138 tail window in tests/analysis/audibility_check.cpp (plateau_after_window, recorded_floor, tail_window)

## Phase 6: Key cells and probe cells (FR-008 `--keys`, FR-010)

- [X] T015 [US1] Implement `studio audibility check --keys KEYS --receipts DIR [--setup]` (decisions 140 and 141: exact context mix, shift, CC7, CC11, keyswitch, optional gate_ticks within +-1 tick; pinned probe binary, rule, kit, REAPER version and mix) in src/analysis/audibility.cpp and src/cli/studio/studio_audibility.cpp
- [X] T016 [US2] Implement `studio audibility probe-cells PROBES --cells OUT` (velocities 1..127, optional control, optional length or gate_ticks; wrong length or missing note refused) in src/cli/studio/studio_audibility.cpp
- [X] T017 Test key cells and probe cells in tests/analysis/audibility_check.cpp (key_cells) and tests/cli/audibility.cmake

## Phase 7: Polish & Cross-Cutting

- [X] T018 [P] Mark the audibility commands `cli_only` in tests/cli/studio/parity/parity-map.json and document them in docs/cli/README.md (regenerated CLI reference under tests/resources/generated/reference/cli/)
- [X] T019 Confirm the analysis is Qt-free and offline (no Qt or network include in src/analysis/audibility.cpp) per FR-009
- [x] T020 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: analysis.audibility_* nos. 5444-5451, cli.audibility no. 4409 Passed) Run `analysis.audibility_*` and `cli.audibility` in the Release suite per quickstart.md
- [ ] T021 SC-005: reproduce `unavailable` for the four private calibration floor readings locally and report it (owner-side evidence; nothing committed)

## Dependencies

- T001-T005 first. US1 (T006-T008) and US2 (T009-T012) share the receipt format (T011 before T007 can prove a cell).
  US3 extends `judge`. Phase 6 builds on T007 and T011.

## Parallel Example

- T010 (Lua) in parallel with T009 and T011 (C++); T018 docs in parallel with any code task.

## Implementation Strategy

MVP: US1 + US2 (refuse unproven cells, make receipts); then US3 hardening, then key and probe cells.

## Verification (speckit-implement, 2026-12-17)

Checked against main 2a88e4b76 (code unchanged since gate 20261217T051341Z, where all seven `analysis.audibility_*`
cases and `cli.audibility` passed). T002: src/CMakeLists.txt picks up the analysis and studio sources by module glob, and
adds the probe-script pin definition to studio_audibility.cpp. T019: audibility.cpp includes only standard headers and
mg_core headers (fs, project, smf). T020 waits for the local Release run on this branch. T021 is owner-side evidence on
private files (SC-005) and is left open for the operator; nothing from those files is committed.
