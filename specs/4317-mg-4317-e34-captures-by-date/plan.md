# Implementation Plan: The attack test compares with the newest captures and keeps the old ones

**Branch**: `fix/mg-4317-e34` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

The captures of 2026-12-30 get a dated folder beside the old ones. The test `research.r6_e34` finds the newest dated folder, compares
today's program with it (E34-A05), holds its rows to the exact expected picture (new checks E34-A06 to E34-A08), and shows on changed
copies that the comparison, the check and the choice of the folder refuse what they should (E34-A05P, E34-A06P, E34-A08P). A second, separate test,
`core.short_track_names`, tries short instructions as track names (User Story 4). Tests, test data and one note only.

## Technical Context

**Language/Version**: C++20, the test program `mg_core_tests r6_e34`, Qt-free
**Primary Dependencies**: none new
**Storage**: `tests/r6/e34/fixtures/recorded/`
**Testing**: CTest `research.r6_e34`; `core.short_track_names`; `governance.r6_pin_manifest` for the list of stored checksums
**Target Platform**: Windows, Linux, macOS
**Performance Goals**: one more analysis run and the comparisons in memory; the test stays far below its limit of 300 s
**Constraints**: offline, the scripted model only; `tools/evidence/entries/e34.cpp` and every program file stay as they are (FR-010)
**Scale/Scope**: about 200 lines in one test file, five stored files; one new test file of about 330 lines
**Open part**: none; research answered R5 with ruling 451 (research.md, R5 and R6).

## Constitution Check

| Rule | Holds |
|---|---|
| Qt-free core | yes, mg_core isn't touched |
| Offline default | yes, nothing is sent |
| Honest verification (V, VI) | yes: `null` is expected and named, and the old captures aren't rewritten to look like today's program |
| Records of finished features not reopened | yes: MG-793 and MG-982 stay as they are; the contract here says what changes |
| Recorded results | not touched; the deviations page gets a dated note outside its generated part |

## Project Structure

```text
tests/r6/e34/test_e34.cpp                                       the checks
tests/r6/e34/fixtures/recorded/real/                            the old captures, unchanged
tests/r6/e34/fixtures/recorded/2026-12-30-fa8b25def2/           the new captures
tests/r6/e34/fixtures/MANIFEST.json                             their records; the commit of the old ones
tests/fixtures/pins-manifest.json                               the list of files that hold checksums
tests/cli/studio/toolsafety/short_track_names_check.cpp         the short names (User Story 4)
tests/cli/studio/toolsafety/toolsafety.cmake                    its registration
docs/lab/engineering/rounds/round6/results/E-34/deviations.md   the note of FR-014
```

## Complexity Tracking

None.
