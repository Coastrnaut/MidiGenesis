# Implementation Plan: Platform seam for process, environment and error mode, and the campaign on it

**Branch**: `feat/mg-986-988-linux-seams` (group L2) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/986-mg-986-platform-seam-process-env/spec.md`

## Summary

Add the Qt-free library `mg_platform` with the public header `include/midigenesis/core/platform.h` (namespace
`mg::platform`), one portable source (`src/platform/platform.cpp`: newline conversion and the temp-file program runner
built on the pipe primitive), one Windows source (`src/platform/platform_windows.cpp`) and one POSIX source
(`src/platform/platform_posix.cpp`), selected by `if(WIN32)` in `src/CMakeLists.txt`. mg_core links it PUBLIC; tools
that link no mg_core (MG-987) can link it alone. `src/evolution/campaign.cpp` then calls `mg::platform::utcCalendar`
and `mg::platform::processCpuTimes` and loses its three `_WIN32` blocks and `<windows.h>`. Two CTests:
`core.r7_platform_seam` (every seam function, per-platform answers) and `core.r7_campaign_identity` (pinned SHA-256 of
the dev fixture campaign outputs, pins taken from the unchanged base build edd176914 before the campaign edit).

## Technical Context

**Language/Version**: C++20 (MSVC v14x on Windows; GCC/Clang on Linux), CMake >= 3.25

**Primary Dependencies**: C and C++ standard libraries; Windows: the C runtime (`_wpopen`, `_wdupenv_s`,
`_wputenv_s`, `gmtime_s`) and kernel32 (`GetProcessTimes`, `SetErrorMode`, `GetErrorMode`, UTF-8 conversion);
POSIX: `popen`, `getenv`/`setenv`/`unsetenv`, `gmtime_r`, `getrusage`. No Qt, no network library.

**Storage**: N/A (campaign files unchanged)

**Testing**: CTest programs in the mg_core_tests runner (`mg_test_program`), `PASS_REGULAR_EXPRESSION "...: OK"`

**Target Platform**: Windows x64 (primary, run of record); Linux x64 (second platform, dev fixtures only)

**Project Type**: C++ library seam inside the existing desktop application tree

**Performance Goals**: none beyond today's (one pipe per program start; no extra process)

**Constraints**: Windows outputs byte-identical; Qt-free and network-free mg_core; `/W4 /WX` clean on MSVC; build flags
within the determinism criteria (`-ffp-contract=off` on GCC/Clang via the existing mg_core rule, applied to
mg_platform too; no `-ffast-math`, no `-march=native`)

**Scale/Scope**: 1 header, 3 sources, 1 CMake block, 1 campaign edit, 2 test programs

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I. Native Windows toolchain | MSVC + CMake presets stay primary; Linux added by the owner amendment of 2026-12-06 as a seam, no MinGW | pass |
| II. Local-first, offline, deterministic core | no network, no download; Windows outputs pinned byte-identical | pass |
| III. Modular engines, safe integrations | seam is a separate Qt-free library; mg_core stays Qt-free (configure guard) | pass |
| IV. Verified MIDI correctness | best.mid hashes pinned | pass |
| V. Test-first, evidence-backed | pins recorded from the base build before the campaign edit; two named CTests | pass |
| VI. Honest quality claims | Linux build reported as not run when no toolchain exists, never as a pass | pass |
| VII. Provenance, privacy, license | no data leaves the process; environment values are not logged | pass |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/986-mg-986-platform-seam-process-env/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/platform-seam.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h      # the seam (only platform-macro test)
src/platform/platform.cpp                # portable parts (newlines, runCommand on the pipe primitive)
src/platform/platform_windows.cpp        # Windows implementation (compiled only when WIN32)
src/platform/platform_posix.cpp          # POSIX implementation (compiled otherwise)
src/CMakeLists.txt                       # mg_platform target; mg_core links it PUBLIC
src/evolution/campaign.cpp               # uses the seam; no _WIN32
tests/core_standalone/r7_platform_seam_check.cpp
tests/core_standalone/r7_campaign_identity_check.cpp
tests/core/CMakeLists.txt                # registers core.r7_platform_seam and core.r7_campaign_identity
```

**Structure Decision**: a separate `src/platform` folder outside `MG_CORE_MODULES`, so the seam is its own library that
tools without mg_core can link (mg_ledger_lib deliberately links no mg_core).

## Complexity Tracking

No constitution violation.
