# Tasks: Album hook links (MG-1879)

**Input**: spec.md, plan.md, data-model.md, contracts/album-hook-links.md. **Tests**: requested (SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Declare `AlbumHook`, `AlbumHookLinkPlace`, `AlbumHookLink`, `AlbumHookLinkReport`, `albumHookLinks` and `albumHookLinksJson` (schema `mg.album.hook_links/1`) in include/midigenesis/analysis/album_hook_links.h

## Phase 2: Foundational

- [ ] T002 Hook selection per measured song (units with at least 2 occurrences, ordering, cap 4, bible hold-out by equal unit, notes of the first statement, bars) in src/analysis/album/album_hook_links.cpp

## Phase 3: User Story 1 - links (P1)

- [ ] T003 [US1] Search each hook with `albumMotifMap` and report links for other songs with whole uses found above chance (target place = first whole use) in src/analysis/album/album_hook_links.cpp
- [ ] T004 [US1] Canonical JSON with the fixed note in src/analysis/album/album_hook_links.cpp
- [ ] T005 [US1] Planted album (song 3 quotes song 1's hook), album with none, inverted quote, bible hold-out, missing song, identical JSON in tests/album/checks/album_hook_links_check.cpp; register `album.hook_links` in tests/composer.cmake

## Phase 4: Polish

- [ ] T006 Build and run `album.hook_links`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
