# Implementation Plan: MG-2511 Actionable explanation of a template screening hit for multilingual wording

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add `explainScreening(text, where)`, `explainTemplateScreening(template)` and `screeningNoticeText(explanations)` beside
the MG-449 screening in the composer module (mg_core, src/composer/templates.cpp). They re-walk the text with the same
rules (hiddenCodePoint, kOverridePhrases, orch::artistReference) and report each hit with its code point name, 1-based
code-point position, reason, writing-system note and fix. `textSafetyIssues` and `templateSafetyIssues` are not changed.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core composer + orchestration (artistReference) | **Storage**: none
**Testing**: CTest `backlog.r8_238.ac01`; existing `composer_templates_check` must stay green | **Project Type**: library
**Constraints**: refusal codes and messages unchanged (SC-002); the hidden character is never echoed.

## Constitution Check

- Qt-free core: composer is an mg_core module. PASS.
- No hidden prompt text / no artist imitation: the screening stays as strict (FR-001). PASS.
- Offline: pure text functions. PASS.

## Project Structure

```text
include/midigenesis/composer/templates.h   # ScreeningExplanation, explainScreening, explainTemplateScreening, screeningNoticeText
src/composer/templates.cpp                 # implementation (same rule helpers)
tests/composer/r8_238_screening_explanation_check.cpp  # or tests/core_standalone if no tests/composer folder
tests/privacy_provider_r7.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
