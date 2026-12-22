# Implementation Plan: MG-2302 Mock phrase result marked "not model validation" (extends MG-071)

**Branch**: `feat/r7-g007-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The phrase outcome record (`PhraseOutcome`, MG-066 route, the text-to-MIDI language-model path that remains after MG-138) gains
three fields: `source` (`mock` | `model` | `fallback`), `modelValidation` (true only for `model`) and `validationNote`
("mock result: not model validation" for mock, "fallback: not model validation" for fallback, empty for model). The existing
`usedModel`, `engine` and `log` stay byte-identical. A Qt-free check `backlog.r8_029.ac01` drives the route with scripted
providers and rejects a planted MG-071-state record.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`include/midigenesis/ai/ai.h`, `src/ai/ai.cpp`)

**Storage**: N/A

**Testing**: Qt-free check program `mg2302_mock_phrase_record_check` on mg_core_tests (tests/ai/privacy/), PASS_REGULAR_EXPRESSION
`mg2302_mock_phrase_record_check: OK`, covered by the existing `mg_core_tests.exe` honesty entry

**Target Platform**: all presets (Qt-free)

**Project Type**: library (core)

**Performance Goals**: N/A

**Constraints**: mg_core stays Qt-free; no network; applied notes unchanged

**Scale/Scope**: 3 struct fields, ~6 lines in generatePhraseWithModel, one test (~120 lines)

## Constitution Check

- II Qt-free core, offline: only mg_core changes; scripted providers. Pass.
- VI no unsupported claims: mocks never count as model validation. Pass.
- IV MIDI correctness: notes unchanged (SC-003). Pass. Re-check after design: pass.

## Project Structure

```text
include/midigenesis/ai/ai.h          # PhraseOutcome fields
src/ai/ai.cpp                        # set them in generatePhraseWithModel
tests/ai/privacy/mg2302_mock_phrase_record_check.cpp
tests/privacy_provider_r7.cmake      # registers backlog.r8_029.ac01 (Qt-free part)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for backlog.r8_029.ac01
```

## Complexity Tracking

None.
