# Implementation Plan: The run record names the local model instance that received the brief (MG-2579)

**Branch**: `feat/r7-g006-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`mg::orch::DispatchRecord` gains `origin` (the found profile's canonical origin), set in `RoutedDispatcher::dispatch`
right after the profile is found, and written by `dispatchRecordToJson` under the key `origin`. The returned model id
already comes from the answer (`out.response.model`); the feature proves it is kept as reported and empty when none.
One Qt-free check program `mg2579_run_record_check` with two modes (`instance`, `returned`) backs the CTest names
`backlog.r8_306.ac01` and `backlog.r8_306.ac02`, each with its planted fault.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (orchestration routing, ai provider profile, ScriptedModelProvider)

**Storage**: N/A (records in memory and their JSON form)

**Testing**: CTest, `mg_core_tests` runner, PASS_REGULAR_EXPRESSION "mg2579_run_record_check <mode>: OK"

**Target Platform**: Windows x64 of record; Linux, macOS dev

**Project Type**: desktop application, Qt-free core change

**Performance Goals**: N/A

**Constraints**: Qt-free core; no network (scripted providers); existing record keys unchanged

**Scale/Scope**: about 5 lines of product code, one check program

## Constitution Check

- II Qt-free, offline core: routing stays in mg_core; scripted providers only. PASS
- III No silent fallback or switch: the record now shows which server received each request, which makes any switch
  visible. PASS
- VI Honest records: origin is the accepted address, documented as not verified against the answering program. PASS
- VII Privacy: canonical origin has no path, user info, query or key (makeProviderProfile already refuses them). PASS
- V Proportionate verification: two checks with planted faults. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/routing.h   # DispatchRecord::origin
src/orchestration/routing.cpp                 # set origin; JSON key "origin"
tests/ai/privacy/mg2579_run_record_check.cpp  # new check (modes instance, returned)
tests/privacy_provider_r7.cmake               # backlog.r8_306.ac01 and .ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # two rows
```

**Structure Decision**: the origin sits on the record beside `profileId`, the place every reader of routed records
already looks.

## Complexity Tracking

None.
