# Implementation Plan: Kick detection from the declared kit (new metric versions)

**Branch**: `feat/g-sound-routing` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1687-mg-1687-studio-window-musician-measure-part-5/spec.md`

## Summary

Add `groove.kick_bass_alignment_v2` to the `versioned` metric family (the home of the MG-2063/MG-2074 `_v2` fixes,
research ruling g019: old ids unchanged, the CHART reads the old ids). It is the v1 formula with one change: the kick set
comes from one shared kick rule (kick-named drum track, then the declared `analysis.kick_keys`, then GM 35/36). The same
rule backs a new `kickBassRelationshipV2` beside the unchanged version 1 check. v1 code is not edited.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: none new; `mg_core` only (Qt-free)
**Storage**: none; the declaration is song metadata already saved with every project
**Testing**: CTest; new Qt-free check `tests/core_standalone/kick_rule_check.cpp` (test `core.kick_rule_v2`); existing
analysis, registry, composite-pin and seam-oracle tests for the appended row
**Target Platform**: Windows x64 (runs of record); Linux and macOS share the code
**Project Type**: library + CLI (metric registry)
**Performance Goals**: one extra pass over drum notes; no measurable change
**Constraints**: v1 byte identity; CHART, lock-r2 and Music's folders untouched; deterministic
**Scale/Scope**: one metric, one check version, one fixture pair

## Constitution Check

- Principle I (Windows primary, Qt-free core): the change is in `src/analysis` (mg_core), no Qt. PASS
- Evidence and reproducibility: v1 values and frozen records unchanged; appended rows recorded under new pin versions,
  each changed golden named. PASS
- Honesty (no quality claims): the metric is a descriptor; the explanation names the rule used. PASS
- No new dependency, no download, no provider call. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1687-mg-1687-studio-window-musician-measure-part-5/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/kick-rule.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/rhythm_relationship.h   # + kickNotesV2 rule, kickBassRelationshipV2
src/analysis/rhythm_relationship.cpp                  # rule + v2 check (v1 untouched)
src/analysis/metric_versioned.cpp                     # + groove.kick_bass_alignment_v2 spec and value
src/analysis/metric_relations_data.cpp                # + relations row for the v2 id
tests/core_standalone/kick_rule_check.cpp             # pitch-24 fixture and its key-36 twin
tests/arrangement.cmake                               # registers core.kick_rule_v2
docs/metrics/metric-registry.json, metric catalogue and relations views, composite pins, seam oracle  # regenerated (one appended row)
```

**Structure Decision**: extend the existing versioned family and rhythm-relationship module; no new module.

## Complexity Tracking

None.
