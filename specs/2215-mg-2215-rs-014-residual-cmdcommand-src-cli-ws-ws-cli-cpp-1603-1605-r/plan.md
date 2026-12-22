# Implementation Plan: MG-2215 Bounded standard-input request read

**Branch**: `feat/r7-g095-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2215-mg-2215-rs-014-residual-cmdcommand-src-cli-ws-ws-cli-cpp-1603-1605-r/spec.md`

## Summary

Both `--request -` routes (`midigenesis_ws command` in src/cli_ws/ws_cli.cpp and the `studio` family in
src/cli/studio/studio_core.cpp) replace their read-to-end-of-input with one shared Qt-free bounded reader. The reader
stops after 1 MiB + 1 byte (refused as `ws.command.size`, exit 4) or after 30 seconds from the start of the read
(refused as the new `ws.command.timeout`, exit 4). Nothing is opened before the read has finished and passed both
limits. The two program mains end the process promptly after a timeout refusal.

## Technical Context

**Language/Version**: C++20 (MSVC 2022 primary; GCC/Clang dev platforms)

**Primary Dependencies**: standard library only (`<thread>`, `<condition_variable>`, `<chrono>`); no Qt in the helper

**Storage**: N/A (the reader runs before any store is opened)

**Testing**: CTest; Qt-free check program `r6_studio_core_check` (mg_core_tests) and the in-process acceptance program `mg2215_bound_stdin` (mg_qt_tests, links mg_ws_cli)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: CLI

**Performance Goals**: oversize refusal in under 5 s after the 1 MiB + 1 byte arrives; timeout refusal at 30 s (+ < 10 s)

**Constraints**: mg_core and mg_studio_cli stay Qt-free; existing goldens and request-file reads unchanged

**Scale/Scope**: 1 helper (2 files), 2 call sites, 2 mains, 1 docs paragraph, 2 test cases

## Constitution Check

- I Native toolchains: standard C++ threads, no platform `#ifdef` in the helper (pass).
- II Local-first, deterministic core: no network, no Qt in mg_studio_cli (pass; governance.qt_free_core unchanged).
- III Modular engines: the helper sits in the studio CLI library, used by both hosts (pass).
- IV MIDI correctness: no musical output changes; goldens unchanged (pass).
- V Proportionate verification: one acceptance test with a planted fault (read-to-end) and helper unit cases (pass).
- VI Honest claims: the docs name the exact limits (pass).
- VII Privacy: the partial request is discarded and never logged (pass).
- Studio 2.0: no store or lock opened before the request is checked; stale/lock rules unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/2215-mg-2215-rs-014-residual-cmdcommand-src-cli-ws-ws-cli-cpp-1603-1605-r/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/request-read.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_request_read.h      # new: readBoundedRequest(), kRequestReadSeconds, abandonedReader()
src/cli/studio/studio_request_read.cpp    # new: worker-thread reader with shared state
src/cli/studio/studio_core.cpp            # --request - uses the helper
src/cli/studio/studio_core_host_main.cpp  # flush and _Exit after an abandoned reader
src/cli_ws/ws_cli.cpp                     # cmdCommand uses the helper
src/cli_ws/main.cpp                       # flush and _Exit after an abandoned reader
docs/cli/README.md                        # limits and ws.command.timeout documented
tests/cli/studio/core/studio_core_check.cpp  # new mode request_read: helper limits and the 30 s CLI timeout (Qt-free)
tests/core/CMakeLists.txt                 # registers core.r6_studio_request_read
tests/cli/studio/core/test_mg2215_bound_stdin.cpp  # new: acceptance, both routes in process through mg_ws_cli
tests/cli/CMakeLists.txt                  # registers backlog.cap_0574.ac01_bound_stdin_request_read (mg_qt_tests)
```

**Structure Decision**: the helper file is named `studio_*.cpp` so the existing glob in src/cli/studio/studio_sources.cmake
picks it up; no CMake list edit is needed beyond the test registration.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Worker thread for a read | A blocking read on a stalled pipe cannot be interrupted portably | Checking the clock between chunks cannot stop a read that is blocked with no data |
