# Implementation Plan: Build guide commands checked for existence (MG-3784)

**Branch**: `feat/g-docs-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3784-mg-3784-docs-build-guide-commands-checked/spec.md`

## Summary

A new `mg_repo_check` subcommand, `build-guide-commands`, reads the build guide, `CMakePresets.json` and the project's
CMake files. For every fenced block with a `cmake`, `ctest` or `cpack` command it requires a host tag, and for every
command it checks that the presets (of the right kind), targets, `-P` scripts and `-D` variables it names exist. It
starts no process. The CTest `docs.build_guide_commands_exist` runs it on the repository; its `--self-test` plants each
defect class, including an unknown preset, in a temporary tree. The build guide's build blocks get `host=` tags.

## Technical Context

**Language/Version**: C++20 (the `mg_repo_check` tool, Qt-free, links `mg_core` only for JSON)

**Primary Dependencies**: `tools/repo_check` helpers (`readText`, `readJson`, `splitLines`, `Reporter`, `TempTree`,
`runCaptured`, `listFiles`)

**Storage**: files only: `docs/guides/build.md`, `CMakePresets.json`, `CMakeLists.txt` and `*.cmake` files

**Testing**: CTest `docs.build_guide_commands_exist` (run) and the check's own self-test, which runs under the existing
`mg_repo_check self-test` test (every registered check's self-test runs there)

**Target Platform**: Windows, Linux, macOS (the check reads text; no platform code)

**Project Type**: repository check (tooling)

**Performance Goals**: under 10 seconds (SC-003); it reads about 400 CMake files once

**Constraints**: starts no process, never builds (FR-005); no new docs file; plain English in the guide

**Scale/Scope**: one guide page, about 20 build blocks and 45 commands

## Constitution Check

- Principle I (platforms): the check is portable C++; Windows outputs are unchanged. PASS
- Qt-free core: `mg_repo_check` does not link Qt. PASS
- Tooling in C++ and CMake, no new Python. PASS
- Offline default: the check starts no process and opens no connection. PASS
- Docs within 40 tracked docs files: the guide is edited in place, no new file. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3784-mg-3784-docs-build-guide-commands-checked/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/build-guide-commands.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/build_guide_commands.cpp       # new subcommand build-guide-commands and its self-test
tests/repo_check/batches/r6-277.cmake                  # registers docs.build_guide_commands_exist
tests/governance/repo_structure/repo_check_subcommands.txt  # records the new subcommand name
docs/guides/build.md                                   # host tags on the build blocks
```

**Structure Decision**: one new check source file in `tools/repo_check/checks/` (picked up by the folder's glob); the
test sits next to the other docs checks of batch 277.

## Complexity Tracking

None.
