# Tasks: Adherence instrument in the studio CLI and MCP (MG-668, R6-007)

**Input**: spec.md, plan.md, data-model.md, contracts/adherence-instrument.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_adherence_planted`, `mcp.r6_evaluate_adherence`, `cli.r6_studio_adherence`.

## Phase 1: Setup

- [X] T001 Register the three named tests in tests/r6_adherence.cmake (included from tests/CMakeLists.txt) and tests/cli/CMakeLists.txt; re-run `cmake --preset windows-msvc`

## Phase 2: Foundational (core report builder, blocks all stories)

- [X] T002 Declare `AdherenceTargets`, `targetsFromBriefText`, `InstrumentPlan`, `instrumentPlanFromMgl`, `adherenceInstrumentJson` and schema ids (`midigenesis.adherence_instrument/1`, `midigenesis.r6.brief_targets.v1`) in include/midigenesis/analysis/brief_adherence.h
- [X] T003 Implement the brief readers (sidecar with `stated_in_text`; brief/1 via the existing parser; validation "tempo 20..400, metre denominators 1/2/4/8/16/32, key parsable, bars >= 1" -> `adherence.brief.value`) in src/analysis/brief_adherence.cpp
- [X] T004 Implement the plan reader (declared TEMPO/METER/KEY/SECTIONs; compile with seed 1 for chord map and realised bars; errors `adherence.plan.load`/`adherence.plan.compile`) in src/analysis/brief_adherence.cpp
- [X] T005 Implement field verdicts (plan_vs_brief; score_vs_plan wrapping promptAdherence tempo/meter items and evaluateStructureAdherence section items; key from estimateKey NotesOnly only; chords per plan chord; margins actual minus requested), realised_key/shipped/declared_key, chord_fit (threshold 0.5, `uncalibrated`, not in outcome), outcome and failed_fields in src/analysis/brief_adherence.cpp

## Phase 3: User Story 3 - realised-key check and planted mismatches in core (P1)

**Goal**: planted tempo, key, section-count and chord mismatches fail on exactly their own field; the key verdict never reads the declared key or the chord map.
**Independent test**: `core.r6_adherence_planted`.

- [X] T006 [US3] Write tests/core_standalone/r6_adherence_planted_check.cpp (baseline main-01 passes every field; planted plan tempo -> plan_vs_brief.tempo margin +8 only; score tempo, transposed notes, merged sections with equal length, chord-map-only change each fail on exactly their own score_vs_plan field; chord-map-only and declared-key-only changes leave realised_key key and confidence identical; shipped present and labelled; seed 1 vs seed 2 plan chord maps equal; modal plan uses rule pitch_class_set; MIDI-like score without chords gives chords.pass null; byte-identical JSON on repeat) - fails before T002-T005
- [X] T007 [US3] Make core.r6_adherence_planted pass (fix T003-T005 until green)

## Phase 4: User Story 1 - studio command (P1)

**Goal**: `studio adherence` on both studio hosts with R6-061 envelope and exit codes.
**Independent test**: `cli.r6_studio_adherence`.

- [X] T008 [US1] Write tests/cli/studio/adherence/r6_studio_adherence.cmake (golden reports for baseline and planted cases on midigenesis_ws and midigenesis_studio_core, byte-identical; exit codes 2 `studio.usage.params`, 2 `studio.usage.song`, 3 `studio.io.plan`/`studio.io.brief`, 4 `studio.parse.brief`, 5 `studio.validation.plan`; no paths in output; `midigenesis adherence` legacy verb has no studio options) - fails before T009-T010
- [X] T009 [US1] Implement src/cli/studio_adherence.cpp (handler, params `plan` required, `brief`, `branch`; inputs file name + sha256; catalog record with closed schema, output schema, outcomes pass/fail, side effect read, examples)
- [X] T010 [US1] Forward `--plan`/`--brief`, open the song from `--score`, refuse `--score` with `--project`/`--input` (`studio.usage.song`), register the command in src/cli/studio_core.cpp, src/cli/studio_core.h, src/cli/studio_commands.cpp
- [X] T011 [US1] Write golden reports tests/fixtures/r6_adherence/*.json (-DUPDATE=1), review them by hand, list them in tests/fixtures/pins-manifest.json if the pins check requires it

## Phase 5: User Story 2 - MCP evaluate.adherence (P2)

**Goal**: optional `plan` adds `instrument`; legacy output unchanged; tool count unchanged.
**Independent test**: `mcp.r6_evaluate_adherence`.

- [X] T012 [US2] Write tests/core_standalone/r6_evaluate_adherence_check.cpp (plan only -> instrument all pass; planted tempo plan -> score_vs_plan.tempo fails with margin; brief/mgl only -> no instrument, same as before; both brief and mgl, unknown field, nothing -> refused; revision unchanged; tool count equal to the registry count before) - fails before T013
- [X] T013 [US2] Extend evaluate.adherence in src/mcp/evaluation_tools.cpp (input `plan` string <= 256 KiB, input rules, output `instrument`) and update tests/fixtures/mcp/interop/tools.catalog.txt schema hash

## Phase 6: Polish & cross-cutting

- [X] T014 [P] Write docs/lab/engineering/rounds/round6/contracts/adherence.md (per-field tolerances, margins, key rule, chord fit threshold status)
- [X] T015 [P] Add the command row to docs/lab/reference/cli/studio-cli.md and regenerate docs/lab/reference/cli/command-catalog.md (`r6_studio_catalog_check docs ... --write`)
- [X] T016 Test-count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"` gives Total Tests: 3; run them
- [X] T017 Run existing adherence and catalog suites (`core.brief_adherence`, `cli.adherence`, `core.r6_studio_catalog_schema`, `cli.r6_studio_catalog_sufficiency`, `governance.`, `docs.`) and the full Release ctest through the build token
- [X] T018 Write evidence under .autonomy/evidence/MG-668/ (command, exit code, log sha256, revision)
- [X] T019 Checklist count 0 (`grep -c "\- \[ \]" specs/668-*/checklists/*.md`); final report

## Dependencies

Setup -> Foundational -> US3 (core) -> US1 and US2 (independent of each other; disjoint files) -> Polish.
Parallel: T014/T015 [P] alongside US1/US2; T009 and T013 touch disjoint files.

## Implementation strategy

MVP = Foundational + US3 + US1 (the experiment command); US2 adds the MCP surface. No core-preset build in the slot (B6).
