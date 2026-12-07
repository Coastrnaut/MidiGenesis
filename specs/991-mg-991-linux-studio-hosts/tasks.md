# Tasks: Linux studio hosts and offscreen studio window (MG-991)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/host-pins.md
**Tests**: requested (FR-009): `cli.r7_linux_hosts`, `gui.r7_linux_offscreen`.

## Phase 1: Setup

- [X] T001 Register `cli.r7_linux_hosts` (cmake -P tests/r7/linux_qt/linux_hosts.cmake with -DMG -DWS -DCORE -DMCP -DPINS -DFIXTURES -DWORK, Qt PATH environment, TIMEOUT 600) and `gui.r7_linux_offscreen` (program test_r7_linux_offscreen in mg_studio_tests, links mg_gui Qt6::Widgets Qt6::Network, QT_QPA_PLATFORM=offscreen) in tests/r7/linux_qt/linux_qt.cmake

## Phase 2: Foundational (pins before any Linux branch is compiled in)

- [X] T002 Write tests/r7/linux_qt/linux_hosts.cmake: read the pins file (`<id> <platform> <sha256> <binary> <args...>`, `#` comments), run each applicable command from the fixture directory with stdout to a file, require exit 0, compare file(SHA256) with the pin and fail naming the pin, command, got and want
- [X] T003 Planted check in tests/r7/linux_qt/linux_hosts.cmake: compare a copy of the first pin with one hex digit changed and fail with "planted pin change not detected" unless it is reported as differing
- [X] T004 Record tests/r7/linux_qt/host-pins.txt from the Windows build: mgl-grammar-json, mgl-grammar-ebnf, mgl-validate-main-01 (windows); entry in tests/fixtures/pins-manifest.json (determinism)

## Phase 3: User Story 1 + 2 - Windows outputs unchanged, one catalog (P1)

- [X] T005 [US1] [US2] Run `cli.r7_linux_hosts` on Windows: every pin matches and the planted check passes; both catalogs have no platform path, suffix or CR byte (checked by the test)

## Phase 4: User Story 3 - entry points on Linux (P1)

- [X] T006 [P] [US3] Linux branch of selfPath in src/mcp/main.cpp: read_symlink("/proc/self/exe"), else the absolute argv[0] path
- [X] T007 [P] [US3] Linux branch of binarySha256 in src/cli/studio_script.cpp: SHA-256 of /proc/self/exe
- [X] T008 [P] [US3] Linux branches in src/cli/studio_bench.cpp: hostJson (cpu from /proc/cpuinfo "model name", logical from sysconf(_SC_NPROCESSORS_ONLN), ram from _SC_PHYS_PAGES * _SC_PAGE_SIZE, os "<sysname> <release>" from uname; "unknown"/0 when unreadable) and peakWorkingSet (getrusage ru_maxrss * 1024)
- [X] T009 [US3] After MG-986 is on main (`git merge main`): envText in src/cli_ws/studio_host.cpp through mg::platform::getEnv; link mg_platform to the studio host if the seam needs it; Windows results unchanged
- [X] T010 [US3] Linux-only cases in tests/r7/linux_qt/linux_hosts.cmake (MCP print-config path exists, bench host block, `studio keys list` refuses with studio.host.no_key_store); on Windows print `SKIP Linux only: <case>`

## Phase 5: User Story 4 - offscreen studio window (P2)

- [X] T011 [US4] tests/r7/linux_qt/test_r7_linux_offscreen.cpp: offscreen platform asserted; classic and studio2 MainWindow with temporary settings/journal/library paths, an in-memory credential store, mock MIDI input/output port factories and no audio device; show, process events, non-empty title, close; off Windows text scale 100 and animations on; the piano-roll remote-session check answers; under 60 s

## Phase 6: Polish

- [X] T012 Run the targeted tests and the existing CLI/GUI suites touched (`cli.*studio*`, `mcp.*`, `gui.*`) through the build token; record counts in the report
- [X] T013 Full Release ctest after the final `git merge main`; governance/docs ctest; checklists 0 unchecked

## Dependencies

T001-T004 before T005; T006-T008 independent; T009 waits for MG-986 on main; T010 after T006-T008; T011 after T001.
