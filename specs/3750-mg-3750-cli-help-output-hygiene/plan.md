# Implementation Plan: Consistent --help, quiet stderr, short stdout lines (MG-3750)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Give every command in the general option table its own `--help` block (stdout, exit 0), make `midigenesis --help` exit 0,
print the command's block on stderr for wrong calls of the listed commands, and print the chart commands' JSON indented
with `source` left out when `--out` wrote it. All changes are in `src/cli/main.cpp`; one new CLI test.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: none new (mg_core Json `dump(2)`)
**Storage**: N/A | **Testing**: CTest script `tests/cli/help_output.cmake` (`cli.help_output`)
**Target Platform**: Windows x64 primary; Linux/macOS dev | **Project Type**: CLI
**Performance Goals**: N/A | **Constraints**: mg_core stays Qt-free (no core change); stdout JSON stays parseable whole
**Scale/Scope**: 8 listed commands; 5 planted successful runs

## Constitution Check

- Qt-free core: no core change. PASS.
- Offline default, no new network or scripting: PASS.
- Tooling in C++/CMake: test is a CMake script. PASS.
- Spec folder through Spec Kit: this folder. PASS.

## Project Structure

```text
src/cli/main.cpp                 # usageText(), commandUsage(), help dispatch, wrong-call usage, JSON printing
tests/cli/help_output.cmake      # AC-1..AC-3
tests/cli/CMakeLists.txt         # registers cli.help_output
```

**Structure Decision**: Single CLI file change plus a test; no new module.

## Complexity Tracking

None.
