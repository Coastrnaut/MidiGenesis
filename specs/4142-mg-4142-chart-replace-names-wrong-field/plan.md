# Implementation Plan: chart-replace names the wrong field (MG-4142)

**Branch**: `fix/cli-chart-faults` (from fb5dd0b012) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Split the one entry check of `replaceChart` (src/mgl/chart_writer.cpp:1463-1464 for `lanes`, 1507-1508 for `scopes`) into
a field check and a lane check. A shared lambda `entryShape(entry, where, kind)` returns `chart.replace.field` for a
non-object entry, a stray field, a missing field or a non-string `lane`, in that order; only then is the lane looked up
and an unknown code refused with `chart.replace.lane` as today. Messages start with the entry position so the CLI's
`requestWhere` (src/cli/main.cpp:2494) prefixes the request line; `chartRefusalCode` (main.cpp:200) already maps an
unlisted code to 5, so `chart.replace.field` exits 5 with no CLI change. Accepted requests run the same code as before.

## Technical Context

**Language/Version**: C++20 (MSVC primary)
**Primary Dependencies**: mg_core (`src/mgl/chart_writer.cpp`, Qt-free), CLI `src/cli/main.cpp` (unchanged)
**Storage**: none
**Testing**: CMake script test `cli.replace_errors` (tests/cli/replace_errors.cmake, registered tests/cli/CMakeLists.txt:332)
gains cases (e)-(m); new ledger-named row `backlog.mg4142.ac01_entry_field_named` running the same script with
`-DPART=fields` is not needed: the existing row keeps one script; regression `cli.chart_replace`, `cli.exit_codes`,
`cli.chart_legacy_reader`
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Project Type**: CLI over a Qt-free core
**Performance Goals**: none (refusal path only)
**Constraints**: accepted requests byte-identical; no MGL grammar change; no file owned by another slot
**Scale/Scope**: about 30 lines in chart_writer.cpp, about 60 test lines

## Constitution Check

- I Native C++/CMake: PASS. II Qt-free core: the change stays in mg_core with no new dependency: PASS.
- V Honest verification: planted malformed requests, and the old message as the planted fault: PASS.
- Holdout, providers, frozen hashes: untouched: PASS. Post-design re-check: PASS.

## Project Structure

```text
specs/4142-mg-4142-chart-replace-names-wrong-field/  spec.md plan.md research.md data-model.md quickstart.md
                                                      contracts/replace-entry-refusals.md tasks.md analysis.md
src/mgl/chart_writer.cpp        # entryShape lambda; lanes and scopes loops call it before laneIndex
tests/cli/replace_errors.cmake  # cases (e)-(m): five field mistakes, NOPE in both lists, the FR-005 refusals
```

**Shared with**: none of the files listed as owned by other slots in the fault brief. MG-4143 (same branch) also edits
chart_writer.cpp (unknown-name codes at :554, :951, :954, :1365) and tests/cli/exit_codes.cmake; this id touches only the
replace entry loops and replace_errors.cmake.

## Byte rule (FR-006)

Shown three ways: (1) the diff touches only statements that `return R::fail(...)`; (2) the accepted cases of
`cli.replace_errors` ((example) from `--help`) and `cli.chart_replace` keep passing, and their written charts' SHA-256
are compared with the same requests run by the read-only drop binary of the base line (recorded in converge); (3) no
golden file changes in the diff.

## Complexity Tracking

None.
