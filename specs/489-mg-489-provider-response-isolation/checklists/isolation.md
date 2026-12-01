# Response Isolation Requirements Checklist: MG-489

**Purpose**: Unit tests for the requirements of provider response isolation (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults (no interactive answers): standard depth, PR reviewer, with the focus on untrusted-output handling and regressions.

## Requirement Completeness

- [ ] CHK001 Is every denial category enumerated, each with its code? [Completeness, Spec §FR-002..FR-007]
- [ ] CHK002 Are all bounds listed with defaults and maxima? [Completeness, Spec §Key Entities, data-model]
- [ ] CHK003 Is the injection marker list written out in full? [Completeness, Clarifications Q2]

## Requirement Clarity

- [ ] CHK004 Is "unexpected tool" defined relative to the tools offered in the same request? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the split between isolation (well-formedness, bounds) and the MG-173 schema/semantic validator for structured output stated? [Clarity, Spec §FR-004, Edge Cases]
- [ ] CHK006 Are the allowed and disallowed characters defined exactly? [Clarity, Spec §FR-006, plan]

## Requirement Consistency

- [ ] CHK007 Is the effect on the MG-174 tool-loop repair stated and consistent with the production paths? [Consistency, Clarifications Q1]
- [ ] CHK008 Are the denial failure kind, retryability and usage handling consistent with the budget ledger rules? [Consistency, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are clean-response pass-through cases (fenced JSON, Unicode, the word "ignore" in ordinary use) specified? [Coverage, Spec §Edge Cases]
- [ ] CHK010 Is every bound required to be tested at the limit and one step beyond? [Measurability, Spec §SC-003]
- [ ] CHK011 Is the behaviour for failed provider responses specified? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK012 Is it required that denial messages never echo model text? [Security, Spec §FR-008]
- [ ] CHK013 Is the Qt-free, I/O-free requirement stated? [Architecture, Spec §NFR-001]
- [ ] CHK014 Is regression safety for existing provider suites stated as a requirement? [Regression, Spec §NFR-002]
- [ ] CHK015 Is it stated that limits can be adjusted per chain but never disabled? [Security, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK016 Is the residual risk of a phrase-based screen documented, with the other layers that cover it? [Assumption, Spec §Assumptions]
- [ ] CHK017 Is the divergence from MG-485 recorded? [Dependency, Spec header]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
