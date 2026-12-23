# Implementation Plan: MG-2356 Privacy notice tied to the current policy, the rights condition and the sent song parts

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three Qt-free additions to the MG-591 privacy notice (`describeWhatIsSent`, mg_core): (1) `noticeStaleIds` rebuilds the
notice from the current inputs and returns the ids of lines that differ; (2) an `importedMaterial` input flag (default off)
adds the `send_rights` line after `score_context`; (3) `noticeDisclosureGaps` maps the MG-2480 summary rows
(`summaryContextFields` over the minimalScoreContext text) to the words the notice must contain and returns the parts left
out. One check program registers `backlog.mg2356.ac01..ac03`.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets) | **Primary Dependencies**: mg_core only (no Qt, no network)
**Storage**: none (pure functions) | **Testing**: CTest, one `mg_core_tests` program, three test names
**Target Platform**: Windows x64 (Linux/macOS dev builds unaffected) | **Project Type**: library (mg_core)
**Performance Goals**: n/a (a notice has under 20 lines) | **Constraints**: default notice byte-identical (FR-003)
**Scale/Scope**: ~120 lines of product code, one test file

## Constitution Check

- Qt-free core: the code lives in src/ai/consent (mg_core); no Qt include. PASS.
- Offline default, no outbound connection, no key read: the functions are pure; tests use synthetic songs. PASS.
- Consent and no silent fallback: unchanged; the rights line only describes the existing MG-3449 confirmation. PASS.
- Retention/deletion never removes musical work: nothing is written or deleted. PASS.
- Historical fixtures: default notice unchanged, so existing MG-591/2355 goldens stay. PASS.

## Project Structure

```text
include/midigenesis/ai/privacy_summary.h     # + importedMaterial input, noticeStaleIds, noticeDisclosureGaps
src/ai/consent/privacy_summary.cpp           # + send_rights line, the two checks
tests/ai/privacy/mg2356_notice_check.cpp     # new check program (ac01, ac02, ac03 modes)
tests/privacy_provider_r7.cmake              # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # three sorted rows
```

**Structure Decision**: extend the existing notice module rather than adding a new one, so the checks share its code.

## Complexity Tracking

None.
