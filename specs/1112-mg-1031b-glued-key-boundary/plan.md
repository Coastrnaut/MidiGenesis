# Implementation Plan: Glued key tokens in free-text redaction (MG-1031b)

**Branch**: `round8/mg-1079b-followups` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1112-mg-1031b-glued-key-boundary/spec.md`

## Summary

One more pass in the second (MG-1031) stage of `redactPatterns` (`src/ai/secret_scan.cpp`): after the boundary pass of
the third-party key families, a glued pass replaces GitHub, AWS and Slack keys wherever they start and generic `sk-` keys
that start directly after `-` or `_`, keeping the prefix. Failed starts inside a run remember the end of the scanned run
per family so no run is rescanned (linear). The first stage is untouched.

## Technical Context

**Language/Version**: C++20 (MSVC of record)

**Primary Dependencies**: mg_core only (`src/ai/secret_scan.cpp`, its `thirdPartyKeyAt`, `scanToken`, `Out`)

**Storage**: none

**Testing**: `secret_scan_check` cases `golden` (planted glued keys and kept words) and `adversarial` (repeated glued
prefixes, 1 MiB each); `core.redaction_parity` (expected-difference list unchanged or extended with glued keys only);
`core.secret_scan_unicode`, `core.secret_scan_mask`, `core.leak_check` unchanged

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library

**Performance Goals**: each 1 MiB adversarial input within MG-1031's adversarial limit

**Constraints**: first stage byte-identical to the retired passes; planted fake values only

**Scale/Scope**: about 1.5 h

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| II Offline core | mg_core only, no Qt, no network | PASS |
| V Test-first | planted positive and negative cases, adversarial inputs, parity | PASS |
| VI Honest claims | false positives measured on the repository and recorded | PASS |
| VII Privacy | fewer missed keys; fake values only | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/ai/secret_scan.cpp                          (second-stage glued pass)
tests/core_standalone/secret_scan_check.cpp     (golden and adversarial cases)
tests/core_standalone/redaction_parity_check.cpp (only if its expected-difference list needs glued entries)
specs/1112-mg-1031b-glued-key-boundary/evidence/false-positives.md
```

**Structure Decision**: the rule lives beside MG-1031's boundary pass so both stages keep their documented roles.

## Complexity Tracking

No constitution violations.
