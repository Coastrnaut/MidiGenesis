# Implementation Plan: Versioned cadence routes, two-mode audition and cadence closure (MG-2710)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

No frozen checker code changes. The version 2 entry point (checkers_cadence_v2.cpp, not in seam-metrics.frozen.json) counts note starts
only in `off_grid_notes_after_pre1`; it is the exception that spec FR-006 names, and no stored result holds the old number. Part A (US1) wires the existing MG-877 entry point
`theory::checkCadencesDefinitionsV2` (include/midigenesis/theory/checkers_cadence_v2.h) and the MG-890 option
`CadenceOptions::voiceSeparation` (include/midigenesis/theory/checkers_harmony.h:66-72) into `studio theory check`
(src/cli/studio/studio_theory.cpp, cadence family at lines 300-320; input kind from `realisationOf`, line 112;
`checker_version` text at line 696; params schema near lines 729-742). Part B (US2, US3) adds a pure function
`theory::auditionCadences(const CadenceResult&, const Composition&)` in a new src/theory/cadence_audition.cpp (header
include/midigenesis/theory/cadence_audition.h) that reads only the two `CadenceModeReport`s (findings, evidence
`labels.penultimate/final` written at checkers_harmony.cpp:1030-1033, `key`, `notApplicable`, `coverageFloor`) and the
chord-map key in effect at each tick (the song's declared key map, as FR-004 of MG-753 reads it). The studio adds it
under `--audition`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core theory, studio CLI | **Storage**: none | **Testing**:
`backlog.r8_437.ac01` CLI script tests/r6/theory/cli/theory_mg2710_cli.cmake registered in tests/cli/CMakeLists.txt beside
the MG-2700 loop (~line 1206); `backlog.r8_437.ac02`, `ac03` from tests/r6/theory/cadence/mg2710_audition_check.cpp
registered in tests/core/CMakeLists.txt after the MG-753 loop (~line 358) | **Target Platform**: Windows of record, Linux,
macOS | **Project Type**: desktop + CLI | **Performance Goals**: none | **Constraints**: frozen MG-756 seam code map
(checker, key estimator, seam code) untouched; default CLI bytes unchanged | **Scale/Scope**: about 3 h

## Constitution Check

Qt-free core PASS (new file in src/theory); offline PASS; no metric, registry, seam or CHART change PASS (HC seam count
and NA-0937 left to a ruling, spec FR-006); stored songs unchanged PASS; frozen records untouched PASS.

## Design notes

- Studio option checks: `--cadence-definitions`, `--preprocessing`, `--voice-separation`, `--audition` need `cad.type` in
  the selected rules, else `studio.usage.cadence_options`; `--preprocessing` needs `--cadence-definitions 2`;
  `--voice-separation sep/1` works with either version (spec FR-001).
- **The 79 of gate 2** (2026-12-24): the earlier version showed the length of `applyPre1`'s list `offGridOnsets`, which also holds
  the onsets of notes whose end stays off the grid. Every start was moved by at most 20 ticks and `pre/1` reaches 30, so with the song's own starts on the grid all 79
  were ends; the reading itself was not diagnostic (its guard reads starts only). Its shift of +20 was also half way between grid
  points 40 ticks apart (80 and 120), so a note could snap to the wrong one.
- Version 2 input kind: `realisation.source == "mgl_plan"` -> `CheckInput::Score`, for which `pre/1` is not passed on (the earlier
  version passed it on, against US1 scenario 5), else `Performed`. Performed without
  `pre/1` -> the entry point's `theory.preprocessing_missing`, written as the cadence family error (rule outcome refused).
- The version 2 family is `toJson(CadenceV2Result)` (adds `definitions_version`, `definitions_sha256`, `preprocessing`,
  `off_grid_notes_after_pre1`); the mode reports already carry `quantisation_guard` and `voice_separation`.
- Audition rows: union of finding ticks of both modes plus tick-level not-applicable entries; ambiguity order as spec
  US2 scenario 2; closure map PAC/IAC/PC closed, HC/DC open, none none; `agree` null unless both modes have a finding.
- `checker_version` belongs to `theory export-notes`, which takes no cadence option, and is unchanged.

## Project Structure

```text
include/midigenesis/theory/cadence_audition.h (new), src/theory/cadence_audition.cpp (new)
src/cli/studio/studio_theory.cpp, docs/cli/README.md (theory check options)
tests/r6/theory/cadence/mg2710_audition_check.cpp (new), tests/core/CMakeLists.txt
tests/r6/theory/cli/theory_mg2710_cli.cmake (new), tests/cli/CMakeLists.txt
tests/resources/generated/reference/interfaces/interface-index.json (studio schema change)
```

## Complexity Tracking

None. Split proposed: MG-2710a US1 (1.5 h), MG-2710b US2+US3 (1.5 h).
