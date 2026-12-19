# Tasks: Album hook links (MG-1879)

**Input**: spec.md, plan.md, data-model.md, contracts/album-hook-links.md. **Tests**: requested (SC-001..SC-003).

## Phase 1: Setup

- [x] T001 Declare `AlbumHook`, `AlbumHookLinkPlace`, `AlbumHookLink`, `AlbumHookLinkReport`, `albumHookLinks` and `albumHookLinksJson` (schema `mg.album.hook_links/1`) in include/midigenesis/analysis/album_hook_links.h

## Phase 2: Foundational

- [x] T002 Hook selection per measured song (units with at least 2 occurrences, ordering, cap 4, bible hold-out by equal unit, notes of the first statement, bars) in src/analysis/album/album_hook_links.cpp

## Phase 3: User Story 1 - links (P1)

- [x] T003 [US1] Search each hook with `albumMotifMap` and report links for other songs with whole uses found above chance (target place = first whole use) in src/analysis/album/album_hook_links.cpp
- [x] T004 [US1] Canonical JSON with the fixed note in src/analysis/album/album_hook_links.cpp
- [x] T005 [US1] Planted album (song 3 quotes song 1's hook), album with none, inverted quote, bible hold-out, missing song, identical JSON in tests/album/checks/album_hook_links_check.cpp; register `album.hook_links` in tests/composer.cmake

## Phase 4: Polish

- [x] T006 Build and run `album.hook_links`

## Tasks step (Skill tool, 2026-12-19)

Re-run through `/speckit-tasks`: FR-001..005 and SC-001..003 map to T001-T006 in the required format; the link
order and one-link-per-target clauses added to the contract by the checklist review are covered by T003 and T004 (the
code already loops source, hook, target in album order). No task added.

## Implement step (Skill tool, 2026-12-19)

Re-run through `/speckit-implement`: checklists pass (links 18/18, requirements all ticked), T001-T006 are done and
marked; no task open, so no code changed. `album.hook_links` is rerun with the group's final test run.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: album.hook_links passed.
