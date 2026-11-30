# Parser Requirements Quality Checklist: MG-149 Parser and AST

**Purpose**: Unit tests for the parser requirements (roundtrip, recovery, depth, security, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [grammar](../contracts/text-grammar.md)

Ownership: `[x]` = reviewer judged the requirement quality satisfied. Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Does the grammar cover every text form listed in the MG-147 contract §3 (including multi-chord bars, nested groups, FOLLOW TRACK, SECTIONS lists)? [Completeness, Spec §FR-003, Contract]
- [x] CHK002 - Is a diagnostic code defined for every error class the parser can raise? [Completeness, Contract codes]
- [x] CHK003 - Is the source of the roundtrip oracle (independently produced JSON twins) stated? [Traceability, Research R-149-4]

## Requirement Clarity

- [x] CHK004 - Is the keyword-as-name rule unambiguous for optional-name positions? [Clarity, Clarifications Q1]
- [x] CHK005 - Are recovery synchronization points precisely defined? [Clarity, Clarifications Q2]
- [x] CHK006 - Is "roundtrip canonical AST" defined as byte-identical canonical JSON plus reload equality? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK007 - Are value-notation rules identical between text parsing and JSON loading (single rule set)? [Consistency, Spec §FR-004/FR-005, Clarifications Q4]
- [x] CHK008 - Are default names (`main`) consistent between `HARMONY {}` and `FOLLOW HARMONY`? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Are malformed-case expectations positional (`code@line:col`)? [Measurability, Spec §SC-002]
- [x] CHK010 - Are deep/brace-bomb/oversize refusal time limits numeric? [Measurability, Spec §SC-003]

## Scenario & Edge Case Coverage

- [x] CHK011 - Are missing header, wrong version, duplicate singletons, duplicate block items and unclosed blocks each specified? [Coverage, Spec US2/Edge Cases]
- [x] CHK012 - Is behaviour specified when lexer errors and parser errors co-occur? [Edge Case, Spec Edge Cases]

## Non-Functional: Security, Offline, Locks, Licensing

- [x] CHK013 - Is recursion bounded explicitly, including during recovery? [Security, Spec §FR-007]
- [x] CHK014 - Is it stated that the parser adds no constructs for expressions, includes, paths or network? [Security, MG-147 Contract §6]
- [x] CHK015 - Is it stated that the parser performs no I/O and adds no dependency? [Dependency, Plan]
- [x] CHK016 - Are lock invariants explicitly out of scope for parsing (owned by compiler/patch features)? [Assumption, Gap]

## Evidence & Regression

- [x] CHK017 - Are red-phase evidence and Debug/Release/core regressions required? [Traceability, Spec §SC-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
