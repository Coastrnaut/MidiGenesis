# Tasks: Studio words with glossary tooltips (MG-1707)

**Input**: plan.md, spec.md, contracts/studio-words.md, data-model.md

## Phase 1: Foundational

- [ ] T001 Add `shell::StudioWord`, `studioGlossary()` (the eight words of the contract table, in order; each definition "one sentence, ends with a full stop, no line break"), `glossaryDefinition(term)` and `glossaryTooltip(term, hint)` in include/midigenesis/shell/studio_glossary.h and src/shell/studio_glossary.cpp (Qt-free)

## Phase 2: User Story 1 - The word on a label means what the guide says (P1)

**Independent test**: `backlog.cap_0253.ac01_tooltips_match_glossary` (offscreen, offline).

- [ ] T002 [US1] Page tabs, top tabs (Studio, Panels) and the Professional button get `glossaryTooltip(...)` with their existing hints in src/gui/studio_shell.cpp
- [ ] T003 [P] [US1] Add the "## Studio words" section (`- **<word>**: <definition>`, the eight words in order) after "## Next steps" in docs/guides/quickstart.md
- [ ] T004 [US1] Offscreen test `test_glossary_tooltips::tooltipsMatchGlossary`: guide list equals the glossary (same words, same order, word-for-word definitions, nothing else); each covered tooltip begins with its definition; the existing hints are still present, in tests/gui/test_glossary_tooltips.cpp
- [ ] T005 [US1] Give test_glossary_tooltips the `MG_DOCS_DIR` compile definition and register `backlog.cap_0253.ac01_tooltips_match_glossary` in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [ ] T006 Build mg_studio_tests; run the new test, `gui.studio_pages*`/`gui.panels_tab*` tests, `docs.jargon_check`, `mg_repo_check user_guides`, and `^governance\.(interface_index|r6_test_honesty)$`; add a dropped-list row if the core filter needs it

## Dependencies

T001 -> T002 -> T004 -> T005 -> T006; T003 beside T002.

## Strategy

MVP is US1 (single acceptance criterion).
