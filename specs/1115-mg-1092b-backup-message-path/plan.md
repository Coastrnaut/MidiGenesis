# Implementation Plan: Project save backup refusal names the file (MG-1092b)

**Branch**: `round8/mg-1062b-1092b` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1115-mg-1092b-backup-message-path/spec.md`

## Summary

The project file's text save maps the shared atomic writer's `io.backup` failure to a fixed message with no path.
Change that one mapping so the message names the target path in the same quoted form as the `io.open` mapping beside
it, make the reliability test assert the path for every real write failure (removing its FINDING special case), turn
fault map row F40-19 to `covered` and record the closure in this feature's evidence.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on the Linux and macOS development platforms)

**Primary Dependencies**: none new; Qt-free `mg_core` (src/core/project.cpp), shared writer `mg::platform::saveAtomic`

**Storage**: files (project text save with backup)

**Testing**: CTest: `core.r8_reliability_write_real`, `core.r8_reliability_write_faults`, `governance.r8_fault_map`,
`governance.r8_fault_map_planted`, save tests (`core.util_save_atomic_*`, `core.project_large_import`, `core.workspace_legacy_import_standalone`) and every `core.r8_reliability_*` case, through the test token

**Target Platform**: Windows x64 (record), Linux/macOS development

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: none (error path only)

**Constraints**: successful saves byte-identical; other refusal messages byte-identical; no new error codes

**Scale/Scope**: one line of product code, one test edit, one data row, one evidence file

## Constitution Check

- I Native toolchains: no toolchain change. PASS
- II Local-first, deterministic core: change stays in the Qt-free core, no network, deterministic. PASS
- III Modular engines: no engine change. PASS
- IV Verified MIDI correctness: MIDI write path untouched; the test still checks the MIDI refusals. PASS
- V Test-first, evidence-backed: the test assertion is changed first (fails on the old message), then the mapping;
  targeted runs recorded under `evidence/`. PASS
- VI Honest quality: the finding is closed only by an assertion, not by removing the check. PASS
- VII Provenance, privacy: the path is shown to the local person who chose it, as in the existing `io.open` message; no
  log or telemetry change. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1115-mg-1092b-backup-message-path/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/save-refusal-messages.md
├── checklists/
├── evidence/          # findings-closure.md, targeted-tests.md (implement)
└── tasks.md
```

### Source Code (repository root)

```text
src/core/project.cpp                 # writeTextAtomic: io.backup mapping names the path
tests/reliability/rel_write.cpp      # writeReal: FINDING special case removed, path asserted for every case
tests/reliability/fault-map.tsv      # F40-19 gap -> covered (core.r8_reliability_write_real)
```

**Structure Decision**: existing files only; no new source files or CMake changes.

## Design steps

1. Test first: in `writeReal`, replace the `FINDING` branch with the plain `expect(namesPath(...))` for every case.
   With the old mapping the "project save, target is a folder" case fails (proves the test bites).
2. In `writeTextAtomic`, map `io.backup` to `"cannot create backup of '" + path + "'; original preserved"` (`path` is
   the function's UTF-8 argument, as in the `io.open` line).
3. F40-19: status `covered`, tests `core.r8_reliability_write_real`, reason empty, review `pending`; the fault text
   becomes "Project save over a folder: the io.backup refusal names the path".
4. Evidence: `evidence/findings-closure.md` and `evidence/targeted-tests.md`.

## Complexity Tracking

None.
