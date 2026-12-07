# Implementation Plan: `studio lab attributes` (MG-923)

**Branch**: `feat/mg-920-923-analysis-outputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

corpus.key_met, corpus.brief_targets, e63 `brief_attrs`/`text_attrs` and the e56/e57/e63 verdict rules are ported to
src/analysis/brief_adherence.cpp (`attributeKeyMet`, `briefTargetsFromAttributes`, `attributesFromBriefTargets`,
`labAttributeVerdicts`). A new studio command file reads the brief, picks the attribute row, runs the existing
adherence instrument (`adherenceInstrumentJson`, the document `studio adherence` prints) on the opened song with the
given or neutral plan, and judges the row with the named rule. Equivalence is shown by a scratchpad step that runs the
unchanged Python functions on real `studio adherence` documents of realised development fixtures and on synthetic
rows; its expected values are pinned as an oracle fixture the CLI test compares with.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 (`python -I`) only to compute the oracle values from the
unchanged corpus/e56/e57/e63 code
**Primary Dependencies**: mg_core (Json, sha256, adherence instrument), mg_studio_cli
**Storage**: none (stdout); oracle and synthetic rows under tests/fixtures/r7/lab_attributes/
**Testing**: `core.r7_lab_attributes` (mg_core_tests program: key_met on hand-written cases with hand-computed
answers, each rule on planted adherence documents shaped from a real one), `cli.r7_lab_attributes` (cmake -P: real
`studio snapshot` of genre fixtures, real `studio adherence` key-presence check, `studio lab attributes` on both hosts
compared with the oracle, refusals)
**Target Platform**: Windows x64
**Project Type**: core analysis + CLI command
**Performance Goals**: one adherence pass per call (well under 1 s for a development song)
**Constraints**: Qt-free core; offline; deterministic; no clock/host/path; no registered or held-out input
**Scale/Scope**: about 400 lines C++, 300 lines of tests

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only for oracle values from the unchanged code |
| II Offline, deterministic core | pass: no network, clock or randomness; Qt-free |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | pass: realised values from the existing adherence instrument |
| V Test-first, evidence | pass: two CTests, oracle, equivalence log |
| VI Honest quality claims | pass: verdicts only, tolerances fixed, nothing stated gives null share |
| VII Provenance, privacy | pass: file names and sha256 only |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/923-mg-923-studio-lab-attributes/  spec, plan, research, data-model, quickstart, equivalence, contracts/, checklists/, tasks
include/midigenesis/analysis/brief_adherence.h   # AttributeRule, attributeKeyMet, briefTargetsFromAttributes,
src/analysis/brief_adherence.cpp                 #   attributesFromBriefTargets, labAttributeVerdicts, kLabNeutralPlan
src/cli/studio_lab_attributes.cpp                # command, schema, catalog row
src/cli/studio_core.h, src/cli/studio_commands.cpp
tests/r7/analysis_outputs/analysis_outputs.cmake # adds the two tests
tests/r7/analysis_outputs/lab_attributes_check.cpp, lab_attributes_cli.cmake
tests/fixtures/r7/lab_attributes/                # synthetic sidecar, brief-targets documents, oracle
docs (generated): command catalog, studio action audit, studio client api block
```

**Structure Decision**: the verdicts sit with the existing brief-adherence code the round plan names, so the realised
values and the verdicts come from one unit; the command reuses the adherence instrument instead of re-deriving the key.

## Complexity Tracking

None.
