# Docs Checklist: CLI backend runbook (MG-1224)

**Purpose**: Unit tests for the requirements of the runbook and its docs check
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Owner-rule coverage

- [x] CHK001 - Are all owner rulings Q2-Q8 and both auth rules (never --bare, refuse with an API-key variable set) listed as required content? [Completeness, Spec §FR-002, SC-003]
- [x] CHK002 - Is each MG-1220..1223 command named as required content? [Completeness, Spec §FR-003]

## Readability

- [x] CHK003 - Is the page size bounded and the plain-English, no-regex rule stated? [Clarity, Spec §FR-001]

## Drift-check precision

- [x] CHK004 - Is it defined which lines are checked (fenced blocks, two tools, continuations joined)? [Clarity, Spec §FR-006, Edge Cases]
- [x] CHK005 - Is "matches the help" defined per tool, including where options must appear? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK006 - Are placeholders vs options and the global `--json` covered? [Edge Case, Spec Edge Cases]
- [x] CHK007 - Are the failure output and the zero-lines case defined? [Completeness, Spec §FR-007]
- [x] CHK008 - Are the planted defects named and counted in a success criterion? [Measurability, Spec §SC-002]

## Pending features

- [x] CHK009 - Is the handling of MG-1209 and MG-1215 (prose only, no command line) stated? [Dependency, Spec §FR-005]
- [x] CHK010 - Is it stated that no real CLI command line appears for copying, and that the check runs only help output? [Security, Spec §FR-007, FR-008, Clarifications]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
