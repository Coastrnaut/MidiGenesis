# Tasks: MG-584 Information architecture

**Input**: specs/584-mg-584-information-architecture/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (test-first, constitution V): checker self-test before the catalogue; red-phase log recorded.

## Phase 1: Setup

- [X] T001 Create `docs/round4/ux/` and `.autonomy/evidence/MG-584/` directories

## Phase 2: Foundational (checker and self-test first)

- [X] T002 Write the negative self-test tests/scripts/test_ia_catalogue_check.py: builds a minimal temp repository (inventory.json with 1 menu, 2 actions, 1 dock, 1 dialog, 1 control, 1 local shortcut; tiny ux_gui_inventory stand-in via `--gui-inventory` JSON; tab tables; a plan with two `#### MG-NNN` headings) plus a valid catalogue, asserts it passes, then one mutation per rule: orphan, owner, duplicate, missing (purpose, home), home (unknown page/group/section), group, view_only (panels home, palette home, `View >` target), help (empty, >200 chars, object id), feature (unknown id), stale_md, input (missing inventory, malformed JSON); prints `ia catalogue selftest: all N defects detected`
- [X] T003 Implement scripts/ia_catalogue_check.py per contracts/ia-catalogue-format.md: inputs `--root`, `--gui-inventory` (default: run scripts/ux_gui_inventory.py --json logic in-process), tab tables parsed from src/shell/consolidation.cpp, src/shell/composer_access.cpp, src/gui/compare_dock.cpp, src/gui/role_views_host.cpp; rules orphan/owner/duplicate/missing/home/group/view_only/help/feature/stale_md/input; `--write-md` renders docs/round4/ux/ia-catalogue.md; summary line `ia catalogue: N items, M inventory ids covered, K orphans, D defects`
- [X] T004 Red phase: run the checker against an empty catalogue (`items: []`) and save the failing output to .autonomy/evidence/MG-584/red-phase.log (expect all inventory ids as ORPHAN)

## Phase 3: User Story 1 - Owner sees where everything lives (P1)

**Independent test**: checker reports 0 orphans.

- [X] T005 [US1] Write docs/round4/ux/ia-catalogue.json header: `studio_pages` (create, edit, arrange, review with keys Ctrl+1..Ctrl+4), `panels_groups` (8 groups of research.md R3), `settings_sections` (ai, audio_midi, appearance, keyboard, advanced)
- [X] T006 [US1] Catalogue docks (27) and dock tabs (40) with purpose, users, frequency, task, home, panels_group, keys, help, moved_by, covers (the View action that shows each dock; MG-399 placeholders under the merged dock)
- [X] T007 [US1] Catalogue menu commands of both shells (File, Edit, Generate, Tools, Transport, View incl. Workspaces, Panel areas, Undocked views, Roles, Text size, Help) and the 9 + 4 menus
- [X] T008 [US1] Catalogue dialogs (56 inventory dialogs plus QuickStartWizard, TakeReviewDialog, CommandPalette, ProviderHandoffDialog) and Studio pages (Compose page, Edit, Arrange, Analyze, History, header, transport) and built-but-unhosted panels (region locks, arrangement templates, timeline compare, AI overlay)
- [X] T009 [US1] Render docs/round4/ux/ia-catalogue.md with `--write-md`

## Phase 4: User Story 2 - No primary task depends on the View menu (P1)

- [X] T010 [US2] Mark primary items (create with AI/offline, edit, arrange, review proposal, save/export, transport, undo) and give each a studio, contextual or settings home; checker `view_only` passes
- [X] T011 [US2] Write docs/round4/ux/information-architecture.md: navigation model (Studio | Panels, pages, Panels tab layout and anchoring, switching invariants, start screen entry, command palette), conceptual wireframes per page, moves compared with today, rules, open owner questions

## Phase 5: User Story 3 - Every panel anchored with help (P2)

- [X] T012 [US3] Review every help text (<= 200 chars, user language, glossary terms, no object ids) and Panels group in docs/round4/ux/ia-catalogue.json

## Phase 6: User Story 4 - Checker in CTest (P2)

- [X] T013 [US4] Register `governance.ia_catalogue` (PASS_REGULAR_EXPRESSION `0 orphans, 0 defects`) and `governance.ia_catalogue_negative` in tests/CMakeLists.txt next to the governance checks
- [X] T014 [US4] Configure (existing Release tree), run `ctest --preset windows-msvc-release -R "^(governance|docs|ux)\."` with -j 6, save log to .autonomy/evidence/MG-584/ctest-release.log

## Phase 7: Polish

- [X] T015 Run docs/hygiene checks touched by new docs (docs.* tests in T014) and fix findings; scan for forbidden words
- [X] T016 Save green checker and self-test logs to .autonomy/evidence/MG-584/; scoped commit

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T009 -> T010, T011 -> T012 -> T013 -> T014 -> T015 -> T016. US1 and US2 share the
catalogue file, so they run in order; T011 (doc) can run in parallel with T012.

## Phase 8: Convergence

- [X] T017 Align the View-menu rule wording in spec.md Clarifications and contracts/ia-catalogue-format.md with the implemented check (home type panels/palette/retire or a `View >` home target fails; routes are secondary paths) per spec Clarifications Q2 (partial)
- [X] T018 Record the 96/96 Release ctest result and make the scoped MG-584 commit with evidence per tasks T014, T016 (partial)
