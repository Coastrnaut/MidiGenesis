# Implementation Plan: Workspace provider-audit hash chain checked by validate (MG-1718)

**Branch**: `feat/g-audit-lab` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/spec.md`

## Summary

Each provider audit row gets a stored chain value (SHA-256 of a fixed text form of its append-time fields plus the
previous chained row's value) and, once linked, a link value. Both stores (in-memory and SQLite) compute them with one
Qt-free core function at append and link time. Migration 0011 adds the two nullable columns. `midigenesis_ws validate`
verifies the chain with one core function and reports `empty`, `intact` or `broken` (problem `audit_chain_broken: ...`).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux and macOS)
**Primary Dependencies**: none new (decision 324); core SHA-256 (`sha256Hex`, core/project.h); Qt 6 Sql only in
`mg_workspace_qt` (unchanged)
**Storage**: workspace SQLite database (`workspace.sqlite`), schema migrations embedded from `src/workspace/schema/*.sql`
**Testing**: Qt Test program through `mg_qt_tests` (offscreen, timeout) plus a core check through `mg_core_tests`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: desktop studio + CLI (single repository)
**Performance Goals**: validate stays linear in audit rows (one hash per row)
**Constraints**: mg_core stays Qt-free; additive migration only; validate read-only; no transcript, prompt or credential
hashed or stored
**Scale/Scope**: audit tables of thousands of rows; one new migration, two store methods, one validate section

## Constitution Check

- I Native toolchains: C++/CMake only, no new dependency. PASS
- II Local-first deterministic core: chain functions in Qt-free mg_core, deterministic, offline. PASS
- III Modular engines and safe integrations: provider paths unchanged; no new outbound connection. PASS
- IV MIDI correctness: not affected. PASS
- V Proportionate verification: one acceptance test with a planted negative (edited row must fail) plus a core check. PASS
- VI Honest claims: the chain is described as tamper-evident for validate, not a signature (spec Assumptions). PASS
- VII Provenance and privacy: only fields the audit already stores are hashed; no transcript. PASS
- Studio 2.0 durability: append-only audit kept; additive migration; old workspaces stay valid (unchained rows). PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/audit-chain.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/store.h           # ProviderAuditRecord: chainHash, linkHash
include/midigenesis/workspace/provider_audit.h  # auditChainText/auditChainHash/auditLinkHash/verifyAuditChain
include/midigenesis/workspace/schema.h          # kSchemaVersion 11
src/workspace/provider_audit.cpp                # chain functions (Qt-free)
src/workspace/schema/0011_provider_audit_chain.sql
src/workspace/schema.cpp                        # pinned SHA-256 of 0011
cmake/MidiGenesisWorkspaceSchema.cmake          # embeds 0011
src/workspace/store.cpp                         # in-memory store computes values
src/workspace_qt/sqlite_store.cpp               # SQLite store computes and reads values
src/cli_ws/ws_cli.cpp                           # validate: auditChain section
tests/workspace_qt/test_ws_cli_audit_chain.cpp  # acceptance test (edited row, intact chain, delete, link, legacy)
tests/workspace_cli.cmake                       # registers test + backlog.cap_0262.ac01_audit_chain_detects_edit
tests touched for the version bump (10 -> 11) where they assert the current version
```

**Structure Decision**: existing layout; the sibling branch feat/g008-workspace edits workspace backup, guard, archive and
fault files plus `src/workspace/service.cpp` and `tests/workspace/CMakeLists.txt`; this plan edits none of those hunks.

## Complexity Tracking

No constitution violations.
