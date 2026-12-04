# Tasks: Plan directive realization (MG-637)

**Input**: specs/637-mg-637-plan-directive-realization/ (spec.md, plan.md, research.md, data-model.md, contracts/directives.md, quickstart.md)

**Tests**: required (constitution V, test-first). Requirement mapping in brackets.

## Phase 1: Setup

- [X] T001 Record baseline score hashes of the MGL corpus, model examples and compile/arrangement fixtures with the pre-change build into .autonomy/evidence/MG-637/hashes-before.txt (script in .autonomy/evidence/MG-637/score_hashes.py driving `midigenesis mgl compile`) [FR-010, SC-003]

## Phase 2: Foundational

- [X] T002 Declare the contract API in include/midigenesis/mgl/directives.h (applyEnergyRamp, applyVariation, developStatement with ThemeItem, directiveNoEffectDiagnostics) and add src/mgl/directives.cpp stubs to the mg_core source list in src/CMakeLists.txt [FR-006]
- [X] T003 Write the Qt-free check tests/core_standalone/mgl_directives_check.cpp and register CTest `core.mgl_directives` in tests/CMakeLists.txt; run it against the stubs and save the failing red-phase log to .autonomy/evidence/MG-637/red.log [SC-001]

## Phase 3: User Story 1 - directives heard or flagged (P1)

Goal: each directive changes the score or warns. Independent test: `core.mgl_directives` + coverage conformance.

- [X] T004 [US1] Implement applyEnergyRamp in src/mgl/directives.cpp ("velocity = clamp(round(v * (0.6+0.4e) / (0.6+0.4e0)), 1, 127)") [FR-001]
- [X] T005 [US1] Implement applyVariation in src/mgl/directives.cpp (k = round(0.5 v n), |move| <= 7, register, chord/scale tones, no same-start duplicate; drums velocity +-round(20 v)) [FR-002]
- [X] T006 [US1] Implement developStatement in src/mgl/directives.cpp for all eight DEVELOPMENT values (odd statements; SEQUENTIAL k mod 3 steps; pitches folded 0..127) [FR-003]
- [X] T007 [US1] Implement directiveNoEffectDiagnostics in src/mgl/directives.cpp (`mgl.compile.no_effect`, warning, paths per data-model.md) [FR-004, FR-005]
- [X] T008 [US1] Wire realizations and warnings into src/mgl/compiler.cpp (VARIATION after DENSITY on engine cells, DEVELOPMENT per statement before FOLLOW HARMONY, ENERGY ramp last per cell; remove the five unrealized notes from reportUnrealized) [FR-001..FR-005, FR-007, FR-011]
- [X] T009 [US1] Update construct statuses in src/mgl/coverage.cpp and conformance cases in tests/unit/test_mgl_coverage.cpp (accept `mgl.compile.no_effect` for recorded constructs; compiled cases for energy_to, variation, development values) [FR-008]
- [X] T010 [US1] Update tests/unit/test_mgl_compiler.cpp expectations (variation/development/voicing/cadences now no_effect or realized) [FR-007]

## Phase 4: User Story 2 - visible on every surface (P1)

Goal: same warning in validate, compile, lint, studio editor. Independent test: one VOICING plan through all four.

- [X] T011 [US2] Append directiveNoEffectDiagnostics in src/mgl/preview.cpp (backs `mgl validate`, studio checkPlan and MCP validate) [FR-006]
- [X] T012 [US2] Add rule `lint.directive.no_effect` to src/mgl/lint.cpp and include/midigenesis/mgl/lint.h, run only when the arrangement builds (skipped with reason otherwise) [FR-006]
- [X] T013 [P] [US2] Add a lint test for the new rule in the existing lint QtTest (tests/unit/test_mgl_lint.cpp) and update rule-list expectations [FR-006] (done in the Qt-free lint check tests/core_standalone/mgl_lint_check.cpp with fixtures tests/fixtures/mgl/lint/rules/directive_no_effect_{pos,neg}.mgl: no lint QtTest exists)
- [X] T014 [P] [US2] Add a studio editor test (tests/unit, MglEditorPanel) asserting the warning row in `mglDiagnostics`, the warnings count in the status and caret activation [FR-012] (done in tests/gui/test_mgl_editor.cpp, where the editor panel tests live)
- [X] T015 [US2] Add fixture tests/fixtures/mgl/directives/no_effect.mgl and a CLI check that `mgl validate --lint` prints both the warning and the lint finding [US2] (CTests cli.mgl_directive_no_effect and cli.mgl_directive_no_effect_lint)

## Phase 5: User Story 3 - byte-identical otherwise (P1)

- [X] T016 [US3] Update the corpus warning allow-list in tests/unit/test_mgl_corpus.cpp for CADENCE no-effect warnings (with reason) and the recorded-construct check to the new code [FR-010]
- [X] T017 [US3] Re-run the hash script into .autonomy/evidence/MG-637/hashes-after.txt and write hashes-diff.txt naming every changed score and its directive [SC-003]

