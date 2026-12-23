# Implementation Plan: MG-2984 Attempt response class

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function classifies one provider response (one attempt) into one of six classes and records the served model as
reported, the requested model, the runtime (provider kind, mock flag, provider name, attempt time) and the visible byte count
with the tool call count. A synthetic-fixture check proves it against an independent oracle and rejects two planted records.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai provider contract), no Qt, no network
**Storage**: none | **Testing**: CTest `backlog.mg2984.ac01` on mg_core_tests | **Target Platform**: Windows x64 (Linux/macOS CI)
**Project Type**: library | **Constraints**: no change to existing records or outputs; hidden content blocks never read
**Scale/Scope**: 1 header, 1 source, 1 test

## Constitution Check

- Qt-free core: new file in src/ai (mg_core). PASS
- Offline, no provider: classification of a response value only; the test uses synthetic responses, no key. PASS
- Mocks never count as real models: a mock response always reads runtime kind `mock`, mock true (FR-003). PASS
- Privacy: no prompt, answer text or reasoning is copied into the record; only sizes, names and codes. PASS
- Historical outputs: nothing existing changes. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/attempt_class.h      AttemptResponseClass, classifyAttemptResponse(), attemptResponseClassToJson()
src/ai/attempt_class.cpp                    implementation
tests/ai/privacy/mg2984_attempt_class_check.cpp
tests/privacy_provider_r7.cmake             registers backlog.mg2984.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv   sorted row
```

New source files are picked up by the src/ glob after a re-configure. Kept apart from workspace/retry_policy.* (MG-372) so
no passed feature's file changes.

## Complexity Tracking

None.
