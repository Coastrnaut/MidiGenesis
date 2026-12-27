# Implementation Plan: Import errors name the place and a missing file

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(1) The plan reader's `planError` writes each error with `mgl::formatDiagnostic` (line:column, code, message, hint) instead of
`code: message`. (2) `midigenesis_ws import` checks that the source and the journal are regular files right after the seed check and before
the format is chosen; a missing one is refused with `ws.cli.not_found`, exit 3. Tests `backlog.cap_0327.ac01_show_mgl_import_error_line_column`
and `backlog.cap_0327.ac02_show_missing_import_path_not_found`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace, src/mgl), Qt CLI src/cli_ws | **Storage**: none
**Testing**: Qt test in tests/workspace_qt (runCli), registered in tests/workspace_cli.cmake | **Target Platform**: Windows x64, Linux,
macOS CI | **Project Type**: desktop app plus CLI | **Performance Goals**: one `is_regular_file` call per source | **Constraints**: codes and
exit codes unchanged; offline | **Scale/Scope**: 2 source files, 1 test file

## Code read

- src/workspace/legacy_import.cpp:206-214 `planError`: first 5 Error-severity diagnostics as `d.code + ": " + d.message`, joined with "; ";
  prefix "the plan has errors and was not imported: "; used for parse (216) and compile (223) failures.
- src/mgl/diagnostic.cpp:66-76 `formatDiagnostic`: `line:col: ` when the location is known, else `path: `; then `error code: message`
  and ` (hint: ...)`; text sanitized (MG-166). Declared in include/midigenesis/mgl/diagnostic.h:53.
- src/cli_ws/ws_cli.cpp:991-1041 `cmdImport`: usage (992), seed (995-1002), format (1003-1008: unknown extension -> `ws.import.format`,
  exit 2), MIDI-only options (1011), inside-target (1014-1017), target state (1018-1021), min free (1023), reads (1028-1039, a missing file
  gives `ws.import.read`, exit 3 by default). Existing not-found refusals: ws_cli.cpp:744 and 803 (`ws.cli.not_found`, kExitIo).
- Studio commands keep their own missing-file answer (`ws.import.read`, exit 3: tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake:119);
  the new check is in `cmdImport` only.
- Tests pin only the code `ws.import.plan` and exit 5 (tests/core_standalone/workspace_legacy_import_check.cpp:227,
  tests/cli/studio/validity/r6_validity_outcomes.cmake:36, tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake:121), not the text.

## Design

1. legacy_import.cpp `planError`: `m += (m.empty() ? "" : "; ") + mgl::formatDiagnostic(d);` (include `midigenesis/mgl/diagnostic.h` if
   not already reached through the parser header). Prefix unchanged.
2. ws_cli.cpp `cmdImport` after the seed block (line 1002): for the positional source and the `--journal` path, `if
   (!fs::is_regular_file(pathFromUtf8(p), ec)) return refuse(c, {"ws.cli.not_found", "'" + p + "' does not exist or is not a file;
   nothing was created"}, kExitIo);`.
3. docs/cli/README.md: the two refusals of `midigenesis_ws import`.

## Constitution Check

- One workspace service; no commit on refusal. PASS. Qt-free core: the change in src/workspace uses src/mgl only. PASS. Stored projects
  unchanged; no stored field. PASS. Offline; no provider, spend or metric rows. PASS. Post-design: PASS.

## Project Structure

```text
src/workspace/legacy_import.cpp
src/cli_ws/ws_cli.cpp
tests/workspace_qt/test_ws_cli_import_messages.cpp
tests/workspace_cli.cmake
docs/cli/README.md
```

## Complexity Tracking

None. About 1.5 h; no split. Shares `cmdImport` and the Mgl branch with MG-1829, MG-1830 and MG-1607 (merge note, different lines).
