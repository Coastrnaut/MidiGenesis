# Implementation Plan: studio theory fixtures check, write-manifest, check-definitions (MG-926)

**Branch**: `feat/mg-924-926-theory-fixtures` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Port validity.py `label_problems`, `key_label_problems`, `count_problems`, `summary`, `check`, `self_test_check`,
`write_manifest`, `pearson_scores`, `definitions_problems` and the `check_definitions` self test (lines 1545-2050) into
the MG-924 module, and expose three studio commands. Problem strings and order equal validity.py's, so a script or test
can compare them literally.

## Technical Context

**Language/Version**: C++20; reference Python validity.py.

**Primary Dependencies**: mg_core: Json, sha256Hex; the MG-924 detector (`detect`), `matchKey`, chord tables and
`generateV1` in the same translation unit.

**Storage**: reads `REPO/tests/r6/theory/fixtures/{dev/*,manifest.json}` and
`REPO/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`; write-manifest writes `DIR/dev/*` and
`DIR/manifest.json`.

**Testing**: `mg_core_tests` program `r7_theory_fixtures_check` (CTest core.r7_theory_fixtures_check): check passes
on the committed tree without regeneration, the planted byte gives `fixture file changed: dev/<name>`, both self tests
report every case, definitions pass, write-manifest output equals the committed manifest and dev files.
cli.r7_theory_fixtures: the three commands through both hosts (outcome, planted copy, usage, missing inputs).

**Performance Goals**: check with regeneration under 10 minutes (it regenerates the 36,264-file test split);
label problems in up to 4 threads, results in path order.

**Constraints**: same strings and order; outcome verdicts with exit 0 (studio exit table); write-manifest refusal
`studio.validation.fixtures` (exit 5); no product checker (I1): the detector and Pearson procedure are validity.py's
frozen ones.

**Scale/Scope**: ~650 lines of C++, three handlers, two tests.

## Constitution Check

- I-VII: no new dependency; Qt-free, offline, deterministic; same module; no MIDI writer change; test-first with
  planted cases; no new quality claim; constructed passages only. PASS

## Project Structure

```text
include/midigenesis/theory/fixtures.h   # + labelProblems, countProblems, checkV1, selfTestCheck, writeManifestV1,
                                        #   definitionsProblems, selfTestDefinitions
src/theory/fixtures_v1.cpp              # + MG-926 section
src/cli/studio_theory_fixtures.cpp      # + rows theory fixtures check | write-manifest | check-definitions
tests/r7/theory_fixtures/r7_theory_fixtures_check.cpp, theory_fixtures_check_cli.cmake, core_tests.cmake, cli_tests.cmake
```

## Complexity Tracking

None.
