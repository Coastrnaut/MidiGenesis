# Tasks: Album loop panel (MG-1596)

## Phase 1: Foundational (Qt-free)

- [X] T001 `albumRunRecords`, `albumLoopView`, `runAlbumOnStore` in include/midigenesis/composer/album_loop_view.h and src/composer/album_loop_view.cpp (FR-001); add the source to the mg_core source list

## Phase 2: User Story 1 (P1)

- [X] T002 [US1] CLI `studio auto album-status --album-run N` in src/cli/studio/studio_auto.cpp (FR-002)
- [X] T003 [US1] `AlbumLoopPanel` in src/gui/album_loop_panel.{h,cpp}: brief path, Run, worker thread with its own store connection, 250 ms refresh from stored records, curve list, decision log, fault counts, status, accessible names (FR-003..005); add to the studio sources; host it as the "Album loop" tab (id album_loop) in src/gui/role_views_host.cpp and update the view ids in tests/gui/test_role_views_dock.cpp
- [X] T004 [US1] Offscreen test tests/gui/test_album_loop_panel.cpp: run a fixture album brief, count refreshes, compare the panel's view with `albumLoopView` read through a fresh connection (the CLI's function) and with `studio auto album-status` output when the CLI binary is available, check main unchanged; registered as `backlog.cap_0218.ac03_album_loop_panel_live` (SC-001..003)

## Phase 3: Polish

- [X] T005 Build; run the test, the album loop tests and the studio CLI suite (test_album_loop_panel and backlog.cap_0218.ac03_album_loop_panel_live passed; studio CLI suite: 465 of 468 passed, the 3 failures cli.r6_version_json, cli.fault_check, cli.range come from the stale midigenesis and midigenesis_ws_mcp binaries that the targeted build of 2026-12-19 did not rebuild)

## Dependencies

T001 before T002 and T003; T004 after T002 and T003; T005 last. MVP: the whole of US1 (one story).

## Phase 4: Convergence

- [X] T006 Record in plan.md that `AlbumLoopPanel::setRefreshIntervalMs` is a test-only setting (the product refresh stays 250 ms; the offscreen test uses 0 so a short offline run is seen live) per FR-003 (unrequested)
