# Implementation Plan: Sealing guards for method minimums and varied fields (MG-1876, AC-3 and AC-4)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`op freeze` (MG-752, tools/evidence/op_experiment.cpp) gains an optional `design.json` step before the lock is
written: parse and type-check it; for each named method read its row in scripts/experiments/validated_methods.json
(status validated, `min_clusters`/`min_n`) and compare with the design's `clusters`/`planned_n`; compare every pair of
arms' request payloads by dotted path, refusing differences outside `varied_fields` and identical pairs; refuse any
credential-named field. The lock gains `design_sha256`, `methods` (verdicts) and `arms` (id, request_sha256) only when
the design exists. The runner (tools/evidence/run_prereg.cpp) also compares `design_sha256` when the lock has it.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_evidence (tools/evidence: op_experiment.cpp, run_prereg.cpp, canonjson.h)
**Storage**: experiment folder files (design.json in, prereg.lock.json out)
**Testing**: `cmake -P` check tests/r6/operator/scaffold/experiment_design_guards.cmake registered as
`governance.r6_experiment_design_guards` in tests/r6/operator/client/client.cmake (the MG-752 scaffold helpers)
**Target Platform**: Windows x64 (Linux/macOS build the same tool)
**Project Type**: CLI tool
**Performance Goals**: none (a few small files)
**Constraints**: offline, no provider, no spend; no design.json = unchanged lock; credentials never hashed or echoed
**Scale/Scope**: about 180 lines in 2 tool files, one check script

## Constitution Check

- Tooling in C++/CMake; Python only the existing studio.py forwarder used by the scaffold helpers. PASS
- Offline, 0 USD, no credentials read or stored (credential fields are refused, never hashed). PASS
- Provenance: existing locks and experiments without a design unchanged. PASS
- New refusal codes only, none renamed or reused. PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

```text
tools/evidence/op_experiment.cpp        design step of opFreeze (parse, methods, arms, credentials, lock keys)
tools/evidence/run_prereg.cpp           design_sha256 compared when the lock records it
tests/r6/operator/scaffold/experiment_design_guards.cmake   the check (planted designs)
tests/r6/operator/client/client.cmake   registration (shared list, one row)
tests/r6/end_user_paths/honesty-reasons.json   reviewed entry if the honesty check asks for one
```

**Structure Decision**: extend the existing freeze; no new verb.

## Complexity Tracking

None.
