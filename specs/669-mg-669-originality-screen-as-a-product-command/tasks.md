# Tasks: Originality screen as a product command (MG-669, R6-008)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/screen.md, quickstart.md
**Tests**: required (test-first); named tests `core.r6_screen`, `cli.r6_studio_screen`, `mcp.r6_screen`.

## Phase 1: Setup

- [X] T001 Register the three tests (failing until implemented) in tests/r6_screen.cmake (core.r6_screen, mcp.r6_screen) included from tests/CMakeLists.txt, and cli.r6_studio_screen in tests/cli/CMakeLists.txt
- [X] T002 [P] Write independent fixtures tests/fixtures/r6_screen/song.mgl, transposed.mgl (+5 semitones), unrelated.mgl and refs.json (`midigenesis.screen_references/1`, labels self/transposed/unrelated, provenance original and approved:test-fixture)

## Phase 2: Foundational (engine report, blocks all stories)

- [X] T003 [US3] Write tests/core_standalone/r6_screen_check.cpp first: always-present fields (detector name `near_literal_ngram`, version `mg-085/1`, threshold value/status, source label/provenance), identical -> hit overlap 1, +5 transposed -> hit overlap 1, unrelated -> clear, no sources -> not_screened, caller threshold -> `caller_set`, unapproved provenance / empty or duplicate label (label "1..128 bytes, unique") refused, drum tracks and lines < 7 notes not screened, deterministic dump, bundle with and without `originalityScreen`
- [X] T004 [US3] Add include/midigenesis/analysis/originality_screen.h and src/analysis/originality_screen.cpp (builder over the unchanged screenOriginality; provenance `original` | `approved:<note>`), add to src/CMakeLists.txt mg_core sources
- [X] T005 [US3] Add opt-in `originalityScreen` to BundleOptions in include/midigenesis/export/package.h and write originality_screen.json in src/export/package.cpp

## Phase 3: User Story 1 - studio screen (P1) MVP

- [X] T006 [US1] Write tests/cli/studio/screen/r6_studio_screen.cmake first: golden result (tests/fixtures/r6_screen/golden_screen.json; input sha256 values replaced by placeholders, real hashes checked separately), hit/clear/threshold 0.9 caller_set, byte-identical ws x2 + studio_core, no directory in output, negative cases exit 2/3/4/5 with ok false, no legacy alias
- [X] T007 [US1] Implement src/cli/studio_screen.cpp (handler + catalog record), register in src/cli/studio_core.h, src/cli/studio_commands.cpp, pass `references`/`threshold` in src/cli/studio_core.cpp, add the source to src/CMakeLists.txt
- [X] T008 [US1] Regenerate the studio command catalog docs if the catalog tests require it (docs/lab/reference/cli/command-catalog.md)

## Phase 4: User Story 2 - MCP score.screen (P2)

- [X] T009 [US2] Write tests/core_standalone/r6_mcp_screen_check.cpp first: hit on self, hit on +5, refusal of `scraped` and of empty references with no session change, tool listed read-only
- [X] T010 [US2] Implement `score.screen` in src/mcp/inspection_tools.cpp (references 1..64, notes up to 10000, threshold (0,1])
- [X] T011 [US2] Regenerate docs/mcp/tool-catalog.md and tests/fixtures/mcp/interop/tools.catalog.txt; update every tool-count test/doc the build reports (76 -> 77)

## Phase 5: User Story 3 - GUI export (P3)

- [X] T012 [US3] Set `originalityScreen = true` in MainWindow::exportBundleTo (src/gui/mainwindow.cpp)

## Phase 6: Polish

- [X] T013 Test-count check: `ctest -N -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` lists 3
- [X] T014 Run the named tests on agent-ninja-release; then merge main and run the full Release ctest (`--timeout 900`)
- [X] T015 Write evidence under .autonomy/evidence/MG-669/ (command, exit code, log sha256, revision)
- [X] T016 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final report

## Dependencies

Setup -> Foundational -> US1, US2 (independent of each other) -> US3 GUI line -> Polish. Core-release build/tests run in the
lead gate (B6: agents never build windows-msvc-core*).

## Parallel

T002 with T001; T006 and T009 on disjoint files once T004 exists.

## Strategy

MVP = Phase 2 + US1 (the CLI golden report); then MCP; then the GUI option.
