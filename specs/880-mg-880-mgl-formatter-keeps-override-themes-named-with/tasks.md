# Tasks: MGL formatter keeps override themes named with a keyword (MG-880)

**Input**: specs/880-mg-880-mgl-formatter-keeps-override-themes-named-with/ (spec.md, plan.md, contracts/keyword-theme.md)

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-880`) and create specs/880-mg-880-mgl-formatter-keeps-override-themes-named-with/

## Phase 2: Foundational

- [x] T002 Register the program `r6_mgl_fmt_keyword_theme` and CTest `core.r6_mgl_fmt_keyword_theme` (PASS_REGULAR_EXPRESSION `r6_mgl_fmt_keyword_theme: OK`, TIMEOUT 120) in tests/core/CMakeLists.txt next to the MG-734 block

## Phase 3: User Story 1 - keyword theme formats and round-trips (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_mgl_fmt_keyword_theme$"`

- [x] T003 [US1] Write tests/r6/mgl/fmt_keyword_theme/fmt_keyword_theme_check.cpp: for every word of `mg::mgl::keywords()` build {mgl_version 1, track T with override {section A, theme word}} via `fromJson`; require formatText ok and the text to contain `THEME <word>`; parseText ok; `toJson` dumps equal (P2); format of the parsed document byte-identical (P1); JSON form formats to the same text (P4); the same for the track-level THEME; the lowercase form of one keyword; override ENGINE `BEAT` still refused with `mgl.fmt.unrepresentable`; print `r6_mgl_fmt_keyword_theme: OK keywords=<n>` (fails before T004)
- [x] T004 [US1] In src/mgl/format.cpp print the override THEME name bare (`"THEME " + *o.theme`), keeping `nameOnly` for ENGINE, PARAM and FOLLOW HARMONY

## Phase 4: User Story 2 - recorded counterexamples removed (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink)$"`

- [x] T005 [US2] Regenerate tests/r6/mgl/roundtrip/counterexamples/recorded-product.json with `mg_core_tests r6_mgl_roundtrip_properties <slot> --write`; confirm 0 keyword-theme entries remain
- [x] T006 [US2] Run the anchored ctest line of SC-004 and record the result in plan.md Known issues (or none)

## Phase 5: Polish

- [ ] T007 Run the MGL suites (`^(mgl\.|cli\.mgl_|core\.r6_mgl_)`) to show the formatter goldens are byte-identical; full Release ctest at the group end

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007. US2 depends on US1 (the fix removes the failures).

## Parallel opportunities

None worth splitting (one printer line, one test file).

## Implementation strategy

MVP is US1; US2 follows in the same change because the suite flags stale entries.

## Phase 6: Convergence

- [x] T008 Make the override ENGINE refusal probe in tests/r6/mgl/fmt_keyword_theme/fmt_keyword_theme_check.cpp fail when its JSON does not load (no silent skip) per FR-006 (partial)
