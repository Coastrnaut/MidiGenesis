# Lexer Requirements Quality Checklist: MG-148 Lexical grammar

**Purpose**: Unit tests for the lexical-grammar requirements (golden cases, malformed input, caps, security, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [contract](../contracts/lexical-grammar.md)

Ownership: `[x]` = reviewer judged the requirement quality satisfied (not implementation done). Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Is every token kind needed by the MG-147 text forms (including `..` ranges, `|` bars, `[ ]` groups, `=` params) listed? [Completeness, Spec §FR-003, MG-147 Contract §3]
- [x] CHK002 - Is the full reserved keyword set enumerated, including unit words? [Completeness, Spec Clarifications, §FR-004]
- [x] CHK003 - Is a diagnostic code defined for each malformed-input class (string, escape, control char, comment, number, word, UTF-8, non-ASCII, stray char)? [Completeness, Contract]
- [x] CHK004 - Are golden-case storage format and minimum coverage stated? [Completeness, Spec §SC-001, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the dotted-fraction vs range ambiguity (`1/4..` vs `1/4..1/2`) resolved by an explicit rule? [Clarity, Contract `dots`]
- [x] CHK006 - Is the column unit (code points, tab = 1, BOM ignored) and line-ending handling unambiguous? [Clarity, Spec §FR-002]
- [x] CHK007 - Is it explicit that fraction validity (meter vs duration vs beat) is not decided by the lexer? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 - Are word length (64) and identifier length in MG-147 consistent? [Consistency]
- [x] CHK009 - Is the string cap (4096 bytes) consistent with the MG-147 title cap (256 bytes) by assigning the narrower check to the parser/schema? [Consistency, Assumption]

## Acceptance Criteria Quality

- [x] CHK010 - Are malformed cases expected at exact `line:col`, making SC-002 objectively checkable? [Measurability, Spec §SC-002]
- [x] CHK011 - Is the random-input robustness criterion quantified (count, determinism, bounds)? [Measurability, Spec §SC-004]

## Scenario & Edge Case Coverage

- [x] CHK012 - Are recovery requirements stated (lexing continues after an error, erroneous lexemes yield no token)? [Coverage, Clarifications Q2]
- [x] CHK013 - Are empty, comment-only, BOM and mixed line-ending inputs covered? [Edge Case, Spec Edge Cases]

## Non-Functional: Security, Offline, Locks, Licensing

- [x] CHK014 - Are path/shell/expression characters explicitly lexical errors? [Security, Spec §FR-011]
- [x] CHK015 - Is it stated that the lexer performs no I/O and adds no dependency (offline default, MIT)? [Dependency, Plan]
- [x] CHK016 - Is it recorded that lock invariants are out of scope for lexing (no score access)? [Gap, Assumption]
- [x] CHK017 - Are all resource caps numeric and each paired with a refusal code? [Clarity, Spec §FR-010]

## Evidence & Regression

- [x] CHK018 - Are red-phase evidence and Debug/Release/core regressions required? [Traceability, Constitution V, Spec §SC-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
