# Implementation Plan: Compiled revision stores the plan model label and audit id

**Branch**: `feat/mg-1226-1239-workspace` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`CompileRequest` gains an optional `planAuditId`. `compilePlan` resolves it through the MG-490 provider audit log of
the same workspace (row must exist, be completed and name a model) and commits the `mgl_compile` version with a
`PlanOrigin {model, auditId}`. The service stores the origin in the version's `revision.committed` record (new key
`plan_origin`), reads it back into `RevisionMetadata::planOrigin`, and refuses an origin on any other kind
(`ws.service.plan_origin`). The studio revision details and history list print `plan_model` and `plan_audit_id`;
`studio plan apply --plan-audit-id N` passes the id.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace service, plan bridge, provider audit),
studio command family · **Storage**: commit record JSON (no migration) · **Testing**: Qt-free core check
`core.workspace_plan_origin` · **Target Platform**: Windows x64 (record), Linux, macOS · **Project Type**: desktop app
plus command line plus Qt-free core · **Performance Goals**: one audit-row read per compile · **Constraints**: mg_core
Qt-free; only label and id stored; versions without an origin byte-identical to before (the key is written only when
set) · **Scale/Scope**: about 8 files

## Constitution Check

- II deterministic local core: no network; mock provider only in tests. PASS
- V test-first with planted failures: check asserts both fields present (fails a recorder of actor and kind only) and
  absent after a person-typed compile (fails a copier of the last label). PASS
- VI honest claims / VII provenance: mock labels kept verbatim; no transcript stored. PASS
- Studio 2.0: one commit path (the bridge's compile through the service). PASS

## Project Structure

```text
include/midigenesis/workspace/service.h        PlanOrigin; ChangeRequest::planOrigin; RevisionMetadata::planOrigin
src/workspace/service.cpp                      validate, store (plan_origin key), read back
include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp  commitCompiled(..., planOrigin)
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp          CompileRequest::planAuditId; ws.plan.audit
include/midigenesis/workspace/history_search.h, src/workspace/history_search.cpp    HistoryEntry::planOrigin
src/cli/studio/studio_branch.cpp               plan_model / plan_audit_id in revision show and history list
src/cli/studio/studio_plan.cpp, studio_core.cpp --plan-audit-id
tests/core_standalone/workspace_plan_origin_check.cpp, tests/workspace/CMakeLists.txt
```

## Complexity Tracking

None.
