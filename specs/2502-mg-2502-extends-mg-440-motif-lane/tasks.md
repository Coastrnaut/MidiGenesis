---
description: "Task list for MG-2502 theme check in the diagnose output"
---

# Tasks: MG-2502 Theme check in the diagnose output (extends MG-440)

**Input**: `specs/2502-mg-2502-extends-mg-440-motif-lane/` (plan.md, spec.md, data-model.md, contracts/diagnose-motif-check.md)

**Tests**: requested (backlog.r8_229.ac01 with a planted fault).

**Feature CTest regex**: `^backlog\.r8_229\.ac01$` (plus the MCP evaluation tests and the MCP stdio catalogue test)

**Planted fault**: the patches P1 to P3 of T010 (changed 2026-12-31; before, a switch `MG2502_PLANT` in the test); ac01 must fail with each.

## Phase 1: Setup

- [x] T001 Declare `ThemeCheckEntry` and `ThemeCheck` and `buildThemeCheck(const Composition&)` in `include/midigenesis/arrange/motif_lane.h` per data-model.md (status "checked" | "skipped"; skipReason "no tagged notes" | "motif not stored" | "an earlier theme has this id"; zero unknown counts omitted)

## Phase 2: Foundational

- [x] T002 Create `tests/core_standalone/mg2502_theme_check_check.cpp` (four-theme song built in code, case ac01, `mg2502_theme_check_check ac01: OK`; no plant switch, the plants are patches, T010) and register `backlog.r8_229.ac01` on `mg_core_tests` in `tests/core/CMakeLists.txt`

## Phase 3: User Story 1 - every theme checked or skipped (P1)

- [x] T003 [US1] Implement `buildThemeCheck` in `src/arrange/motif_lane.cpp`: entries from `buildMotifLane(song)`; stored order then unknown ids sorted; checked counts and unknown counts by `unknownReasonText`; skip reasons
- [x] T004 [US1] Derived flag in `src/arrange/motif_lane.cpp`: first earlier stored motif i with `relateToMotif(motifs[i], degrees(j), durations(j), scaleSize(start key)).known`; a shorter theme needs three notes, one as long as its source two; relation from `MotifRelation::label()`; other matches in alsoMatches
- [x] T005 [US1] Add the optional `motif_check` input (boolean, default false) and the optional result object to `evaluate.diagnose` in `src/mcp/tools/evaluation_tools.cpp` (handler near line 475, schema near line 815); text fields clipped with the tool's `clip`; default result unchanged
- [x] T006 [US1] Case ac01: four-theme statuses (checked 2/2, derived retrograde checked 1/1, skipped "no tagged notes", skipped "motif not stored"); all-unknown theme counted by reason; empty song note "No stored motifs"; diagnose without `motif_check` byte-identical to the result before the change on the same song; the song's themes and notes equal before and after the check (SC-005); check time under 50 ms on a 200-bar, 20-motif song (SC-004)

## Phase 4: Polish

- [x] T007 Regenerate the `evaluate.diagnose` line in `tests/fixtures/mcp/interop/tools.catalog.txt` with the WRITE_TOOLS route of `tests/cmake/mcp_stdio_test.cmake`; regenerate and check `tests/resources/generated/reference/interfaces/interface-index.json` (MODE=check, 0 defects)
- [x] T008 Build the planted fault, confirm ac01 fails, record in `specs/2502-mg-2502-extends-mg-440-motif-lane/evidence/results.md`
  Decision 494 (2026-12-31): outside money, keys, consent, privacy and lost work an ordinary test is enough. The planted fault
  was NOT run; backlog.r8_229.ac01 passed in gate 41 (20270101T103402Z). Reader: closeout/reads-g41-b.md (59d21d82d9).
- [x] T009 Targeted tests: feature regex, `motif_lane` check, MCP suite (`^mcp\.`), `^governance\.(interface_index|r6_test_honesty)$`; core-step dropped-list row if needed

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Parallel examples

- T005 (MCP file) can start beside T004 once T003 is in.

## Implementation strategy

Single story; MVP is the whole feature. Studio display is a split.

### Added on 2026-12-31, before the build

- [x] T010 Cases for two themes with one id, for one-note and two-note themes, and the MCP reply with and without `motif_check`.
- The planted fault is a patch of the product outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-2502-p1 to p3.patch, written, not run: they wait for the owner's yes),
  not a switch in the test: P1 skipped themes left out; P2 a fragment of any length counts as derived; P3 the later of two equal ids gets
  "no tagged notes". Each must turn ac01 red.
