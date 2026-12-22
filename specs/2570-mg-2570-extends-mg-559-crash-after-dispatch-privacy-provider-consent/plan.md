# Implementation Plan: No automatic resend after a failed provider call in the plan path (MG-2570)

**Branch**: `feat/r7-g003-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`requestPlan` (src/ai/ai.cpp), used by `planWithFallback` and `planWithModelFallback` (the studio's Compose plan path),
re-requests after any provider error. A timeout, dropped connection, server error, 401/403 or a rate limit the budget
loop gave up on is therefore sent again up to the attempt limit. This feature ends the provider attempts at the first
failed call (code `plan.retries_exhausted`, message naming the failure and "not resent") and keeps the bounded repair
re-request for replies that arrived but were not valid plans.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (`ai/ai`, `ai/provider`)
**Storage**: none
**Testing**: CTest; core check `backlog.r8_297.ac01` (mg_core_tests program `mg2570_no_resend_check`)
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core Qt-free and network-free; scripted providers only; MG-176/MG-177 retry loop unchanged
**Scale/Scope**: one loop branch, one header comment, one check

## Constitution Check

- II Offline, deterministic core: the change is in mg_core; no network. PASS
- No automatic resend of uncertain requests, no silent fallback: the fallback keeps its announcement and the provider is
  called once. PASS
- V Honest verification: the planted pre-change loop must fail the same assertions. PASS
- Goldens: none change (no golden exercises a provider error in the plan path; research R2). PASS

## Project Structure

```text
src/ai/ai.cpp                                  # requestPlan: stop at the first provider error
include/midigenesis/ai/ai.h                    # requestPlan / planWithFallback comments
tests/core_standalone/mg2570_no_resend_check.cpp   # backlog.r8_297.ac01 (+ planted pre-change loop)
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if dropped)
```

## Complexity Tracking

None.

## Results

- Built mg_core_tests. Targeted run after `git merge main` (19/19 passed): backlog.r8_297.ac01, test_ai,
  test_llm_client, test_budget (analysis C1: the existing budget retry tests, e.g. rateLimitRetriesAreBoundedAndRecorded,
  still pass unchanged), governance checks as for the group.
- Planted fault caught: the pre-change loop (re-request after a provider error) is refused by the same assertions.
- Goldens: none changed.
