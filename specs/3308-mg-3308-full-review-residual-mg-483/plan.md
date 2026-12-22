# Implementation Plan: What importers do with a stored provider profile reference (MG-3308)

**Branch**: `feat/r7-g005-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Tests only. (1) A Qt-free check `provider_reference_import_check` (mg_core_tests) with modes `matrix` (7 reference
inputs x 3 readers: `referencesFromJson`, `parseProviderChoice`, `parseQuickStart`, each cell a fixed outcome; ids
byte-identical when accepted; no secret-like value in any refusal) and `resolve` (accepted references resolve to the
exact profile or to the missing-profile message through `resolveReferences` and `resolveProvider`; a planted resolver
that matches by kind is caught by the same oracle). (2) A Qt test `provider_reference_archive_check` (mg_qt_tests, the
SQLite store) that stores new-song drafts with a provider choice, exports a portable archive, imports it as a new
workspace, and checks the provider choice text is byte-identical and resolves missing on an empty registry.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (ai/provider_profile, composer/quickstart, workspace archive); mg_workspace_qt for the
SQLite store in part 2
**Storage**: in-memory store (part 1); SQLite store in a scratch folder (part 2)
**Testing**: CTest `core.provider_reference_import_matrix`, `core.provider_reference_import_resolve`,
`core.provider_reference_archive_roundtrip`
**Target Platform**: Windows x64 primary, Linux/macOS CI
**Project Type**: tests
**Performance Goals**: each under 60 s
**Constraints**: made-up providers and hosts (`*.invalid`, loopback), fake key-like text only, no network
**Scale/Scope**: 2 test files, 3 registrations

## Constitution Check

- Qt-free core: part 1 links mg_core only; part 2 is a Qt test because the SQLite store is in mg_workspace_qt. PASS
- No credentials in workspaces: the test asserts the archived choice holds only id, kind, origin and model. PASS
- Gated MG-483 folder untouched. PASS
- Goldens unchanged. PASS

## Project Structure

```text
tests/core_standalone/provider_reference_import_check.cpp   # matrix | resolve (Qt-free)
tests/core/r6_archive/provider_reference_archive_check.cpp  # archive round trip (SQLite store)
tests/privacy_provider.cmake                                # registration of part 1
tests/core/CMakeLists.txt                                   # registration of part 2 beside archive_check_check
```

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- core.provider_reference_import_matrix: 21 of 21 cells as research R2 (no reader disagreed; no product change). core.provider_reference_import_resolve: 0 substitutions; planted kind-match resolver caught. core.provider_reference_archive_roundtrip: the provider choice is byte-identical after export and import as a new workspace and resolves composer.provider.missing on an empty registry; no key-like text in the archive. Goldens unchanged.
