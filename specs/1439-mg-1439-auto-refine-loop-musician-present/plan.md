# Implementation Plan: tension-rank toward a drawn curve (MG-1439)

**Branch**: `feat/g-brief-critique` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free mg_core function `analysis::rankByTensionCurve(curve, candidates)` measures each candidate's per-bar tension
with the existing `tonalTensionCurve` (MG-262), computes the mean absolute distance to the drawn curve over the bars
where both exist, ranks stably by distance, and computes per-candidate and pooled Pearson correlations between per-bar
tension and note onsets per bar ("not a quality measure"). `analysis::tensionRankJson` serialises it
(`midigenesis.tension_rank/1`). A new CLI verb `midigenesis tension-rank --curve V,... FILE...` (src/cli/tension_rank_cli.cpp,
dispatched from main.cpp like `adherence`) loads .mid/.mgproj candidates and prints the JSON. Read-only, offline.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core analysis (metric_tension), midi import, project load |
**Testing**: `backlog.cap_0126.ac01_draw_target_tension_curve_bar`: a cmake -P script runs `mg_core_tests
tension_rank_check WORK` (core checks on planted rising/falling candidates, writes them as .mgproj) and then the CLI with
a rising and a falling curve, checking the ranks flip and the correlation labels | **Constraints**: Qt-free core; the
tension measure is unchanged; generated interface/CLI indexes regenerated if a governance check lists CLI verbs

## Constitution Check

- Qt-free, offline core; no network. PASS.
- Descriptors, not quality: correlation labelled "not a quality measure"; note says no improvement is claimed. PASS.
- No CHART or metric value changes (read-only use of tonalTensionCurve). PASS.

## Project Structure

```text
include/midigenesis/analysis/tension_rank.h      # TensionRankRow, TensionRanking, rankByTensionCurve, tensionRankJson
src/analysis/tension_rank.cpp                    # (added to the mg_analysis sources)
src/cli/tension_rank_cli.cpp, src/cli/main.cpp, src/CMakeLists.txt
docs/cli/README.md                               # command table and section
tests/core_standalone/tension_rank_check.cpp, tests/cli/tension_rank.cmake, tests/adherence.cmake (registration)
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/tension-rank.md](contracts/tension-rank.md), [quickstart.md](quickstart.md). Post-design check: PASS.
