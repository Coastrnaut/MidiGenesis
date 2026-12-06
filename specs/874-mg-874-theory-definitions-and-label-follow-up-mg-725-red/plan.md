# Implementation Plan: Theory definitions and label follow-up (version 2)

**Branch**: `feat/mg-736-874-theory-impl` (group) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/874-mg-874-theory-definitions-and-label-follow-up-mg-725-red/spec.md`

## Summary

A version 2 theory definitions file (a delta on the frozen version 1, with change log C1-C13) and a version 2
fixture set (139 relabelled worked-example and hard-negative labels, the corrected `we-10c` notes and 17 new
constructed passages, with a manifest), authored and checked by two new actions of the existing experiments fixture
tool `scripts/experiments/validity.py` (which authored version 1), plus a Qt-free C++ load test. Version 1 files are
never touched. No product checker changes.

## Technical Context

**Language/Version**: Python 3.10+ standard library (experiments pipeline, `python -I`), C++20 (MSVC) for the load test.

**Primary Dependencies**: `scripts/experiments/validity.py` helpers (`sha256`, `dumps`, `read_manifest`,
`definitions_sha`); mg_core `theory::voicedPassageFromNotes` (MG-742) and `Json` for the load test.

**Storage**: committed files under `docs/lab/engineering/rounds/round6/contracts/` and `tests/r6/theory/fixtures-v2/`.

**Testing**: CTest `governance.r6_theory_definitions_v2` (`validity.py theory check-v2 --self-test`) and
`core.r6_theory_fixtures_v2_load` (C++, mg_core_tests runner).

**Target Platform**: Windows x64 (Release preset; the core preset runs the core test at the gate).

**Project Type**: definitions document, fixture data and checks.

**Performance Goals**: check-v2 under 30 s; load test under 10 s.

**Constraints**: version 1 byte-identical; deterministic bytes (sorted JSON keys, LF); offline; no reads of the sealed
test split or the holdout; independence rule B5 unaffected (no product checker code changes).

**Scale/Scope**: 139 relabelled labels, 1 corrected notes file, 17 new passages (notes + label each).

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | CMake/CTest registration; Python only in scripts/experiments (owner rule) | pass |
| II Offline deterministic | standard library, fixed bytes, no network | pass |
| III Modular | no engine or product change; load test uses the existing notes API | pass |
| IV MIDI correctness | no MIDI writer change; version 2 ships notes files only (no new .mid) | pass |
| V Test-first evidence | both tests written before the files exist and fail first; evidence under .autonomy/evidence/MG-874/ | pass |
| VI Honest quality | labels by construction; rule text cites the red-team finding; implementation status stated as pending | pass |
| VII Provenance, privacy | constructed passages, no copied music, no user paths | pass |

Post-design re-check: unchanged, all pass.

## Design

### Definitions version 2 (`theory-definitions-v2.md`)

Header (version 2, base = version 1 path and sha256, status frozen at MG-874 pass, readers), change log table
(id, source finding, section, fixtures, implementation status), then sections V1-V13, one per change C1-C13, each
stating the rule text that replaces or adds to version 1 (spec FR-003-FR-015). Where version 2 is silent, version 1
applies.

### Fixture set version 2 (`tests/r6/theory/fixtures-v2/`)

- `dev/<id>.label.json` for the 31 worked examples and 108 hard negatives: the version 1 label with schema
  `mg.theory.fixture_label/2`, `definitions_version: 2`, `definitions_sha256` (and each finding's) = version 2 sha256,
  `base_label_sha256` = sha256 of the version 1 label bytes, and the label content of FR-004/FR-006.
- `dev/we-10c.notes.json`: version 1 notes with `bass_pc` corrected (FR-005); its label also points to it.
- `dev/<new id>.notes.json` and `.label.json` for the 17 new passages of FR-006-FR-014.
- `manifest.json` (schema `mg.theory.fixture_manifest/2`): `definitions` {v1 sha, v2 path and sha}, `base_manifest_sha256`,
  `files` {relative path: sha256}, `set_sha256`, `counts`.

### Authoring and checks

- `validity.py theory write-v2`: builds every version 2 file in memory from version 1 (read only) and the new-passage
  tables, writes them and the manifest.
- `validity.py theory check-v2 [--self-test]`: version 1 definitions and manifest hashes unchanged; version 2 sha equals
  the manifest; change log has C1-C13 with a section each; `no_upper_pair` named; regeneration equals the committed
  files byte for byte and their manifest hashes; label invariants (SC-002); every change-log fixture present; the
  MG-725 dispositions file has a row per deferred finding citing `theory-definitions-v2.md`. Self-test mutations:
  one changed byte of version 2, a removed change-log entry, `no_upper_pair` removed, a label with a rule in both
  lists. Prints `theory definitions v2: OK`.
- `core.r6_theory_fixtures_v2_load`: every `*.notes.json` loads with `voicedPassageFromNotes`; every label parses with
  schema 2 and the SC-002 invariants; file count equals the manifest count. Prints `r6_theory_fixtures_v2_load_check: OK`.

### Files

- New: docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md, tests/r6/theory/fixtures-v2/**,
  tests/r6/theory/fixtures_v2_load_check.cpp.
- Edited: scripts/experiments/validity.py (two actions, one section), tests/governance/CMakeLists.txt,
  tests/core/CMakeLists.txt, docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md (rows).

## Assumptions

- A1 (reversible): version 2 is a delta document.
- A2 (reversible): new passages are 2 bars, written as data tables in validity.py, labelled by construction; no
  generator search and no detector run (the version 1 detector implements version 1 rules only).
- A3: the product and reference checkers implement version 2 later under new ids (lead).

## Known issues

- (Plan time) The Albrecht-Shanahan example of finding 13 waits for MG-876 and is listed as deferred in C10.
- (T001 baselines) Version 1 definitions sha256 c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8; version 1
  manifest sha256 970ddce905b75e92d78b0433014241fe49676b4934d6c3542c6f7d80776df1b5; 31 `we-*` and 108 hard-negative
  labels, 2 `cd.pac_appoggiatura` passages, 12 `hn.cadence_*` labels with `cad.type` in both lists.
- (Implement) The set holds 317 files: 158 notes, 158 labels (141 relabelled, 17 new) and the manifest. Version 2 labels
  keep the version 1 SMF and MGL as `base_files` (paths into the version 1 set) and ship notes only.
- (Implement, reversible) New-passage labels list `scored_rules`; rules outside it are not scored on those passages
  (definitions V2 section "Labels of new passages"). The pair content of each new passage was checked by hand and by a
  small throwaway script written from the definitions text (not the reference or the fixture detector).
- (Implement, reversible) FR-010 reworded to "left inside the ending span" (the dispositions said "left by a non-step";
  the earlier "leap" wording missed the stepwise passing case `lt.passing_away`).

## Project Structure

```text
specs/874-mg-874-theory-definitions-and-label-follow-up-mg-725-red/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/v2-fixture-tool.md
├── checklists/
└── tasks.md
```

**Structure Decision**: data and documents beside version 1; tool actions in the existing fixture tool.

## Complexity Tracking

No constitution violation.
