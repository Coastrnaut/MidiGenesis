# Implementation Plan: Export refuses a format that does not match the file name (MG-1787)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `cmdExport` (src/cli_ws/ws_cli.cpp:553), one extension table drives both the guess (no `--format`) and a new check (with
`--format`): a target whose last extension is not one of the format's own is refused with `ws.cli.usage`, exit 2, before any
file system access. A CMake test runs the 17 refused cases and the 5 accepted ones, and judges a planted run that skips the
refuse step to prove its verdict can fail.

## Technical Context

**Language/Version**: C++20; CMake 3.25 test script
**Primary Dependencies**: midigenesis_ws (src/cli_ws), workspace library; no Qt in the check
**Storage**: none changed; the test uses a workspace in its work folder
**Testing**: CTest, `cmake -P` script driving `midigenesis_ws`
**Target Platform**: Windows x64 of record; Linux, macOS CI
**Project Type**: CLI
**Performance Goals**: none
**Constraints**: matching exports byte-identical; refusal before disk access; offline
**Scale/Scope**: about 25 lines of product code, one test script

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I | no new tools | Pass |
| II | pure string check, deterministic | Pass |
| III | inside the workspace CLI only | Pass |
| IV | "exports are atomic" unchanged; a refused export writes nothing | Pass |
| V | feature test plus the cli ws export tests | Pass |
| VI | no claims | Pass |
| VII | none | Pass |

Post-design: pass.

## Design (real code)

1. src/cli_ws/ws_cli.cpp, anonymous namespace near `lowerExt` (line 545): a table
   `{"mid", {".mid", ".midi"}}, {"mgproj", {".mgproj"}}, {"json", {".json"}}, {"archive", {kArchiveExtension}}` with
   `formatForExtension(ext)` (the current guess at line 562 becomes a lookup) and `extensionsOf(format)`.
2. `cmdExport`, after the unknown-format refusal (line 564) and before the `--branch/--revision` archive check: when
   `a.has("format")` and `lowerExt(target)` is not in `extensionsOf(format)`, return
   `refuse(c, {"ws.cli.usage", "--format <f> writes <exts>; the name '<file>' ends with '<ext or nothing>', so nothing was written; give a matching name or leave out --format"}, kExitUsage)`.
   For archive the existing text "the name of an archive must end with .mgarchive" is kept (line 572 stays, reached first for
   archive by ordering the general check after it), so the archive's refusal output is unchanged.
3. Help text (line ~181): add one sentence "With --format the file name must end with that format's extension."
4. docs: docs/guides/professional.md (or the ws CLI reference where `midigenesis_ws export` is described) gains the rule.
5. Test tests/cli/ws_export_extension_guard.cmake (first line `cmake_minimum_required(VERSION 3.25)`): create a workspace,
   run the 17 refused cases (each into a fresh name; one existing-file case with `--overwrite`, hashed before and after; one
   `--json` case), the 5 accepted cases (`take.mid`, `take.MIDI`, `take.mgproj`, `take.json`, `take.mgarchive`), and the
   no-`--format` cases. A `judge(format target rc existed_before bytes_after)` macro is the verdict. The planted run
   `cli-ws-export-output` feeds the verdict the outcome of the pre-feature behaviour (exit 0 and a written file, produced by
   exporting the same format to a matching name and copying it to the mismatched name, i.e. what the skipped refuse step
   would leave) and requires the verdict to fail. Prints `ws_export_extension_guard: OK`.
6. Registered in tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws)` as
   `backlog.cap_0300.ac01_refuse_export_format_not_matching_fi` with PASS_REGULAR_EXPRESSION `ws_export_extension_guard: OK`,
   TIMEOUT 300, the same ENVIRONMENT as `cli.ws_export_compact`.

### Stored data and goldens
No stored field; projects replay unchanged; no golden changes. Existing tests using `--format mid --out *.mid` keep passing
(tests/cli/studio/album_export/r6_studio_analyze.cmake:195). The generated CLI reference pages that hold the help text are
regenerated if the help line changes (named at implement time; the interface index is unaffected: no new command).

## Project Structure

```text
src/cli_ws/ws_cli.cpp
tests/cli/ws_export_extension_guard.cmake, tests/cli/CMakeLists.txt
docs/guides/professional.md (rule sentence)
```

## Complexity Tracking

None.
