# Implementation Plan: `studio analyze` reports the MG-086 composite scores

**Branch**: `feat/mg-894-895-energy-composite` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Add an opt-in `--composite` (and `--weights NAME`) to `studio analyze`. The profile choice the legacy `midigenesis analyze` makes inline (src/cli/main.cpp, MG-634) moves into one Qt-free core function, `analysis::chooseCompositeProfile`, that both commands call; the score itself stays `analysis::compositeScore` over `analysis::computeMetrics`. Legacy output stays byte-identical; studio output without the option stays byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)
**Primary Dependencies**: mg_core (analysis), mg_studio_cli (studio command table), legacy CLI (src/cli/main.cpp)
**Storage**: N/A
**Testing**: CTest; one CMake-script CLI test over `midigenesis`, `midigenesis_ws` and `midigenesis_studio_core`; existing catalog, parity and CLI reference governance checks
**Target Platform**: Windows x64
**Project Type**: desktop application, Qt-free core plus CLI hosts
**Performance Goals**: one extra metric pass (computeMetrics) only when `--composite` is given
**Constraints**: byte-identical outputs without the option; one implementation; offline; core Qt-free
**Scale/Scope**: about 40 lines of core and CLI code, catalog/doc regeneration, one test

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II. Local-first, deterministic core | Pass | read-only analysis; Qt-free helper in src/analysis |
| V. Test-first | Pass | cli.r6_studio_analyze_composite written first (fails: unknown option) |
| VI. Honest quality | Pass | block labelled "explained estimate, not a judgement of quality"; unknown metrics listed, never scored zero |
| Fixture hashes | Pass | no output changes without the option (tested with a pinned pre-feature hash) |

## Design

1. `include/midigenesis/analysis/analysis.h`, `src/analysis/analysis.cpp`: 
   `struct CompositeChoice { std::string profile; std::string source; std::string note; };`
   `CompositeChoice chooseCompositeProfile(const Composition& c, const std::optional<std::string>& explicitWeights);`
   Rule (moved verbatim from main.cpp): explicit → (name, "explicit", ""); else metadata "preset" with a profile → (preset, "project", ""); else (kPromptFallbackPreset, "default", the legacy profileNote text for "no preset recorded" or "preset without profile").
2. `src/cli/main.cpp` cmdAnalyze: replace the inline choice with the helper; JSON construction unchanged (profileNote only when note non-empty, same order of assignments) → byte-identical.
3. `src/cli/studio_album_export.cpp` cmdAnalyze: params `composite` (boolean) and `weights` (string 1..64). `weights` without `composite` → `studio.usage.weights` (exit 2). With `composite`: choice = helper(score, weights); `weightProfileFor(choice.profile)` failing → `studio.usage.weights`; else `s = compositeScore(computeMetrics(score), profile)`; `j["composite"] = {profile, score, coverage, basis, source, excluded[], interpretation, note?}` added after the existing keys only when requested. Catalog: params schema adds both; output schema adds optional `composite`; one example `studio analyze --composite --input {song} --json`.
4. Generated docs: docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs <file> --write`), the CLI reference (docs/lab/engineering/rounds/round6/evidence-release/cli.md via `evidence.py cli-reference`), docs/cli/README.md row text; parity map `analyze` row adds the shared call `analysis::chooseCompositeProfile(` if the parity check requires listed calls to exist.
5. Test `tests/cli/studio/album_export/r6_studio_analyze_composite.cmake` → `cli.r6_studio_analyze_composite` (registered beside cli.r6_studio_analyze): fixtures per spec Clarifications; equality of the five fields and note; both studio hosts equal; refusals; byte identity of the `report` of `studio analyze --json` / `--all --json` and of the whole legacy `midigenesis analyze` output (with and without `--weights jazz`) against sha256 pins taken from the pre-feature build on the generated preset song (made by `midigenesis generate`, which MG-894 does not change); the run-specific revision identity of an `--input` file is excluded (spec SC-002).

## Project Structure

```text
include/midigenesis/analysis/analysis.h      # CompositeChoice, chooseCompositeProfile
src/analysis/analysis.cpp                    # chooseCompositeProfile
src/cli/main.cpp                             # legacy analyze uses the helper (output unchanged)
src/cli/studio_album_export.cpp              # --composite, --weights, catalog
docs/lab/reference/cli/command-catalog.md    # regenerated
docs/lab/engineering/rounds/round6/evidence-release/cli.md  # regenerated if it lists options
docs/cli/README.md                           # analyze row text
docs/lab/reference/cli/parity-map.json       # analyze row (if needed)
tests/cli/studio/album_export/r6_studio_analyze_composite.cmake
tests/cli/CMakeLists.txt (or the album_export include)  # registration
```

## Complexity Tracking

None.
