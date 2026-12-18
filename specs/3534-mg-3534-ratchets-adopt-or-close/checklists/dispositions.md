# Dispositions Checklist: Two proposed limits (P3 and P7) are adopted or closed

**Purpose**: Unit tests for the requirements of the MG-3534 record
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Does the spec require one row for each of P3, P7 and the 11 process asks and records, with nothing left out of RP-773? [Completeness, Spec §FR-001, SC-002]
- [x] CHK002 Is the set of allowed states defined, and does it match the states used in research.md? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 Is a home for open asks defined ("Unallocated and held items")? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Are the look-again conditions for P3 and P7 stated as measurable thresholds (minutes, gate count, days, hours)? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "record only" defined so a reader knows nothing is to be built? [Clarity, Spec §Clarifications]
- [x] CHK006 Is it explicit that a check retired by phase 2 D3 is never named as a current holder? [Clarity, Spec §FR-003, US2 scenario 3]

## Requirement Consistency

- [x] CHK007 Do the P3 and P7 reasons agree with the proposals' own acceptance text in the gate-time profile? [Consistency, research.md rows 1-2]
- [x] CHK008 Is the "not adopted" outcome consistent with the stated owner-decision boundary (owner packet card 29, reversible lead decision)? [Consistency, Spec §FR-005, Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-003 (every named test is registered) be checked objectively against `ctest -N`? [Measurability, Spec §SC-003]
- [x] CHK010 Is FR-007 (no new docs file) provable without the retired docs-count test? [Measurability, Spec §SC-004, quickstart]

## Scenario and Edge Case Coverage

- [x] CHK011 Are rows whose source text research cannot open handled (stated from what engineering can see)? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is the no-change rule for gate, CI and tests stated? [Coverage, Spec §FR-006]

## Notes

- Reviewed 2026-12-18 against spec, plan and research: 12/12 met. CHK002 found "not carried" used in research.md
  but missing from FR-001; FR-001 now lists it.
