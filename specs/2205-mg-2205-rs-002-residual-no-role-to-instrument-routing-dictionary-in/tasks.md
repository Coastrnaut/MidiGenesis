# Tasks: Role-to-instrument routing dictionary at MIDI export (MG-2205)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/routing-cli.md](contracts/routing-cli.md)
**Tests**: requested by the ledger (`backlog.cap_0564.ac01_role_to_instrument_routing_dictionary`).

## Phase 1: Setup

- [X] T001 Add src/export/routing.cpp to the mg_core sources (src/CMakeLists.txt) and declare the API in include/midigenesis/export/routing.h

## Phase 2: Foundational

- [X] T002 Implement in src/export/routing.cpp: `routingFromSong` (one entry per role, first track's channel and program, GM name or "Drum kit"), `routingToJson`, `routingFromJson` ("channel: integer 1..16", "program: integer 1..128", "instrument: 1..80 characters, no control characters", unique known roles, no unknown keys; errors export.routing.invalid), `applyRouting` (export.routing.missing_role; list of changed tracks), `routingMoves` (lanes the plan moved off their dictionary channel)

## Phase 3: User Story 1 - Get a routing map and export through it (P1)

**Independent test**: `backlog.cap_0564.ac01_role_to_instrument_routing_dictionary`.

- [X] T003 [P] [US1] Core test case `routing_dictionary` in tests/core (generated map, edits applied to every track of a role, each refusal, untouched song)
- [X] T004 [US1] `--routing FILE` on `export FILE --out` in src/cli/main.cpp: write when missing (never rewrite), read when present, apply, refuse export.routing.moved, report lines; option list and usage line
- [X] T005 [US1] CLI acceptance driver tests/cli/routing/routing_dictionary.cmake and its registration: export without the option equals export with a fresh file (byte compare), an edited role lands in the MIDI file (read back with `midigenesis inspect` or the core reader), refusals leave the folder and file unchanged, bytes without the option match a plain export
- [X] T006 [P] [US1] Document the option in docs/cli/README.md

## Phase 4: Polish

- [X] T007 Regenerate the interface index; honesty reasons for a new PASS_REGULAR_EXPRESSION driver; run governance.interface_index and governance.r6_test_honesty and the CLI help goldens
- [X] T008 Planted fail checks of quickstart.md, recorded there

## Dependencies

T001 → T002 → T003, T004 → T005 → T007, T008. T006 any time.

## Implementation strategy

One story; the whole feature is the MVP.

## Implementation notes (2026-12-21)

- T001: src modules are collected by a glob (CONFIGURE_DEPENDS), so no src/CMakeLists.txt edit was needed; a reconfigure
  picks routing.cpp up.
- T002: the reader is `routingFromText` (text in, the same rules as listed).
- T003: the core check lives in tests/core_standalone/routing_dictionary_check.cpp (test `core.routing_dictionary`,
  registered in tests/arrangement.cmake beside the other export checks).
- T005: the driver is tests/cli/routing_dictionary.cmake (test
  `backlog.cap_0564.ac01_role_to_instrument_routing_dictionary`, registered after cli.export_ports); MIDI is read back
  with `mg_core_tests routing_dictionary_check --dump-midi`.
