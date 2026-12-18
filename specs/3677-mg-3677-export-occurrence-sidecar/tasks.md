# Tasks: Export occurrence sidecar with lineage-stable logical ids (MG-3677)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/occurrences.md
**Tests**: requested by the acceptance (planted lineage fixture, byte-identical runs).

## Phase 1: Setup

- [x] T001 Header include/midigenesis/mgl/occurrences.h: kOccurrencesSchema "mg.export.occurrences/1", kOccurrencesJoinSchema "mg.occurrences.join/1", `sidecar(chartText, dialect, options, lineage)` and `join(trace, before, after)` returning Result<Json>

## Phase 2: Foundational

- [x] T002 src/mgl/occurrences.cpp: SMF message walk per track giving note-on and note-off ids "t<track>.m<message>" (paired first-in first-out per channel and pitch; "" when unterminated), zipped with midi::noteEvents in note-on order
- [x] T003 src/mgl/occurrences.cpp: rows per lane: score notes (toComposition with traces) and file notes grouped by (onset, pitch) and paired by rank; source span from the placement's statement lines; rows ordered by (track, note-on index)

## Phase 3: User Story 1 - one identity record per note (P1)

- [x] T004 [US1] src/mgl/occurrences.cpp: logical id "L" + 16 hex of sha256(root chart sha256 \x1f occurrence key), null with origin "untraced" when no key; sidecar header (midi_sha256, chart_sha256, dialect, timing_rules, id_scheme, lineage null, counts)
- [x] T005 [US1] src/cli/main.cpp: midi-export `--occurrences FILE` (usage error with --reader-check); MIDI bytes unchanged without it
- [x] T006 [P] [US1] tests/core_standalone/occurrences_check.cpp (`core.occurrence_sidecar`, registered in tests/catalog/CMakeLists.txt): every note once, unique ids, midi_sha256 matches, two runs byte-identical, empty chart

## Phase 4: User Story 2 - lineage (P1)

- [x] T007 [US2] src/mgl/occurrences.cpp: lineage from a previous sidecar and trace files (bare trace, `edit_trace`, `scopes[].edit_trace`): inherit along changed, reverted and trimmed occurrences; keep unchanged events ids not consumed; new otherwise; refusals occurrences.lineage_missing and occurrences.lineage_duplicate
- [x] T008 [US2] src/cli/main.cpp: `--lineage-sidecar` and `--lineage-trace` (both or neither); nothing written on refusal
- [x] T009 [US2] tests/core_standalone/occurrences_check.cpp: planted lineage (re-pitch, move, trim, add, remove, remove-then-add at one place) and the refusals

## Phase 5: User Story 3 - join (P2)

- [x] T010 [US3] src/mgl/occurrences.cpp + src/cli/main.cpp: `midigenesis occurrences join --trace T --before A --after B [--out F]` (mg.occurrences.join/1)
- [x] T011 [US3] tests/cli/midi_export_occurrences.cmake (`cli.midi_export_occurrences` in tests/cli/CMakeLists.txt): export, chart-morph re-pitch with its result kept, lineage export, join, repeat byte-identical, MIDI unchanged without the option, usage and refusal exits

## Phase 6: User Story 4 - trace markers (P2, MG-3649 amendment 001)

- [x] T012 [US4] src/mgl/edit_trace.cpp: `matcher` {schema mg.edit.pair/1, mode index | events-pair} and `id_scheme` {schema mg.occurrence.id/1, logical null}; MCP output schema in src/mcp/tools/mgl_tools.cpp if it lists trace fields; catalogue golden if it changes
- [x] T013 [US4] tests/core_standalone/edit_trace_check.cpp and tests/cli/chart_edit_trace.cmake: the two markers on morph and write traces

## Phase 7: Polish

- [x] T014 [P] docs/cli/README.md: sidecar, lineage and join section; trace marker fields; test-honesty reason for the new driver
- [x] T015 Reconfigure, build Release, run `^core\.occurrence_sidecar$|^cli\.midi_export_occurrences$|^core\.edit_trace$|^cli\.chart_edit_trace$|^cli\.chart_|^mcp\.` and the product guards

## Dependencies

T001 → T002 → T003 → T004 → T005/T006; T007 → T008/T009; T010 → T011; T012 → T013 any time after T001; T014 any time; T015 last.
MVP: US1 (T001-T006). Parallel: T006, T012 and T014 touch different files.

## Analyze (17 Dec)

16 of 16 requirements map to tasks; no critical, high or medium findings. Low: Qt-free and offline are covered by the
module's place in mg_core and the product guards (T015); the derived-note span is one line named `derived_line`
(implement: the chart records no line for a derivation, so derived notes carry their root's span); T012 touches the MCP schema only if it lists trace fields.

## Converge (17 Dec)

Every FR is built: sidecar rows (FR-001..004), logical ids never from pitch or time (FR-005), lineage inheritance with
missing and duplicate refusals that write nothing (FR-006..009), the open matcher and id_scheme markers on every trace
(FR-010, MG-3649 amendment 001) and the join (FR-011). Implement refinements, recorded in spec and data model: new ids
under a lineage are rooted at the chart and the trace, so a removed and re-added note gets a fresh id; derived notes carry
their root's span; counts add `untraced`; join rows add the trace's lane and section. The MCP edit_trace schema is a plain
object, so it is unchanged. No new tasks.

T015 (17 Dec, after merging proto 2ee547874): Release build clean. Targeted: core.occurrence_sidecar, cli.midi_export_occurrences,
core.edit_trace, cli.chart_edit_trace, cli.chart_write/morph, cli.midi_export*, mcp.* all pass (52/52). Product guards:
the failures come from proto (factory_ask/envelope: module edges ai->orchestration, architecture factory_host.cpp,
ia catalogue factory_ask_view.cpp, studio audit envelope rows unmapped, test_credentials, ux.capability_map x2) except
the audit row `midigenesis occurrences join`, now mapped in coverage-map.json; the generated audit is regenerated once
the envelope commands are mapped.
