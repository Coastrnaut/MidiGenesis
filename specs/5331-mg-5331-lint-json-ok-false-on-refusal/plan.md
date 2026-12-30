# Implementation Plan: The lint's JSON answer says ok false for a plan that is refused

**Branch**: `feat/g17-small-faults` (MG-5331) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5331-mg-5331-lint-json-ok-false-on-refusal/spec.md`

## Summary

The MCP tool `mgl.lint` already turns the errors of the plan check into findings (MG-4121). That code moves into the lint library, and the
command `mgl validate --lint --json` uses it too.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: N/A. **Testing**: CTest, one Qt-free core check that also starts the
real program, and the committed answers of MG-750.
**Platform**: Windows, Linux, macOS. **Performance**: no second compile; the check that the command already made is read.
**Constraints**: exit codes, text output and answers for good plans stay. **Scale**: at most 100 findings in the list, as today.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I, II | Qt-free, offline, no new dependency | pass |
| III | shared code in `mg_core`, used by the command and the MCP tool | pass |
| IV | no change to MIDI | pass |
| V | the test shows the fault at the old code; only refused plans get another answer | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002, FR-004 | `include/midigenesis/mgl/lint.h`, `src/mgl/lint.cpp` | `checkErrorsNotInLint` (which errors the findings lack) and `addCheckErrors` (adds them to the JSON answer) |
| FR-001, FR-002 | `src/cli/mgl_cli.cpp` (cmdValidate) | the lint's JSON answer gets the errors of the plan check |
| FR-004 | `src/mcp/tools/mgl_tools.cpp` (runLint) | uses the same two functions; its answer stays |
| FR-003 | the same | exit codes and text output are not touched |
| FR-005 | `docs/mgl/README.md` | one sentence |
| FR-006 | `src/mgl/diagnostic.cpp` (boundDiagnostics) | the closing line takes its severity from the whole list; the lint, `validate --json`, `mgl.validate` and the strict compile of the plan check use this function |

## Project Structure

```text
specs/5331-mg-5331-lint-json-ok-false-on-refusal/  spec, plan, research, contracts/lint-json.md, quickstart, tasks, checklists
include/midigenesis/mgl/lint.h, src/mgl/lint.cpp
src/cli/mgl_cli.cpp, src/mcp/tools/mgl_tools.cpp
tests/mcp/mgl_lint_cli_check.cpp, tests/mcp/CMakeLists.txt
tests/r6/mgl/fixits/golden/unknown-chord.lint.json, fixable.lint.json, tests/r6/mgl/fixits/validate_fix_json.cmake
docs/mgl/README.md
```

There is no data-model.md: nothing is stored.

## Complexity Tracking

No violation.
