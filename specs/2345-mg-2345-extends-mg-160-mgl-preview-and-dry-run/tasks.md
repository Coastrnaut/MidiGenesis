# Tasks: plan preview shows each section's phrase expansion (MG-2345, extends MG-160)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/inspect-phrase-expansion.md

**Feature CTest regex**: `^(backlog\.r8_072\.ac0[12]|mgl\.fix_preview|cli\.mgl_fix_preview|core\.r6_mgl_version_corpus)$`;
touched areas: `mgl\..*`, `cli\.mgl.*`, `core\.mgl_.*` and `ctest --preset agent-ninja-product` (tests/ CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: nested phrases listed as one item even when untransformed → case nested fails (no depth 1 items).
- F2: rests skipped → case flat fails (3 items instead of 4).
- F3: the item cap applied to `total` as well → case long fails ("32 of 32" instead of "32 of 180").
- F4 (AC-2): the `mgl.sem.unknown_engine` fixer removed from `fixedCodes()` → `backlog.r8_072.ac02` fails.

## Phase 1: Setup

- [ ] T001 Create tests/mgl/phrase_expansion_check.cpp (mg_core; prints "phrase_expansion_check: OK") and register it in
  tests/mgl/CMakeLists.txt as `backlog.r8_072.ac01` (with the MG_MGL_FX and version corpus paths as arguments,
  TIMEOUT 300); add mode `engine` to tests/mgl/fix_preview_check.cpp (runs only `notesBeforeAndAfter()`, no argument =
  all as today) and register `backlog.r8_072.ac02` as `fix_preview_check engine`

## Phase 2: Foundational

- [ ] T002 Add `PhraseExpansionItem` ("ref or rest; transforms as describeTransform labels; start in whole notes; depth 0
  direct; via = nested phrase name") and `expandPhrase(doc, resolution, phrase, cap, &total)` to
  include/midigenesis/mgl/motif.h and src/mgl/motif.cpp; nested phrases unroll only when the reference has no transforms;
  starts from the lengths of the resolved (transformed) material

## Phase 3: User Story 1 - phrase expansion in the preview (P1)

- [ ] T003 [US1] Add `PhraseExpansion {section, track, phrase, items, total}`, `PreviewReport::phraseExpansions`,
  `phraseExpansionsMore` and the caps `kPreviewPhraseItems = 32`, `kPreviewPhraseLists = 64` to
  include/midigenesis/mgl/preview.h; fill them in src/mgl/preview.cpp `previewCompileImpl` after the motif stage, for each
  cell (cell theme, else track theme) naming a phrase, sections then tracks in plan order
- [ ] T004 [US1] Write `phrase_expansion` and `phrase_expansion_more` in src/cli/mgl_cli.cpp `previewJson` only when
  non-empty / > 0, as contracts/inspect-phrase-expansion.md shows
- [ ] T005 [US1] Cases in tests/mgl/phrase_expansion_check.cpp: flat (A; A invert(D5); rest 1/4; B with starts), nested
  (untransformed nested phrase unrolled, depth 1, via), nested_transformed (one item with transforms), long (32 of 180),
  two_sections (listed twice), theme_only (no list), unresolved (cycle: no list, diagnostic kept), lists_cap (70 cells:
  64 lists and more = 6), corpus (every version-corpus plan without phrase cells: no list, no JSON key)

## Phase 4: User Story 2 - engine fix preview (P2, existing)

- [ ] T006 [US2] Confirm `backlog.r8_072.ac02` passes on main with no product change; record the planted fault F4

## Phase 5: Polish

- [ ] T007 Run planted faults F1-F4, record and revert
- [ ] T008 Run the feature regex, touched areas and the product preset through the test token

## Dependencies

T001-T002 first; T003-T005 in order; T006 independent of US1; T007-T008 last.

## Implementation strategy

US1 is the new work and MVP; US2 is only a test name over existing behaviour.
