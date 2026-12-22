# Implementation Plan: MG-2216 Claims in the role result (RS-015 residual)

**Branch**: `feat/r7-g046-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu/spec.md`

## Summary

Add a second published role result schema `mg.role.result/2` (the /1 objects plus an optional `claims` array) next to
the unchanged /1 schema. `ingestRoleResultJson` selects the schema from the document's `schema` value, validates
and cleans claims like findings, and returns them in `IngestResult::claims`. A new Qt-free core check proves the
behaviour, the unchanged /1 bytes and catches a planted fault.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core orchestration (result_ingestion), the JSON schema validator `ai::validateJsonSchema`

**Storage**: none

**Testing**: CTest `core.mg2216_role_result_claims` (mg_core_tests program, Qt-free, runs in the core build too)

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: core library

**Performance Goals**: same bounds as findings (64 items, 500 bytes)

**Constraints**: /1 schema dump byte-identical (hash pinned in the test); no prompt, GUI or journal change

**Scale/Scope**: one header, one source file, one test program, interface index regeneration

## Constitution Check

- I Native toolchains: C++ only. PASS
- II Offline Qt-free core: result_ingestion is in mg_core; no Qt, no network. PASS
- III Safe optional integrations: provider answers are still validated against a closed schema; claims are bounded and cleaned. PASS
- IV MIDI correctness: claims change no note; the result hash is the patch hash. PASS
- V Proportionate verification: one core check with 9 cases and a planted fault. PASS
- VI Honest quality: claims are recorded, not treated as verified (Assumptions). PASS
- VII Provenance/privacy: no new data leaves the machine. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/role-result-v2.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/result_ingestion.h   # kRoleResultSchemaIdV2, roleResultSchemaV2(), Claim, IngestResult::claims, kMaxClaims
src/orchestration/result_ingestion.cpp                 # schema V2, schema selection, claim checks
tests/core_standalone/mg2216_claims_check.cpp          # new check
tests/orchestration/CMakeLists.txt                     # core.mg2216_role_result_claims
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new schema literal)
```

**Structure Decision**: a second schema function keeps /1 callers (GUI, real_validation prompts, parallel roles) untouched.

## Complexity Tracking

None.
