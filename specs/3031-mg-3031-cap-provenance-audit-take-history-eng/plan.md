# Implementation Plan: Take history of a factory song (MG-3031)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only Qt-free function in the orchestration core walks a factory song folder's `attempt-N` folders in order
and gives one entry per attempt: a take link (`attempt-N/song.mid` and its SHA-256, which must equal the post record's
`outputs.midi`) or one no-output reason (`factory.take.not_posted`, `.not_built` with the post record's reason codes,
`.missing`, `.differs`, `.unreadable`). The CLI offers it as `midigenesis factory takes SONG [--json]` beside the other
factory commands. Nothing is written; existing folders read unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (core/json, core/fs, core/project sha256Hex); orchestration factory_post (attempt folder layout)
**Storage**: the existing factory song folder (read only)
**Testing**: CTest; Qt-free mg_core_tests program over planted attempt folders; the CLI command checked in the same test through its JSON output is not needed (core covers the rule); the CLI is checked by the interface index and catalogue regeneration
**Target Platform**: Windows x64 (Linux/macOS dev builds)
**Project Type**: library + CLI
**Performance Goals**: one pass over the attempt folders; a folder of 100 attempts in well under a second
**Constraints**: Qt-free; read only; no provider; no metric rows; new-songs-only does not apply (no stored field)
**Scale/Scope**: one new header/source, one CLI verb, one test, catalogue regeneration

## Constitution Check

- Qt-free core: the function lives in src/orchestration (mg_core). PASS
- Offline, no provider call, no spend. PASS
- Single source of truth: reads the files `factory post` writes; no second record. PASS
- Locks/revisions: not touched (read only). PASS
- Tooling in C++/CMake; no new Python. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3031-mg-3031-cap-provenance-audit-take-history-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/factory-takes.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_takes.h   (new)
src/orchestration/factory_takes.cpp                  (new)
src/cli/factory_post_cli.cpp                         (new verb `takes`)
tests/core_standalone/mg3031_take_history.cpp        (new)
tests/core/CMakeLists.txt                            (registration)
tests/governance/gate_core_step/core-step-dropped-tests.tsv (row)
tests/resources/generated/...                        (catalogue regeneration)
```

**Structure Decision**: a separate file next to factory_post so the other factory files stay untouched apart from the CLI verb.

## Complexity Tracking

None.
