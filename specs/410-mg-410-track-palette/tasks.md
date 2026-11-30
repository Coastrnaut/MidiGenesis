# Tasks: MG-410 Track palette

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/palette-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register S427 (WCAG 2.2 Understanding 1.4.1) and add MG-410 to the informs lists of S388, S390, S391 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/track-palette.md; run `python -I scripts/research_check.py`
- [X] T002 Embed docs/round3/design/tokens.json bytes into mg_core via a configure-time generated .cpp in src/CMakeLists.txt (CMAKE_CONFIGURE_DEPENDS on the file)
- [X] T003 Register CTests `core.pianoroll_palette` (PASS `pianoroll_palette_check: OK`) and `core.pianoroll_palette_oracle` (Python, PASS `0 mismatches`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T004 Declare palette API per contracts/palette-contract.md in include/midigenesis/pianoroll/palette.h; add `noteLabel`, `labelInk`, `labelMinWidth = 24`, `labelMinRowHeight = 8` to RenderTheme in include/midigenesis/pianoroll/drawlist.h
- [X] T005 Write tests/core_standalone/pianoroll_palette_check.cpp (embedded tokens equal the file on disk; thresholds 3.0 and 15.0; reference constants; cue distinctness over all valid state combinations; same-colour tracks differ by pattern or label; label ink >= 4.5 for all palette colours, themes and context blends; custom colour accept/reject per theme with ratio; broken token documents refused; draw list contains Label layer texts with ink and dashed outline for locked notes) and `--dump` JSON; write tests/scripts/pianoroll_palette_oracle.py comparing the dump with scripts/design_tokens.py (contrast, Lab per view, min ΔE pairs, track_style for IDs 0..10000) within 1e-9
- [X] T006 Stub src/pianoroll/palette.cpp and record the failing run in .autonomy/evidence/MG-410/red-phase.log

## Phase 3: User Story 1 - stable distinguishable colours (P1)

- [X] T007 [US1] Implement token parsing (`fromTokens`, `builtin`, `embeddedTokens`; error pianoroll.tokens_malformed), colour maths (luminance, contrast, Machado matrices, CIELAB D65, ΔE76), `trackStyle`, `paletteReport` in src/pianoroll/palette.cpp

## Phase 4: User Story 2 - no state only in colour (P1)

- [X] T008 [US2] Implement `cuesFor` ("Selected->Thick; else Locked or Proposed->Dashed; else Context->Thin; else None. Text = badges ("L", "+", "x" in that order) + label, label in parentheses for Context"; "add and remove are mutually exclusive"), `labelInk`, `blend`, `makeRenderTheme` (track colour, pattern, outline cues, labels) in src/pianoroll/palette.cpp; emit Label-layer text commands in src/pianoroll/drawlist.cpp
- [X] T009 [US2] Extend tests/gui/test_layered_roll_raster.cpp with a token-themed render (pattern overlay and label pixels present; same command stream as recording backend)

## Phase 5: User Story 3 - custom colours (P2)

- [X] T010 [US3] Implement `checkCustomColor` (>= 3.0 against canvas and canvasAlt; pianoroll.color_low_contrast with ratio) and custom handling in `trackStyle` in src/pianoroll/palette.cpp

## Phase 6: Polish

- [X] T011 Release build -j 16; ctest -R "core.pianoroll_|test_layered_roll_raster|design.tokens"; core-only build and ctest; save .autonomy/evidence/MG-410/verification.log (Debug not built by the agent per owner speed rules)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T001 parallel with T002-T005.

## Implementation Strategy

MVP = US1 (token palette with verified contrast/CVD); US2 and US3 complete the acceptance in the same commit set.

## Phase 7: Convergence

- [X] T012 Expose `Rgba blend(Rgba over, Rgba under)` in include/midigenesis/pianoroll/palette.h (delegating to the draw list's `blendOver`) and assert it in tests/core_standalone/pianoroll_palette_check.cpp per contracts/palette-contract.md (partial)
