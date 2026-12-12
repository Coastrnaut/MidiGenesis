# Implementation Plan: DAW host scripts to tools/daw; installed tree without a checkout (MG-1020)

**Branch**: `round8/mg-1018-1022-resources` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1020-mg-1020-move-lua-ableton-host-scripts/spec.md`

## Summary

`git mv` the two host scripts to `tools/daw/`. Repoint cmake/owner/reaper_import.cmake (lines 7, 47, 58) and
cmake/owner/ableton_import.cmake (lines 12, 180), the no-Python-tooling allow-list entry and its self-test path
(tools/repo_check/checks/no_python_tooling.cpp), the DAW report check comment (tools/repo_check/checks/daw_reports.cpp)
and scripts/README.md. A new CMake script test `cli.r8_install_tree_offline` (tests/r8/install/install_tree.cmake):
checks the two moved scripts' digests (LF-folded, hand-entered blob digests), runs `cmake --install` of the build folder
into `<WORK>/mg install tree` and into the same name with non-ASCII characters added (T012, T013: cmake/qt_attribution.cmake
starts its tool inside the prefix, so the prefix never goes through a narrow command line), writes one installed-tree
manifest per prefix, runs the build-tree `midigenesis generate --preset techno
--seed 7` for the reference, then from `<WORK>/elsewhere` with PATH = operating-system folders only runs the installed
generate and `midi-export`, applies the docs-absence rule to each run, and a planted run (`midigenesis validate
docs/planted.mid`) must be flagged by the same rule.

## Technical Context

**Language/Version**: CMake 3.25 script test; C++20 for the allow-list edit.
**Primary Dependencies**: the existing install rules (cmake/MidiGenesisInstall.cmake, Qt deploy), the `midigenesis` CLI.
**Storage**: scratch folder `${CMAKE_CURRENT_BINARY_DIR}/r8_install_tree` only.
**Testing**: `cli.r8_install_tree_offline` (new), `repo_check.r6_289*` owner-tools driver (paths), `governance.no_python_tooling`
(or the repo_check test that runs it; allow-list and self-test).
**Target Platform**: Windows x64 primary; the script picks the OS search path per platform.
**Project Type**: file move + test.
**Performance Goals**: test under 900 s (install with Qt deploy plus two short CLI runs).
**Constraints**: no product code change; Windows outputs byte-identical; no docs, out/ or holdout access.
**Scale/Scope**: 2 files moved, about 6 edits, 1 new test.

## Constitution Check

Principle I (Windows primary, portable seams), II (offline), V (planted negative), VII (history preserved: lab
inventory, closed specs and old records keep the old path): PASS. Post-design: PASS.

## Project Structure

```text
tools/daw/reaper_import_check.lua                    # git mv
tools/daw/ableton/MidiGenesisCheck/__init__.py       # git mv
cmake/owner/reaper_import.cmake, cmake/owner/ableton_import.cmake
tools/repo_check/checks/no_python_tooling.cpp, tools/repo_check/checks/daw_reports.cpp
scripts/README.md
tests/r8/install/install_tree.cmake (new); registration in tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
