# Tasks: MG-605 Panel reference

**Input**: Design documents from `specs/605-mg-605-panel-reference/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/panel-reference-format.md, quickstart.md

**Tests**: Required (constitution V, test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Create the evidence folder .autonomy/evidence/MG-605/ and note the source revision in .autonomy/evidence/MG-605/revision.txt

## Phase 2: Foundational (tests first)

- [X] T002 Write the negative self-test tests/scripts/test_panel_reference.py (unittest on a temp root holding a copy of docs/round4/ux/ia-catalogue.json and a rendered reference): cases for undocumented, extra, duplicate_anchor, field, stale, input (missing file, bad JSON, unknown panels group, unknown frequency), a clean pass, determinism (two renders equal) and the anchor rule (`ref-` + lower-case id, runs of non-[a-z0-9] become one `-`, trimmed); prints "panel reference selftest: all N defects detected"
- [X] T003 Register CTest `docs.panel_reference` (pass regex "panel reference: [0-9]+ entries, [0-9]+ groups, 0 defects") and `docs.panel_reference_negative` (pass regex "panel reference selftest: all [0-9]+ defects detected") in tests/CMakeLists.txt next to the round3 guide checks
- [X] T004 Write a stub scripts/panel_reference.py that only loads the catalogue and reports every documented item as undocumented; run checker and self-test and save the red-phase log to .autonomy/evidence/MG-605/red-phase.log

## Phase 3: User Story 1 - Look up a panel (P1)

**Goal**: one complete entry per documented item. **Independent test**: every documented id has its anchor and nine labels.

- [X] T005 [US1] Implement catalogue validation (input defects per data-model.md: text fields non-empty, kind known, frequency in every_session|sometimes|rare, home.type in studio|contextual|settings|panels|palette|retire, panels_group null or listed, studio target a listed page, settings target a listed section) in scripts/panel_reference.py
- [X] T006 [US1] Implement the anchor rule, home-in-words ("On the Studio tab"), Panels group wording ("Not anchored in the Panels tab"), "When you need it" from frequency/task/users/primary, Markdown escaping of `|` and line breaks, and the entry renderer in scripts/panel_reference.py
- [X] T007 [US1] Implement section assignment and fixed section order (Start, Create, Edit, Arrange, Review, Header, Panels tab only, Settings window, Command palette only, Retired; empty section prints "None.") in scripts/panel_reference.py

## Phase 4: User Story 2 - Never out of date (P1)

**Goal**: named defects for undocumented, extra, duplicate_anchor, field, stale. **Independent test**: self-test seeds each.

- [X] T008 [US2] Implement the check: parse anchors and per-entry labels from the committed file, compare against the render (undocumented, extra, duplicate_anchor, field), every Panels-group member link resolves to an anchor in the file (reported as undocumented otherwise; SC-004), then the byte comparison (stale with first differing line), summary line and exit code in scripts/panel_reference.py
- [X] T009 [US2] Implement `--write` (refuses to write when input defects exist; LF line endings) in scripts/panel_reference.py

## Phase 5: User Story 3 - Browse by page and group (P2)

- [X] T010 [US3] Render the header note, the Studio pages table and the Panels tab table (catalogue group order, purpose, member links to anchors) in scripts/panel_reference.py

## Phase 6: Polish

- [X] T011 Generate docs/round4/panel-reference.md with `python -I scripts/panel_reference.py --write` and link it from docs/round4/ux/information-architecture.md (one line in the single-source paragraph)
- [X] T012 Run the checker, the self-test, a second `--write` (no diff), `ctest --preset windows-msvc-release -R "^(governance|docs)\."` after configure; save green logs in .autonomy/evidence/MG-605/
- [X] T013 Commit the scoped feature (spec dir, script, self-test, CTest lines, generated doc, evidence)

## Dependencies

T001 → T002..T004 (red) → T005..T007 → T008, T009 → T010 → T011 → T012 → T013. US3 rendering shares the script with US1 so it runs after it.

## Parallel opportunities

T002 and T003 touch different files ([P]-eligible) but are small; run sequentially.

## Implementation strategy

MVP: US1 + US2 (entries and freshness check), then the overview tables.
