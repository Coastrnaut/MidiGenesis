# Tasks: Album loop panel (MG-1596)

## Phase 1: Foundational (Qt-free)

- [ ] T001 `albumRunRecords`, `albumLoopView`, `runAlbumOnStore` in include/midigenesis/composer/album_loop_view.h and src/composer/album_loop_view.cpp (FR-001); add the source to the mg_core source list

## Phase 2: User Story 1 (P1)

- [ ] T002 [US1] CLI `studio auto album-status --album-run N` in src/cli/studio/studio_auto.cpp (FR-002)
- [ ] T003 [US1] `AlbumLoopPanel` in src/gui/album_loop_panel.{h,cpp}: brief path, Run, worker thread with its own store connection, 250 ms refresh from stored records, curve list, decision log, fault counts, status, accessible names (FR-003..005); add to the studio sources
- [ ] T004 [US1] Offscreen test tests/gui/test_album_loop_panel.cpp: run a fixture album brief, count refreshes, compare the panel's view with `albumLoopView` read through a fresh connection (the CLI's function) and with `studio auto album-status` output when the CLI binary is available, check main unchanged; registered as `backlog.cap_0218.ac03_album_loop_panel_live` (SC-001..003)

## Phase 3: Polish

- [ ] T005 Build; run the test, the album loop tests and the studio CLI suite
