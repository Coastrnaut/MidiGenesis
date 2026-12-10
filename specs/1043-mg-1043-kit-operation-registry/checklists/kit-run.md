# Requirements Quality Checklist: Kit operation registry, modes and plan (MG-1043)

**Purpose**: Unit tests for the requirements of MG-1043 (order and seeding, no-send modes, environment preflight,
child boundary, parity, cancel, overhead, dependency seams)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Plan order and seeding

- [x] CHK001 Is the order generator specified exactly enough for an independent reimplementation (constants, shuffle direction, modulo rule)? [Clarity, Spec FR-004, contracts/cli.md]
- [x] CHK002 Is the derivation of `brief_seed` defined and recorded in the plan? [Completeness, Spec FR-003a, Clarifications]
- [x] CHK003 Is the attempt id format defined, including uniqueness for replicate arms? [Clarity, Spec FR-003, Edge Cases]
- [x] CHK004 Are pairing keys defined for every pairing value of the definition? [Completeness, data-model.md]
- [x] CHK005 Are plan size limits (arms, briefs) quantified? [Measurability, Spec Edge Cases]
- [x] CHK006 Is tamper detection of the plan specified with its refusal code and timing (before any operation)? [Completeness, Spec FR-005]

## No-send modes and refusal

- [x] CHK007 Is "zero transport" defined by a measurable count for each no-send mode? [Measurability, Spec FR-006, SC-002]
- [x] CHK008 Is the `dry_run` worst-case record defined without invented prices? [Clarity, Spec FR-006, Clarifications]
- [x] CHK009 Are paid and local-model refusals specified with code, timing and attempt status? [Completeness, Spec FR-007]
- [x] CHK010 Is "no hidden path inference" stated as a requirement with evidence (open trace)? [Completeness, Spec FR-008]
- [x] CHK011 Is the labelling of mock results specified so they are never reported as model output? [Clarity, Spec US2]

## Environment preflight

- [x] CHK012 Are pinned and report-only environment fields enumerated? [Completeness, Spec FR-009]
- [x] CHK013 Is the outcome of a pinned mismatch (attempt status, run status, exit code) unambiguous? [Clarity, Spec FR-009]

## Child boundary

- [x] CHK014 Are timeout default and cap quantified? [Measurability, Spec FR-010]
- [x] CHK015 Are timeout, non-zero exit and output-escape outcomes each defined with a status? [Coverage, Spec FR-012]
- [x] CHK016 Is "redacted" defined for recorded stderr? [Clarity, Spec FR-012]
- [x] CHK017 Is the ban on replacing the child with a direct call stated? [Completeness, Spec FR-012]

## Parity, cancel, overhead

- [x] CHK018 Is the result field order documented and the approved-difference format defined? [Completeness, Spec FR-013, data-model.md]
- [x] CHK019 Is the source of the old runner result defined so the test never touches real evidence? [Clarity, Clarifications]
- [x] CHK020 Are recovery requirements defined for a kill during write, including attempts already ok and a running child? [Coverage, Recovery, Spec FR-014]
- [x] CHK021 Is overhead defined as counts with no timing, and is "no evidence skipped" measurable? [Measurability, Spec FR-015, SC-007]

## Failure handling and status

- [x] CHK022 Is the run status rule (`ok` only when all attempts ok) stated? [Clarity, Spec FR-011]
- [x] CHK023 Is the attempt status set closed and are its transitions defined? [Completeness, data-model.md]

## Dependencies and scope

- [x] CHK024 Are the MG-1042, MG-1044, MG-1078 and MG-1109 seams named with what each supplies? [Dependency, Spec Assumptions, FR-018]
- [x] CHK025 Is the RC1 runner code explicitly out of scope? [Scope, Spec Out of Scope]
- [x] CHK026 Are dev-fixture-only and no-provider rules stated for tests? [Completeness, Spec FR-017]
- [x] CHK027 Is Qt-free and network-free operation stated? [Constitution, Spec FR-016]

## Notes

- Fixes made during review: FR-009 (exit 0, run status `not_run`), FR-012 ("redacted" defined, `output_escape`),
  FR-014 (ok attempts never rerun; child killed with parent).
- `/speckit-implement` reads checklist state but does not change it.
