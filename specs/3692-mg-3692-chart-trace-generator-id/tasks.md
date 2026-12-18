# Tasks: Chart tools record the catalogue generator id in the edit trace (MG-3692)

**Input**: specs/3692-mg-3692-chart-trace-generator-id/ (spec, plan, research, data-model, contracts/trace-generator.md)
**Tests**: requested by the ledger (AC-4 planted tests for write, replace and morph).

## Phase 1: Setup

- [X] T001 Register `core.trace_generator` (standalone Qt-free check, fixture dir `${MG_FIXTURE_DIR}/chart`, pass regex `trace_generator_check: OK`) in tests/catalog/CMakeLists.txt beside core.edit_trace

## Phase 2: Foundational

- [X] T002 Add `catalogueSha256(const GeneratorRegistry&)` (sha256 of `id@version;` over `list(true)` in registry order) to include/midigenesis/generators/catalog_metadata.h and src/generators/catalog_metadata.cpp; use it in src/export/package.cpp so `catalog.sha256` is unchanged (FR-009)
- [X] T003 Extend TraceRequest in include/midigenesis/mgl/edit_trace.h: a directive's optional `generator` object is copied onto the output directive, and `afterDirective` (section-relative rows {start, duration, pitch, velocity} -> directive, each row used once) assigns added and changed occurrences; in src/mgl/edit_trace.cpp stamp `generator` "strategy@version" on every occurrence of a directive with a generator, and add nothing when no directive has one (FR-008)
- [X] T004 Add a shared declaration validator in src/mgl/chart_writer.cpp: `generated` is a list of at most 64 `{strategy, notes}` objects, notes "non-empty, distinct, 1-based positions", no position in two entries, strategy "a registered, enabled catalogue strategy id" (refuse unknown, disabled, policy editors and write, replace, changes, policy, input_policy) with the caller's code prefix (`chart.write.generator` / `chart.replace.generator`)

## Phase 3: User Story 1 - chart-write declarations (P1)

**Independent test**: fully declared, partly declared and undeclared writes on funk-002 section 2.

- [X] T005 [US1] chart-write in src/mgl/chart_writer.cpp: accept `generated` (field list), validate (T004), build directives (no `write` directive when every note is declared; removals then belong to the first entry), the generator object `{strategy, strategy_version, catalogue_sha256, basis: "declared", declared_notes, traced_notes}`, and the afterDirective rows; chart and MIDI bytes unchanged
- [X] T006 [US1] tests/core_standalone/trace_generator_check.cpp `write`: full declaration (single generator directive, every occurrence stamped, removals included), partial declaration (`write` kept, declared rows under the generator), undeclared write trace byte-identical to the same request's trace before, equal source and MIDI with and without a declaration, refusals (unknown, disabled if any, `silence`, `input_policy`, out of range, duplicate, empty, 65 entries)

## Phase 4: User Story 2 - chart-replace declarations (P1)

- [X] T007 [US2] chart-replace in src/mgl/chart_writer.cpp: lane entries `{lane, notes, generated?}` and scope entries `{lane, section, notes, generated?}`; positions count the entry's notes as given; per section pass the declared notes to the write as `generated` positions of that section's request notes; keep generator directives and rename only a `write` directive to `replace`; refusals `chart.replace.generator`
- [X] T008 [US2] trace_generator_check `replace`: a fully declared scope (no `replace` directive), a lane entry over two sections (each section's trace stamps its own notes), an invalid declaration refused

## Phase 5: User Story 3 - chart-morph strategy (P2)

- [X] T009 [US3] chart-morph in src/mgl/chart_writer.cpp: the strategy directive carries `{strategy, strategy_version, catalogue_sha256, basis: "ran"}`; changes, policy and input_policy directives never do
- [X] T010 [US3] trace_generator_check `morph`: a catalogue strategy (directive and occurrences stamped), strategy plus explicit changes (only the strategy's), input policy only and explicit changes only (byte-identical to before)

## Phase 6: User Story 4 - reader compatibility (P2)

- [X] T011 [US4] trace_generator_check `reader`: the declared write trace's generator directive op is the strategy id and not a non-generator op (the MG-3691 rule), every occurrence names its directive; cross-check once by hand with MG-3691's `gen171_provenance` from ea5743f84 (gen171 for the declared write, none without), recorded in this file

## Phase 7: Polish

- [X] T012 [P] MCP input schemas: `generated` on chart-write and chart-replace entries in src/mcp/tools/mgl_tools.cpp
- [X] T013 [P] docs/cli/README.md: `generated` for chart-write and chart-replace, and the trace's generator fields
- [X] T014 Build Release and run `^core\.trace_generator$|^core\.edit_trace$|^cli\.chart_|^core\.chart_|^mcp\.` (targeted), record results here

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006; T007 after T005; T009 after T003; T011 after T006; T012-T013 any time; T014 last.
MVP: US1 (T001-T006).

## Parallel

T012 and T013 touch separate files and can run beside T007-T010.

## Notes

- T011 by-hand reader check (2026-12-18): `mg_core_tests trace_generator_check tests/fixtures/chart DUMP` wrote the
  planted write traces; MG-3691's `review_evidence.py` from ea5743f84, unchanged, gave `trace_objects` -> `join_edits`
  -> `gen171_provenance`: declared write `gen171`, generators [gv_ghost_variation], 0 post edits; undeclared write
  `none`.
- T012: the MCP surface has no chart.replace tool; chart.write's input schema carries `generated`, and the committed tool
  catalog lists it. chart-replace takes `generated` through its request file (CLI) unchanged.
- core.trace_generator output: full declaration 3 stamped (added, changed, removed), traced_notes 66 of 66 declared (unchanged
  notes count as found; only the 3 touched notes are occurrences); partial 2 stamped; lane entry over 2 written sections; morph
  ex_accent_shaping 66 of 66 stamped; strategy plus one change: 65 stamped, the change unstamped.
- T014 (2026-12-18, after merging proto 81cec3bd8): Release build clean. Targeted: core.trace_generator,
  core.edit_trace, cli.chart_*, core.chart_*, mcp.*, catalog.*, repro and package tests, cli.factory_post*,
  cli.experiment_* pass. Product guards (`agent-ninja-product`, CMake touched): 2363 of 2367 on the first run; the four
  failures were the stale tool-safety census schema hash (cli.r6_toolsafety_audit, governance.r6_role_subset_census,
  regenerated), the new `generated[].strategy` MCP string not yet listed as data-only (ai.untrusted_text_boundary,
  listed) and cli.midi_export.clips (Access is denied moving an export under load); all four pass on rerun.
- MCP: `generated` is on chart.write only; chart.morph and chart.extract schemas (derived from chart.write's) drop it, so
  their interop catalogue hashes are unchanged; chart.write's hash and tool-catalog.md row are updated.
