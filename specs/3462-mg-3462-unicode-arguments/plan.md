# Implementation Plan: Programs accept file paths with any letters on Windows

**Branch**: `feat/mg-3462-unicode-args` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Run midigenesis, midigenesis_mcp and midigenesis_visualhost with UTF-8 as their Windows code page, as mg_repo_check
already does (MG-3448): an application manifest with `activeCodePage UTF-8` makes Windows hand the program its
arguments as UTF-8 bytes and makes every narrow file-name conversion in the program (the C runtime and
`std::filesystem::path` from `std::string`) use UTF-8. The core already reads every path as UTF-8 (`pathFromUtf8`), so
the arguments now reach it intact. The manifest moves from tools/repo_check/ to cmake/ so the four programs share one
file. A new CTest, cli.unicode_paths, runs all four against a planted folder named `Zażółć 日本語`.

## Technical Context

**Language/Version**: C++20, CMake 3.28 (MSVC on Windows; GCC/Clang on Linux and macOS)
**Primary Dependencies**: none new (the Windows manifest tool merges the manifest; CMake already handles `.manifest`
sources on MSVC)
**Storage**: n/a
**Testing**: CTest, a `cmake -P` driver judged by its exit code (no pass pattern, so no honesty-reasons entry)
**Target Platform**: Windows 10 1903 or later (the manifest setting); Linux and macOS unchanged
**Project Type**: build configuration of four existing programs plus one test
**Performance Goals**: n/a
**Constraints**: ASCII output byte-identical (FR-004); mg_core untouched and Qt-free (FR-007); midigenesis_ws unchanged
**Scale/Scope**: 1 moved file, 4 CMake lines, 1 test script, 1 registration

## Constitution Check

- I. Native toolchains: MSVC-only CMake branch (`if(MSVC)`), no personal paths. Pass.
- II. Offline, deterministic core: mg_core is not touched; canonical MIDI bytes unchanged (the test compares the
  midi-export output in the planted folder with the same export in an ASCII folder). Pass.
- III/VII: no network, no new dependency, MIT unchanged. Pass.
- IV/V: the test uses planted temporary folders only and is judged by its exit code. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3462-mg-3462-unicode-arguments/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
└── checklists/
```

### Source Code (repository root)

```text
cmake/utf8_arguments.manifest            # moved from tools/repo_check/ (git mv, content unchanged)
src/CMakeLists.txt                       # midigenesis, midigenesis_mcp: target_sources(... manifest) under MSVC
src/visualhost/CMakeLists.txt            # midigenesis_visualhost: the same
tools/repo_check/CMakeLists.txt          # mg_repo_check: points at the moved file
tests/cli/unicode_paths.cmake            # new driver
tests/cli/CMakeLists.txt                 # cli.unicode_paths registration
```

**Structure Decision**: one shared manifest under cmake/ (build configuration), one test in the cli area.

## Test design (cli.unicode_paths)

Driver arguments: CLI, MCP, VISUALHOST, REPO_CHECK (the four executables), CHART (tests/fixtures/chart/funk-002.mgchart)
and DIR (scratch under the build tree). It removes DIR, then makes `DIR/Zażółć 日本語` (U) and `DIR/ascii` (A).

1. `midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out U/song.mid` exit 0 and
   U/song.mid exists (AC-1).
2. `midigenesis validate U/song.mid` exit 0 (AC-1).
3. Copy CHART to U/chart.mgchart and A/chart.mgchart; `midigenesis midi-export U/chart.mgchart --dir U/export` and the
   same for A: both exit 0, both folders hold the same file names and byte-identical files (AC-1, AC-4 / SC-003).
4. `midigenesis_mcp --print-config mcp-json --root U` exit 0 and its output names U with its letters intact (AC-2).
5. `midigenesis_visualhost probe --projectm U/missing-projectm.dll`: exit 3 (the library cannot be loaded), never exit 2,
   and the output holds no "No mapping for the Unicode character" (AC-2).
6. `mg_repo_check check-package U/pkg` on a planted empty folder: the same exit code as for `A/pkg`, and its output
   names `Zażółć 日本語` (AC-3).
7. midigenesis_visualhost exists only in the Qt build: the registration passes VISUALHOST only when the target
   exists, and the driver skips step 5 with a printed note otherwise (6 runs in the full build, 5 in a core-only build;
   analysis U1, I1).
8. No output of any run contains "No mapping for the Unicode character" (SC-002).

Output comparisons read the programs' stdout/stderr as UTF-8 bytes. On Linux and macOS the same steps run (arguments
are already UTF-8); the visualhost library name there is `missing-projectm.so`, the exit code is the same.

## Complexity Tracking

None.
