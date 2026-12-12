# Implementation Plan: Diversity search screens against approved references

**Branch**: `feat/mg-1241-1245-screen` (group) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1245-mg-1245-diversity-search-screens-against-approved-references/spec.md`

## Summary

`evo::CompositionSearchOptions` gains `references` (MG-669 `ScreenSource` list) and `referencePolicy` (flag |
exclude). `diversitySearchCompositions` validates the references with the screen before searching, screens each
final-set candidate with `analysis::originalityScreenJson` after the search, writes the result into a new optional
`DiversityReport::referenceScreen` (serialised as `reference_screen` only when set), and on `exclude` removes flagged
candidates and recomputes the final-set figures. `labcmd::qd` passes the options through; `studio lab qd` reads
`--references` with the existing MG-669 manifest loader (exposed from `studio_screen.cpp`) and `--reference-policy`.

## Technical Context

**Language/Version**: C++20.  **Primary Dependencies**: mg_core evolution (`diversity_search`, `lab_commands`),
analysis (`originality_screen`); studio CLI (`studio_lab.cpp`, `studio_screen.cpp`, `studio_core.h`).
**Storage**: none.  **Testing**: `core.screen_qd_reference` (case `qd_reference` in `screen_modes_check`),
`cli.screen_qd_reference` (case `qd_reference` in `screen_modes.cmake`, fixtures `song.mgl`, `refs.json`,
`unrelated.mgl` plus a new `refs_qd_unrelated.json`); unchanged: `test_diversity_search`,
`cli.r6_studio_lab_commands`, evidence kit qd captures.
**Target Platform**: Windows x64 of record; Linux/macOS CI.  **Project Type**: library + CLI.
**Performance Goals**: one screen per final-set member (at most the configured final set size).
**Constraints**: offline, deterministic, Qt-free engine; no change to output without references.
**Scale/Scope**: references limited to 64 by the screen.

## Constitution Check

I PASS; II PASS (deterministic, no output change without references); III PASS (reuses MG-669 screen and manifest
loader); IV PASS (no network, provenance rule enforced); V PASS (planted pass and fail per row). Re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1245-mg-1245-diversity-search-screens-against-approved-references/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/qd-reference-screen.md  tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/evolution/diversity_search.h   # options, report field
src/evolution/diversity_search.cpp                 # validate, screen, exclude, toJson
include/midigenesis/evolution/lab_commands.h       # qd(...) gains references and policy (defaults keep callers)
src/evolution/lab_commands.cpp
src/cli/studio/studio_core.h, studio_screen.cpp    # loadScreenReferences(path) exposed
src/cli/studio/studio_lab.cpp                      # --references, --reference-policy, catalog row
tests/core_standalone/screen_modes_check.cpp, tests/screen_modes_core.cmake
tests/cli/studio/screen/screen_modes.cmake, tests/cli/CMakeLists.txt
tests/fixtures/screen_modes/refs_qd_unrelated.json
```

**Structure Decision**: extend the existing search and lab command; reuse the screen.

## Complexity Tracking

None.
