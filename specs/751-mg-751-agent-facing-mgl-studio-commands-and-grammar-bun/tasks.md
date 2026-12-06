# Tasks: Agent-facing MGL studio commands and grammar bundle (MG-751)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/mgl-studio-cli.md, quickstart.md
**Tests**: requested (test-first): each story's test is written and registered before its implementation.

## Phase 1: Setup

- [X] T001 Read src/cli/studio_metric_cards.cpp (no-song row pattern), include/midigenesis/mgl/grammar_export.h, diagnostic_registry.h, grammar_fuzz.h, roundtrip_check.h, robustness.h, fixits.h and include/midigenesis/ai/provider.h (`ScriptedModelProvider`) to confirm the APIs the plan names

## Phase 2: Foundational

- [X] T002 src/cli/studio_mgl.cpp skeleton with `addMglCommands(Registry&)` (declared in src/cli/studio_core.h, called from src/cli/studio_commands.cpp), shared helpers: read `--mgl` (`studio.usage.mgl_file` when absent, `studio.io.mgl` when unreadable), rows with `songOptional = true`, side effect `read`, base revision `none`; reconfigure

## Phase 3: User Story 1 - grammar and diagnostics (P1)

**Independent test**: cli.r6_mgl_grammar, cli.r6_mgl_diagnostics_explain

- [X] T003 [P] [US1] tests/r6/mgl/cli/mgl_grammar.cmake registered as `cli.r6_mgl_grammar` in tests/cli/CMakeLists.txt: `--format ebnf` text equals docs/mgl/grammar/mgl-1.ebnf byte for byte and sha256 matches, `--format json` equals mgl-1.grammar.json, `--format yaml` exits 2, a two-step `studio run --script` (grammar then diagnostics --list) exits 0 with both steps in the manifest
- [X] T004 [P] [US1] tests/r6/mgl/cli/mgl_diagnostics.cmake registered as `cli.r6_mgl_diagnostics_explain`: `--list` codes equal the codes of docs/mgl/grammar/diagnostics.json in order; `--explain` for every listed code exits 0 with that code's entry; `mgl.sem.unknown_engine` has `fixable: true`; an unknown code exits 2 naming a nearest code; no option exits 2
- [X] T005 [US1] `mgl grammar` and `mgl diagnostics` handlers and catalog rows in src/cli/studio_mgl.cpp (plan §Design 1-2)

## Phase 4: User Story 2 - fuzz, roundtrip, validate (P1)

**Independent test**: cli.r6_mgl_fuzz_modes

- [X] T006 [US2] tests/r6/mgl/cli/mgl_fuzz_modes.cmake registered as `cli.r6_mgl_fuzz_modes`: bytes on main-01 seed 7 cases 20 equals legacy `midigenesis mgl fuzz --seed 7 --iterations 20` (cases, parsed, compiled, refused, findings); grammar and uniform at seed 3 cases 20 exit 0 with 0 crash findings and identical report_sha256 on a rerun; `--cases 0` and `--cases 5001` exit 2; roundtrip on main-01 lists P1..P5 and exits 0; roundtrip on an unparsable file exits 4; validate on fixable.mgl exits 5 with `fixes` only under `--fixes`; validate on main-01 exits 0
- [X] T007 [US2] `mgl fuzz` (plan §Design 3: "N in 1..5000, default 200"), `mgl roundtrip` (§4), `mgl validate` (§5) handlers and catalog rows in src/cli/studio_mgl.cpp

## Phase 5: User Story 3 - offline repair turn (P2)

**Independent test**: cli.r6_mgl_repair_offline

- [X] T008 [US3] tests/r6/mgl/cli/mgl_repair.cmake registered as `cli.r6_mgl_repair_offline`: fixable.mgl at `fix` and `hint` repaired; at `code` unchanged; missing-header plan repaired at `code`; a valid plan not_applicable; `--provider claude` and no `--provider` exit 7; results labelled mock with cost 0; each level's `sent` carries no field of a higher level
- [X] T009 [US3] include/midigenesis/mgl/repair_turn.h and src/mgl/repair_turn.cpp (mg_core, Qt-free): `reduceDiagnostic(d, level)`, `mechanicalRepair(text, reduced)` (rules of the spec Clarifications), `scoreRepair(before, after)`; reconfigure
- [X] T010 [US3] `mgl repair` handler and catalog row in src/cli/studio_mgl.cpp: provider check first (`studio.provider.unavailable_in_cli`), one request to a `ScriptedModelProvider` whose reply is the repairer output, reply checked and scored (plan §Design 6)

## Phase 6: User Story 4 - MCP mgl.grammar (P2)

**Independent test**: mcp.r6_mgl_grammar_tool

- [X] T011 [US4] tests/r6/mgl/cli/mcp_grammar_tool.cmake registered as `mcp.r6_mgl_grammar_tool` (tests/cli/CMakeLists.txt or the MCP test list): tools/list has `mgl.grammar` with readOnlyHint; a call without code returns the grammar JSON equal to mgl-1.grammar.json; with `mgl.sem.unknown_engine` returns the entry; an unknown code returns isError
- [X] T012 [US4] `mgl.grammar` tool in src/mcp/mgl_tools.cpp (plan §Design 8)

## Phase 7: Polish

- [X] T013 docs/mgl/README.md: a "Grammar bundle" section pointing to docs/mgl/grammar/ and to `studio mgl grammar|diagnostics` and the MCP tool
- [X] T014 Regenerate the command catalog (`mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write`), the studio action audit and docs/mcp/tool-catalog.md plus any MCP tool goldens (`cmake -DCLASS=mcp -P cmake/goldens_update.cmake`); contract copy docs/lab/engineering/rounds/round6/contracts/mgl-studio-cli.md
- [ ] T015 Build, run the five tests and `^(governance|docs)\.`; evidence under .autonomy/evidence/MG-751/

## Dependencies

T001 -> T002 -> (T003, T004 -> T005) -> (T006 -> T007) -> (T008 -> T009 -> T010) -> (T011 -> T012) -> T013 -> T014 -> T015.
US1 and US2 depend only on T002; US3 on T002 and MG-750; US4 is independent of the studio file.

## Parallel examples

T003 and T004 (separate test scripts); T011 alongside any studio task (different files).

## Implementation strategy

MVP = US1 (grammar and diagnostics). Then US2, US3, US4; catalogs regenerated once at the end.
