# Implementation Plan: `studio validity paraphrase-audit`, `validity plan-fields`, `theory key --batch` (MG-928)

**Branch**: `feat/mg-927-929-validity-sets` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Three per-input pieces of experiment logic move into the Qt-free core. `mg::analysis::paraphrase` ports the MG-713
canonical mentions (`mentions`), the paraphrase audit (`audit_paraphrase`, `para_target_problems`) and the set hash
rule (`para_set_problems`, manifest `set_sha256`); `mg::analysis::planfields` ports the MG-716 plan field extraction
and comparison (`key_parts`, `section_name`, `plan_fields`, `target_fields`, `same`, `compare`). The mentions are
matched by a hand-written scanner (Python lookbehind and Unicode `\b` have no `std::regex` equivalent; the inputs are
ASCII, which the scanner checks). Two studio commands (`validity paraphrase-audit`, `validity plan-fields`) join
`validity critique-set` in `src/cli/studio_validity_sets.cpp`. `theory key` gains `--batch --inputs L --estimator
kk|temperley`: the handler refuses `as` first, then runs the single `theory key --input FILE` command in process
(`studio::run` with the invocation's host and command table) once per listed file, so batch rows are the single
calls by construction; `theory key` becomes song-optional and keeps `studio.usage.song` itself when neither a song
nor `--batch` is given. Equivalence: golden outputs of the Python helpers on development and planted inputs, pinned
in the tests and logged in equivalence.md.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (`mg::Json`, `sha256Hex`, `readText`), mg_studio_cli (`studio::run`, command table),
the py_json writer of MG-927
**Storage**: reads files only; writes nothing
**Testing**: `core.r7_paraphrase_audit`, `core.r7_plan_fields`, `core.r7_key_batch` (one mg_core_tests program with
modes), `cli.r7_paraphrase_audit`, `cli.r7_key_batch` (cmake -P through midigenesis_ws)
**Target Platform**: Windows x64
**Project Type**: core modules + studio CLI commands
**Performance Goals**: audit of 240 paraphrases and a batch of 100 passages each under a few seconds
**Constraints**: Qt-free core; no process launch (batch runs in process); no clock, host or absolute path in results;
the reference key finder (theory_reference/) untouched; Python untouched
**Scale/Scope**: about 600 lines C++, 300 lines tests

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: no draws, no network, Qt-free |
| III Modular engines | pass: no engine touched; the key estimator is reused, not changed |
| IV Verified MIDI correctness | n/a: reads MGL/SMF through the existing loaders |
| V Test-first, evidence | pass: Python goldens on D/P inputs, equivalence log |
| VI Honest quality claims | pass: `as` stays refused; reference estimator not moved (I2) |
| VII Provenance, privacy | pass: base names and list ids only |

Post-design re-check: pass.

## Project Structure

```text
specs/928-mg-928-studio-validity-paraphrase-audit/  spec, plan, research, data-model, quickstart, contracts/, checklists/, tasks, equivalence
include/midigenesis/analysis/paraphrase_audit.h, src/analysis/paraphrase_audit.cpp   # MG-713 mentions + audit + set hash
include/midigenesis/analysis/plan_fields.h, src/analysis/plan_fields.cpp             # MG-716 fields + compare
src/cli/studio_validity_sets.cpp     # validity paraphrase-audit, validity plan-fields
src/cli/studio_theory.cpp            # theory key --batch (song-optional row, catalog params)
tests/r7/validity_sets/paraphrase_plan_key_check.cpp   # core.r7_paraphrase_audit, core.r7_plan_fields, core.r7_key_batch
tests/r7/validity_sets/paraphrase_cli.cmake, key_batch_cli.cmake   # cli tests
tests/r7/validity_sets/fixtures/mg928/       # hand-built plans, list, Python goldens
docs (generated): command catalog page, studio.py api block
```

**Structure Decision**: two small analysis modules rather than one, because plan fields serve E42 and the audit serves
the set check; the batch stays in studio_theory.cpp next to the single command it repeats.

## Complexity Tracking

No constitution violation.
