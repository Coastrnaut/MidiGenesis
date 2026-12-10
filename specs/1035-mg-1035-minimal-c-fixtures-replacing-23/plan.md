# Implementation Plan: MG-1035 Minimal native fixtures replacing the recorded entry archives (F25)

**Branch**: `round8/mg-1033-1035-testlayout` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1035-mg-1035-minimal-c-fixtures-replacing-23/spec.md`

## Summary

Prove that all 23 recorded entry archives are reachable in history (archive bytes at the repack commit `906c105f8`,
unpacked folder and same manifest at its parent), and convert one pilot entry (E07) to fixtures written at test time by
a small native program whose output is byte-identical to the archive. The unchanged E07 test runs on that folder; a
planted behaviour mutant, planted write faults and a missing file all fail; every recorded E07 mutation case finds its
case files; cost is measured. Nothing under `tests/r6/eNN/recorded*`, the registry, pins, dispositions or frozen
records changes; the retirement mapping is `proposed` and the prune stays open until X06.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang as the project's presets), CMake 3.25 `-P` scripts.

**Primary Dependencies**: the core test runner `mg_core_tests` (`mg_test_program`), its test helpers (`mgh::sha256Hex`,
`mgh::writeBytes`, `mgh::Report`), `git` on PATH for the history check (as other governance checks use it).

**Storage**: files only: new `tests/fixtures/native/` sources; outputs below `<build>/r8-native/`.

**Testing**: CTest; new tests `governance.r8_recorded_history`, `governance.r8_recorded_history_selftest`,
`research.r8_e07_native`, `research.r8_e07_native_mutant`, `governance.r8_native_fixture_faults`,
`governance.r8_e07_mutation_groups`, registered in `tests/repo_check/batches/r8-g8.cmake` (and the writer program in
the core runner).

**Target Platform**: Windows x64 of record; Linux and macOS through the same CMake/C++ (no platform code).

**Project Type**: test infrastructure in a desktop/CLI C++ project.

**Performance Goals**: history check under 60 s for 23 archives; native write of E07 under 1 s.

**Constraints**: Qt-free (core runner only); no archive, registry, manifest, pin, disposition or frozen record
changed; no provider, paid run or holdout; folder walks prune `.git`, `.claude`, `build`, `node_modules`, root `out`,
`r6-holdout*`; checks judged by exit code.

**Scale/Scope**: 23 archives (5,577,428 bytes, 14,784 files) proven; 1 entry (E07, 25 files) converted; 22 open.

## Constitution Check

- I Native toolchains: C++ and CMake only; the one-time data generator is a CMake `-P` script. PASS.
- II Local-first deterministic core: no network; outputs deterministic bytes; core stays Qt-free (writer in
  `mg_core_tests`). PASS.
- IV Verified MIDI correctness: no MIDI code changes. N/A.
- V Test-first, evidence-backed: every AC has a named test and an evidence file; negatives planted. PASS.
- VI Honest quality: cost disclosed even when the native form is larger; skip without history is a CTest skip, never a
  pass. PASS.
- VII Provenance: the archives and the frozen manifest stay byte-identical; the native data cites the repack commit and
  the archive sha256. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1035-mg-1035-minimal-c-fixtures-replacing-23/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analyze.md
├── contracts/checks.md
├── checklists/requirements.md, checklists/fixtures.md
└── evidence/  history.txt, native-run.txt, mutant.txt, faults.txt, mutation-groups.txt, cost-samples.tsv,
               retirement-mapping.tsv, open-entries.tsv, changed-files.txt, targeted-tests.txt
```

### Source Code (repository root)

```text
tests/fixtures/native/
├── e07_fixture.cpp            # writer program r8_e07_fixture (mg_core_tests): out dir, --mutant, --fault-after
├── e07_fixture_data.inc       # the 25 E07 files (24 recorded files + manifest) as raw string data, generated once
├── gen_fixture_data.cmake     # one-time generator: archive folder -> .inc (kept for review and re-generation)
├── native_fixtures.cmake      # registrations (included from tests/repo_check/batches/r8-g8.cmake)
├── e07_native.cmake           # -P driver: write, equivalence vs tracked manifest, run E07 (normal and mutant)
├── faults.cmake               # -P driver: planted faults and missing-file run
├── mutation_groups.cmake      # -P driver: MG-978 E07 mutation cases -> case files in the native folder
└── cost.cmake                 # -P driver: 5 samples each of archive extraction and native writing
tests/governance/r8/recorded_history.cmake   # -P history check + self-test
```

**Structure Decision**: a new capability folder `tests/fixtures/native/` (fixtures capability, MG-1033 layout) for the
writer and its drivers; the history check beside the other Round 8 governance checks.

## Complexity Tracking

None. Note: the E07 source form (about 34 KB as text) is larger than its archive (4,470 bytes); the saving is no
binary blob and no extraction at configure time, disclosed in the cost evidence (FR-008).
