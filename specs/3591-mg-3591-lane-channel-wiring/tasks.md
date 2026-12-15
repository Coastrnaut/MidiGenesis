# Tasks: 32-lane identity and channel plan wired into export, import and MCP (MG-3591)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-planned.md, quickstart.md
**Tests**: requested (SC-001..SC-004); beside the code; targeted tests only (Release).

## Phase 1: Setup

- [x] T001 Register `core.export_planned` (tests/export), `midi.import_source_routes` (tests/midi), `mcp.lane_id_fields` (tests/mcp) and `cli.export_ports` (tests/cli golden); re-run `cmake --preset` for new mg_core sources

## Phase 2: Foundational

- [x] T002 Write include/midigenesis/export/export_planned.h and src/export/export_planned.cpp: ExportOptions (`ports` >= 1 default 1; `keepSourceRoutes` default true when any lane has a source route), ExportReport (routes with laneId, index, port, channel, shared, replayed; portsUsed; shares; sourceRoutesKept; files; refusal); calls planChannels then portSongs; writes nothing on refusal (export.channels.needs_ports, export.channels.invalid); names `<name>-port<N>.mid` when more than one port is used, the plain name otherwise
- [x] T003 [P] Tests in tests/export/test_export_planned.cpp: every existing export golden byte-identical through the planned path; contract rows; ids, names, locks unchanged across ports (FR-008); every written file of the contract rows and the 32-lane fixture has no port/channel pair holding two incompatible lanes (SC-002, checked with lanesCompatible)

## Phase 3: User Story 1 - Export up to 32 lanes without clashes (P1)

- [x] T004 [US1] CLI export in src/cli/main.cpp (and its export command file): `--ports N`, `--no-source-routes`; print the report; route through exportMidiPlanned
- [x] T005 [US1] Studio export dialog in src/gui (export dialog source): "Split across files when needed" and "Keep source routes" choices; show the report; route through exportMidiPlanned
- [x] T006 [US1] MCP export in src/mcp/tools/export_tools.cpp: `ports`, `keep_source_routes` arguments; return report and file names; only under the existing export grant
- [x] T007 [P] [US1] CLI golden test cli.export_ports for the 32-lane fixture with one and two ports and a needs_ports refusal

## Phase 4: User Story 2 - Re-export with source routes (P1)

- [x] T008 [US2] In src/midi/smf.cpp / src/midi/song_open.cpp set Track::sourcePort (port meta FF 21 when present, else 0) and Track::sourceChannel (first channel event; -1 when none) on import
- [x] T009 [P] [US2] Tests in tests/midi/test_import_source_routes.cpp: synthetic multi-port file and the funk 002 / industrial 035 delivered MIDI from the proof A fixtures (read-only): replay with routes kept gives the imported canonical hash; clash → needs_ports, no file

## Phase 5: User Story 3 - MCP lane ids (P2)

- [x] T010 [US3] Use findLane (include/midigenesis/core/lanes.h) for every track field in src/mcp/tools/*_tools.cpp (arrangement, authoring, evaluation, evolution, generator, inspection, mgl, rhythm); `lane.ambiguous` listing ids for shared bare names; `lane.unknown` for unknown ids; unique names unchanged
- [x] T011 [P] [US3] Registry test tests/mcp/test_lane_id_fields.cpp: every tool with a track field accepts `id:<n>` (SC-004); ambiguous and unknown cases

## Phase 6: User Story 4 - Declare lanes for new songs (P2)

- [x] T012 [US4] Call declareLanes when a song is created from a layout (src/arrange) and when a chart project is imported (src/workspace/chart_project.cpp), keeping empty lanes, names, order and locks
- [x] T013 [P] [US4] Test the 32-lane layout with three empty lanes through save, reopen and export from CLI, studio (offscreen) and MCP (SC-003)

## Phase 7: Polish

- [x] T014 Update the CLI command catalogue and MCP schemas for the new options (regenerated, not hand-edited) and audit rows in tests/test-audit.tsv
- [x] T015 Targeted tests of quickstart, `^(governance|docs)\.`, and the touched export, midi, mcp, cli, gui areas; ask the lead to rerun `studio chart corpus` (400/400 must hold)

## Dependencies

T001 → T002 → US1, US2. US3 and US4 independent of T002. T009 needs T008.

## Parallel examples

T003, T007, T009, T011, T013 are separate test files.

## Implementation strategy

MVP: T002..T004 (CLI planned export with goldens pinned), then studio/MCP, import routes, MCP ids, lane declaration.
