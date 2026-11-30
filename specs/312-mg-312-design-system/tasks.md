# Tasks: MG-312 Design system

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/design-tokens-check.md
**Tests**: required.

## Phase 1: Setup

- [X] T001 Confirm S388..S395 inform MG-312 in docs/research/sources.json; run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Write negative self-test tests/scripts/test_design_tokens.py (low-contrast text pair, low-contrast ui pair, high-contrast text below 7, missing token in one theme, pair naming unknown token, palette colour below 3:1 on canvas, palette pair too close under deutan simulation, palette length not 12, status without icon, status label not in glossary set, icon with raster image, icon with external href, icon with fixed colour, missing icon file, font size below 12, spacing not multiple of 4, controlMin below 24, motion without reducedMs 0, unknown Qt role, missing Windows mapping, stale contrast table)
- [X] T003 Implement scripts/design_tokens.py (check, report) per contracts/design-tokens-check.md
- [X] T004 Record red-phase log .autonomy/evidence/MG-312/red-phase.log

## Phase 3: User Story 1 - Readable in every theme (P1)

- [X] T005 [US1] Write docs/round3/design/tokens.json themes light, dark, high-contrast ("identical token sets"), pairs (text ≥ 4.5, large-text ≥ 3, ui ≥ 3; high-contrast text ≥ 7, ui ≥ 4.5), focus ring (FR-011), typography (≥ 12 px), spacing (multiples of 4), sizes (controlMin ≥ 24), motion (reducedMs 0)

## Phase 4: User Story 2 - Tracks told apart (P1)

- [X] T006 [US2] Add trackPalette (12 light, 12 dark; ID mod 12; patterns; FR-013) and canvas tokens to tokens.json

## Phase 5: User Story 3 - One source for Qt (P2)

- [X] T007 [US3] Add status tokens (10), Qt palette role mapping, Windows system-colour mapping and icon inventory to tokens.json
- [X] T008 [US3] Draw original icons in docs/round3/design/icons/*.svg (16x16, currentColor, title)
- [X] T009 [US3] Write docs/round3/design/design-system.md (rules, usage) and generate the contrast/palette tables with `report`

## Phase 6: Polish

- [X] T010 [P] Research notes docs/round3/research/design-system.md
- [X] T011 Register `design.tokens` and `design.tokens_negative` in tests/round3_ux.cmake
- [X] T012 (Release ctest only; native build skipped per lead speed rule 2026-11-30 for design/doc features) Native verification (ctest Release and core-only) with logs in .autonomy/evidence/MG-312/
- [X] T013 Scoped commit for MG-312

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T011 → T012 → T013; T010 parallel.

## Phase 7: Convergence

- [X] T014 Add track_style(track_id, theme) to scripts/design_tokens.py implementing colour = ID mod 12 and pattern = (ID div 12) mod 4, and a test in tests/scripts/test_design_tokens.py proving the style depends only on the stable ID (reordering tracks does not change it) per FR-005, FR-013 (partial)