## Phase 6: Polish

- [X] T018 Update the model reference text in src/mgl/examples.cpp and the SHA-256 pin in include/midigenesis/mgl/examples.h; record old/new hash [FR-009]
- [X] T019 Regenerate docs/mgl (schema, coverage matrix, model reference) and docs/catalog/fixtures.json if changed; refresh MCP interop goldens with tests/scripts/mcp_refresh_goldens.py if changed
- [X] T020 Update lint/corpus count fixtures if the new rule changes them (e.g. corpus lint counts) with reasons
- [X] T021 Build Release and windows-msvc-core-release (-j 16); run targeted plus mgl/lint/corpus/generators/catalog/mcp/gui/ux regressions; save logs to .autonomy/evidence/MG-637/ (run with -j 8 at below-normal priority per the owner rule of 2026-12-03)
- [X] T022 Write .autonomy/evidence/MG-637/README.md (source revision, commands, results, limitations: no listening evidence)

## Optional real validation (not required, not run)

- Listening comparison of ramped/varied/developed songs (human; out of scope, no fabricated listening).
- Real Claude/Qwen plans using these directives (needs provider budget; not approved).

## Dependencies

T001 -> T002 -> T003 -> T004..T007 -> T008 -> T009/T010; T011/T012 after T007; T013/T014 parallel after T011/T012; T016/T017 after T008; T018..T022 last.

## Parallel example

T013 and T014 touch different test files and can run together; T004..T006 are independent functions in one file (sequential edits).

## Implementation strategy

MVP = US1 (realizations + warnings in compile). Then surfaces (US2), then hash proof (US3), then docs and pins.

## Follow-up 2026-12-03: section TENSION and harmony CADENCE realized (research paper/code mismatch item 14)

Defect fix after the gated revision; spec.md and plan.md are left unchanged (their VOICING/CADENCE no-effect wording is
superseded for CADENCE by this note, docs/mgl/grammar.md and include/midigenesis/mgl/directives.h).

- [x] F001 Red test `core.mgl_tension_cadence` (tests/core_standalone/mgl_tension_cadence_check.cpp) with no-op stubs:
  .autonomy/evidence/MG-637/fix-tension-cadence-red.log.
- [x] F002 `applyTension`: TENSION 0.5 neutral (a section without TENSION is unchanged); velocity x (1 + 0.3 (t - 0.5));
  a seeded share 0.5 x 2|t - 0.5| of pitched ENGINE notes moves to tension tones (above 0.5) or stable tonic-triad chord
  tones (below 0.5). Measured on the MG-262 tonal tension proxy over 8 seeds (test output in the green log).
- [x] F003 `cadencePoints` / `applyCadence`: authentic, half, plagal and deceptive goals shape the cadence chord's
  melody arrival (held to the chord end) and step approach, the bass roots and the chord-part top and bottom.
- [x] F004 The CADENCE no-effect warning remains only when no section playing the harmony reaches a goal bar with a
  pitched ENGINE track; VOICING keeps its warning.
- [x] F005 Docs: docs/mgl/grammar.md, docs/mgl/README.md, coverage catalogue text (docs/mgl/coverage-matrix.md
  regenerated). docs/mgl/model-reference.md is generated from src/mgl/examples.cpp (owned by another change) and still
  says CADENCE does not change notes; flagged for the lead.
- [x] F006 Green and regression: .autonomy/evidence/MG-637/fix-tension-cadence-green.log; moved pins listed there.

## Follow-up 2026-12-03 (second): section tension on the song-engine path (research paper/code mismatch item 14)

Defect fix; spec.md and plan.md are left unchanged. The MGL -> compose request -> composeSong path reported section
TENSION as `mgl.compile.request_lossy`, so full songs from the song engine ignored it.

- [x] F007 Red test `core.song_tension` (tests/core_standalone/song_tension_check.cpp):
  .autonomy/evidence/MG-637/fix-song-tension-red.log.
- [x] F008 `applyTension` moved unchanged to src/generators/tension.cpp (`gen::applyTension`, generators/tension.h);
  the MGL compiler uses it through `using gen::applyTension` in mgl/directives.h.
- [x] F009 `gen::FormSection::tension` and `ai::PlanSection::tension` (optional; absent = neutral 0.5, byte-identical
  output). `toComposeRequest` carries MGL section TENSION (no lossy note for it); plan JSON accepts an optional section
  `tension` 0..1 (refused outside the range, serialized only when present); `requestFromPlan` carries it; `planSections`
  stores a declared value as the section's planned tension.
- [x] F010 `composeSong` applies `gen::applyTension` to each section's engine notes when the section declares a tension
  (the recurring song theme is not changed). Measured effect and per-preset limits in
  .autonomy/evidence/MG-637/fix-song-tension-green.log.
