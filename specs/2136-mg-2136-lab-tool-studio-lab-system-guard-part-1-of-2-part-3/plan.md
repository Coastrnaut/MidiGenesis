# Implementation Plan: Fuzzed plans against the validator's rules and locks

**Branch**: `feat/g-lab-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One mg_core_tests check program builds a locked base song, generates 240 seeded line mutations of the base plan and up
to 60 MG-726 grammar-generated plans, runs each through `checkPlan(text, &base)` and re-reads it with an independent
check (load, semantic errors, a strict no-base compile compared with the locked items). An accepted plan that breaks
a rule or a lock is a finding. A second run swaps in a planted validator that skips the base for generated plans and
must produce findings. No product code changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (mgl editor checkPlan, compiler, semantic, grammar_fuzz, sha256)
**Storage**: none (plans are generated in memory)
**Testing**: `backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks` (mg_core_tests mgl_plan_lock_fuzz_core_check)
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: test harness
**Performance Goals**: under 120 s Release (SC-004)
**Constraints**: deterministic for a seed; Qt-free; no files written
**Scale/Scope**: about 300 plans per campaign, two campaigns plus a determinism rerun of the case list

## Constitution Check

- II Local-first deterministic core: seeded, in-memory, no I/O. PASS
- V Proportionate verification: planted fault proves the campaign can fail. PASS
- Qt-free core: the program links mg_core only. PASS

## Project Structure

```text
tests/core_standalone/plan_lock_fuzz_check.cpp     # campaign, independent check, planted validator
tests/core/CMakeLists.txt                          # program + test registration (beside MG-726)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # backlog.* row
```

**Structure Decision**: a test harness, because the acceptance is a guard on the existing validator, not a new product
capability.

## Complexity Tracking

None.
