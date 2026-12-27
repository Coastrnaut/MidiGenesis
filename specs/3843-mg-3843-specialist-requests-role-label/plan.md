# Implementation Plan: Generation specialists' requests carry their role label

**Branch**: `feat/g-theme-findings` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3843-mg-3843-specialist-requests-role-label/spec.md`

## Summary

`runSpecialist` (MG-614, `src/orchestration/specialists/specialist_stage.cpp`) builds its output provenance without a
role, and the commentary request takes its MG-833 label from that provenance (`askProvider` fills an empty
`StructuredRequest::role` from `Provenance::role`). Setting the output provenance role to the specialist role, once the
role is known to be a specialist, labels every request of the five generation specialists (single request and every
tool-loop turn). A new Qt-free check proves the label on the mock requests, on the provider-ledger records, through the
role run summary (label-only cut) and catches a planted empty label.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (no Qt, no network)
**Storage**: in-memory workspace store for the provider-ledger case (`ws::MemoryWorkspaceStore`)
**Testing**: CTest, `mg_core_tests` driver program, new case `core.mg3843_specialist_role_label`
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: desktop app with a Qt-free core library
**Performance Goals**: none (one assignment per role)
**Constraints**: label never serialised or hashed (MG-833); outputs byte-identical; mocks only
**Scale/Scope**: 1 source line, 1 new check (~200 lines), 1 CMake registration

## Constitution Check

- I Native toolchains: no toolchain change. PASS.
- II Offline, deterministic core: Qt-free core change; no network; offline outputs unchanged. PASS.
- III Safe optional integrations: provider path unchanged except the local label. PASS.
- IV MIDI correctness: no MIDI change. PASS.
- V Proportionate verification: one targeted check plus the existing MG-833 and MG-2826 checks. PASS.
- VI Honest claims: mocks are named as mocks; no model-quality claim. PASS.
- VII Provenance and privacy: the label is never sent to a provider. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3843-mg-3843-specialist-requests-role-label/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/role-label.md
└── tasks.md
```

### Source Code (repository root)

```text
src/orchestration/specialists/specialist_stage.cpp   # runSpecialist: provenance role = specialist role
tests/core_standalone/specialist_role_label_check.cpp # new check
tests/ai_song_flow.cmake                              # registers core.mg3843_specialist_role_label
```

**Structure Decision**: fix at the single place that builds the generation specialists' provenance; the check sits
beside the MG-2826 role run report check that it extends.

## Complexity Tracking

None.
