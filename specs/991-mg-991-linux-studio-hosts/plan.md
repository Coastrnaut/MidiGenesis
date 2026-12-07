# Implementation Plan: Linux studio hosts and offscreen studio window (MG-991)

**Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/991-mg-991-linux-studio-hosts/spec.md`

## Summary

Pin the Windows outputs of the studio hosts and the MGL command line, give the remaining Windows-only host facts a Linux
branch, route the studio host's environment reads through the MG-986 seam, and prove the studio window starts and
closes offscreen. The entry points (`main`/`wmain` of midigenesis, midigenesis_studio_core, midigenesis_ws and the two
MCP servers) already have both branches; their Windows code is not touched. New Linux branches:

- `src/mcp/main.cpp` `selfPath`: `/proc/self/exe` (read_symlink), then the absolute argv[0] path.
- `src/cli/studio_script.cpp` `binarySha256`: hash of `/proc/self/exe`.
- `src/cli/studio_bench.cpp` host block: processor from `/proc/cpuinfo` "model name", logical processors from
  `sysconf(_SC_NPROCESSORS_ONLN)`, memory from `_SC_PHYS_PAGES * _SC_PAGE_SIZE`, operating system from `uname`
  (`<sysname> <release>`); peak memory from `getrusage(RUSAGE_SELF).ru_maxrss * 1024`.
- `src/cli_ws/studio_host.cpp` `envText`: `mg::platform::getEnv` once MG-986 is on main (Windows result identical:
  same variable, empty when unset).

Tests: `cli.r7_linux_hosts` (CMake script: SHA-256 of standard output against `tests/r7/linux_qt/host-pins.txt`, a
planted-pin self check, Linux-only host checks) and `gui.r7_linux_offscreen` (studio runner, both shells offscreen).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC/Clang on Linux); CMake 3.25 script mode for the host test
**Primary Dependencies**: Qt 6 Widgets (GUI test only); POSIX (unistd, sys/utsname, sys/resource) on Linux; mg_platform (MG-986)
**Storage**: none (pins file committed beside the test)
**Testing**: `cli.r7_linux_hosts` (`cmake -P`), `gui.r7_linux_offscreen` (mg_studio_tests runner)
**Target Platform**: Windows x64 (byte-identical), Linux x64 (compiled and run on the L4 Linux CI)
**Constraints**: Windows outputs byte-identical; no new floating-point output; mg_core Qt-free; no error-mode change
**Scale/Scope**: 4 source files changed, 1 CMake test file extended, 2 tests, 1 pins file

## Constitution Check

- I (Windows primary, Linux second per 2026-12-06): Windows branches unchanged, pinned. PASS
- II (offline): no network; the GUI test uses mock MIDI, no audio device and an in-memory credential store. PASS
- III (credentials): no key in any file; Linux key ring keeps `studio.host.no_key_store`. PASS
- IV (deterministic MIDI): no output path changes; pins prove it. PASS
- V (tests first): pins recorded from the Windows build before the Linux branches are compiled in. PASS
- VI (honest evidence): Linux-only cases skip with the reason "Linux only" on Windows; no Linux run is claimed. PASS
- VII (privacy): host facts are the same fields as on Windows; no user name or path is added. PASS

## Project Structure

```text
src/mcp/main.cpp                      # selfPath Linux branch
src/cli/studio_script.cpp             # binarySha256 Linux branch
src/cli/studio_bench.cpp              # hostJson / peakWorkingSet Linux branches
src/cli_ws/studio_host.cpp            # envText through mg::platform::getEnv (after MG-986 merges)
tests/r7/linux_qt/host-pins.txt       # pinned Windows output hashes (MGL grammar and validation; catalogs content-checked)
tests/r7/linux_qt/linux_hosts.cmake   # cli.r7_linux_hosts script
tests/r7/linux_qt/test_r7_linux_offscreen.cpp  # gui.r7_linux_offscreen
tests/r7/linux_qt/linux_qt.cmake      # registers both tests
```

src/gui (system_prefs, pianoroll_accel, mainwindow) already guards its Windows calls and returns neutral values
elsewhere; the plan reviews them and covers them in the offscreen test without code changes.

## Out of scope (follow-ups reported to the lead)

- Linux key ring for `midigenesis_ws studio keys` (MG-332 link rule); Windows error-mode changes in the hosts.

## Complexity Tracking

None.
