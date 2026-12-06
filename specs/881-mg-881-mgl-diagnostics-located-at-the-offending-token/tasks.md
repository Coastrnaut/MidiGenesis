# Tasks: MGL diagnostics located at the offending token (MG-881)

**Input**: specs/881-mg-881-mgl-diagnostics-located-at-the-offending-token/ (spec.md, plan.md, contracts/token-locator.md, data-model.md)

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-881`) and create the spec directory
- [x] T002 Generate tests/r6/mgl/diagnostics/locator-baseline.json from the current census (per code and per stage hits Q1..Q4, errors) before any product change

## Phase 2: Foundational

- [x] T003 Write tests/r6/mgl/diagnostics/locators_check.cpp (`core.r6_mgl_diag_locators`): run the census; every code (errors and warnings) and stage at least its baseline hits; every error code of the six stages except mgl.motif.too_deep has Q2 hits > 0; overall error Q2 >= 0.90; each of harmony, time, patch, arrangement, motif, semantic >= 0.80; for every text seed of those stages the same plan as JSON (toJson then loadJson) gives the same (code, path) pairs from validateSemantics as the text form; register it in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "r6_mgl_diag_locators: OK", TIMEOUT 900); expected to fail before T004..T008
- [x] T004 Add `Document::spans` and `Document::nameSpans` ("text input only; not serialized; ignored by sameAst") and `tokenSpan`, `nameSpan`, `locateAtTokens` to include/midigenesis/mgl/ast.h with definitions in src/mgl/ast_json.cpp

## Phase 3: User Story 1 - diagnostics point at the word (P1)

**Independent test**: `mg_core_tests r6_mgl_diag_quality <repo> --probe <code>` shows the offending column for each code

- [x] T005 [US1] Record spans in src/mgl/parser.cpp for every pointer of plan.md Design (tempos, meters, pickup, key, sections, harmonies incl. chords, groups, cadences, modulations, locks, themes incl. transforms and intervals, phrases incl. items, tracks incl. params (value; name in nameSpans), follow, overrides, patches incl. ops)
- [x] T006 [US1] Call `locateAtTokens` at the end of validateSemantics (src/mgl/semantic.cpp), buildTimeline (src/mgl/timeline.cpp), previewCompile (src/mgl/preview.cpp) and compile (src/mgl/compiler.cpp)
- [x] T007 [US1] Per-site rules: parameter names for `mgl.sem.unknown_param` and `mgl.sem.param_range` (src/mgl/semantic.cpp, src/mgl/arrangement.cpp); `mgl.motif.cycle` at the closing reference (src/mgl/motif.cpp); `mgl.time.before_start` at the beat (src/mgl/timeline.cpp)

## Phase 4: User Story 2 - census shows the gain, nothing else moves (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh|core\.r6_mgl_diag_locators)$"`

- [x] T008 [US2] Regenerate docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md with `mg_core_tests r6_mgl_diag_quality <repo> --write`; fix any code or stage below its baseline
- [x] T009 [US2] Run the four named tests and the MGL suites (`mgl\.|cli\.mgl_|core\.r6_mgl_`); update only locator fields of any changed golden and list each in plan.md "Golden change note"

## Phase 5: Polish

- [x] T010 Pins-manifest check for locator-baseline.json (`cmake -DREASON=... -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree: 0 changed, the file is not a pinned class); results recorded in plan.md Known issues
- [x] T011 Full Release ctest at the group end (shared with the other features of the branch) (1574/1574 after merging main bf0bdf189)

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel opportunities

None of note: T005..T007 touch the same pipeline and are verified together by the census.

## Implementation strategy

MVP is US1 (central relocation covers most codes); US2 proves the targets and that nothing else moved.
