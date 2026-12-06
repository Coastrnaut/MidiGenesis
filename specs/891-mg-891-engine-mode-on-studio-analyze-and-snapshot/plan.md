# Implementation Plan: `--engine-mode` on studio analyze and snapshot, and a seams block in studio analyze --all

**Branch**: `feat/mg-775-891-exp-analyze-route` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/891-mg-891-engine-mode-on-studio-analyze-and-snapshot/spec.md`

## Summary

`studio analyze --all` gains a `seams` block: the legacy seam report (MG-756, `mg.seam_report/2`) of the analysed song,
serialised as `midigenesis analyze --all` prints it. The block comes from one new analysis-only source,
`src/cli/studio_analyze_seams.cpp`. It is the only studio source that names the seam report, and the seam guard lists
it with exact counts (research conditions 1 and 3). `--engine-mode default|boundary-aware` on `studio analyze` and
`studio snapshot` (.mgl inputs only) is passed to the realisation of the plan and nothing else (conditions 2 and 5).
This is MG-760's contract. The option is wired after MG-760 reaches main (see the divergence note in the spec).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); CMake script tests (`cmake -P`)

**Primary Dependencies**: mg_core (analysis seam report, MGL compiler), mg_studio_cli (studio command library), MG-760's
`gen::EngineMode` contract (`engineModeFromName`, `kEngineModeValues`, `mgl::CompileOptions::engineMode`)

**Storage**: N/A (read-only analysis; snapshot `--out` writes the realised file as today)

**Testing**: CTest: `cli.r6_studio_analyze_seams_block` (cmake -P), `cli.r6_studio_analyze_engine_mode` (cmake -P,
after MG-760), `governance.r6_seam_contract_frozen` (guard plus self-tests), `cli.r6_seam_metrics_in_analyze`
(unchanged), the studio catalog/doc checks

**Target Platform**: Windows x64 (MSVC), Qt-free studio core library

**Project Type**: CLI (studio command library plus legacy CLI)

**Performance Goals**: the seams block adds one seam report per `analyze --all` call; the 24-song test stays within
its 900 s timeout under the build token

**Constraints**: offline, 0 USD; the hash-frozen seam code (metric_seam.cpp, seam_metrics.h) is untouched; no seam
pattern in snapshot, the export source, mgl_cli.cpp or any compile path; no boundary-aware run on the R6-004 songs,
E17 variants or MG-760/766 output before MG-890 is recorded

**Scale/Scope**: one new source (about 20 lines), small edits to studio analyze, studio core and snapshot, two allow
entries and one self-test, two CTest scripts

## Constitution Check

| Gate | Status |
|------|--------|
| mg_core stays Qt-free | pass: the new source is in mg_studio_cli (Qt-free); no core change |
| Offline default, no provider | pass: no network code |
| Deterministic, preserved fixture hashes | pass: default mode output unchanged apart from the new block under `--all` |
| No copied music, no artist imitation | pass: fixtures are the repo's own R6-004 MGL plans |
| C++/CMake tooling, no new Python tooling | pass: tests are cmake -P scripts |
| Held-out measures (R6 seam contract) | pass: one analysis-only source, exact counts, a planted extra use refused |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/891-mg-891-engine-mode-on-studio-analyze-and-snapshot/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/studio-analyze-seams.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio_analyze_seams.cpp        # NEW: analysis-only; the seams block of a song (only studio seam user)
src/cli/studio_album_export.cpp         # cmdAnalyze adds "seams" on --all; catalog output schema + params (engine-mode)
src/cli/studio_core.cpp                 # .mgl realisation takes the engine mode (after MG-760)
src/cli/studio_commands.cpp             # snapshot catalog: engine-mode param (after MG-760); no seam pattern
tests/r6/seams/seam_contract_frozen.cmake   # two _cli_allow entries + planted extra-use self-test
tests/r6/seams/studio_seams_block.cmake     # NEW: cli.r6_studio_analyze_seams_block
tests/r6/seams/studio_engine_mode.cmake     # NEW (after MG-760): cli.r6_studio_analyze_engine_mode
tests/cli/CMakeLists.txt                # registers the two tests
tests/governance/CMakeLists.txt         # self-test count in the pass regex
docs/ (generated studio catalog/reference) # regenerated if the catalog checks require it
```

**Structure Decision**: the studio source glob (`src/cli/studio_*.cpp`) picks up the new source without a CMake edit.
The function is declared locally in the analyze source, so no new header is needed: the guard also scans
`src/cli/*.h`.

## Phases

- **Phase A (now, independent of MG-760)**: the seams block, catalog schema, allow entries, self-test,
  `cli.r6_studio_analyze_seams_block`. Then send research the branch and sha of the allow-list commit.
- **Phase B (after MG-760 on main)**: `--engine-mode` parsing (analyze, snapshot), passed to the .mgl realisation
  (`readLegacy` → MGL compile options, and the `--seeds` realisation); `cli.r6_studio_analyze_engine_mode` on planted
  fixtures only.

- FR-009 (`--humanize off`, `--groove 0`, `realisation`) is added in Phase B, with the option names the E17 runner
  uses. The shared realisation description stays in the theory command, and a small studio-core helper is used by both.

## Complexity Tracking

Two allow entries instead of the one line in research condition 1: the guard counts each pattern per file, and the
analysis source must both include the header and call the report (clarification 1; reversible, sent to research).
