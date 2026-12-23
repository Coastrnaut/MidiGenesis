# Implementation Plan: Clean refusal of very large imports (MG-2445)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2445-mg-2445-extends-mg-333-legacy-import/spec.md`

## Summary

`ws import` gets one clean refusal, `ws.import.too_large`, for the two size limits on its path: the project file limit
(256 MiB, checked by the core project reader) and the per-song storage limit (64 MiB, the blob store's limit). The legacy
reader (`readLegacy`, mg_core) turns the reader's generic `io.too_large` into the new code with a sentence naming the
limit, and checks the stored song size of every format before returning, so `cmdImport` refuses before the target is
created. The CLI maps the new code to the validation exit (5). Nothing else changes.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang/Apple Clang on dev platforms)

**Primary Dependencies**: mg_core (workspace legacy import, blob store limit, project reader); the `midigenesis_ws` CLI
(src/cli_ws, exit mapping in src/cli/studio/studio_core.cpp). No Qt in the core change.

**Storage**: workspace directory store; unchanged.

**Testing**: CTest program `mg2445_large_import` (tests/workspace_qt) driving `mg::wscli::run`, test `backlog.r8_172.ac01`.

**Target Platform**: Windows x64 (of record), Linux, macOS.

**Project Type**: desktop app with CLI; this change is core + CLI only.

**Performance Goals**: the refusal costs at most one extra serialisation that the import already did (the stored text is
reused for the score hash).

**Constraints**: offline; no path in messages (MG-333 rule); stored songs replay unchanged; no new exit code.

**Scale/Scope**: two refusal points, one exit mapping, one test program.

## Constitution Check

- I Native toolchains: no toolchain change. PASS
- II Offline deterministic core: core stays Qt-free; imports under the limits are byte-identical (same score hash). PASS
- III Modular: change stays in the workspace import module and the CLI exit table. PASS
- IV Verified MIDI correctness: bounded allocation for adversarial large inputs is the point of the feature; the
  over-limit file is never parsed. Originals never overwritten. PASS
- V Proportionate verification: one focused test with a planted revert. PASS
- VI/VII: no claims, no data, no secrets. PASS

Re-check after design: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/2445-mg-2445-extends-mg-333-legacy-import/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/import-too-large.md
└── tasks.md   (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/legacy_import.h   # error list gains ws.import.too_large
src/workspace/legacy_import.cpp                  # project-file limit refusal; stored-song limit refusal (all formats)
src/cli/studio/studio_core.cpp                   # exitCodeFor: ws.import.too_large -> kExitValidation (5)
tests/workspace_qt/mg2445_large_import.cpp       # ac01
tests/qt/CMakeLists.txt                          # registration backlog.r8_172.ac01
```

**Structure Decision**: existing single-project layout; no new module.

## Complexity Tracking

None.
