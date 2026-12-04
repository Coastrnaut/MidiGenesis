# Reconciliation Requirements Quality Checklist: Round 5 integration and reconciliation (MG-643)

**Purpose**: Unit tests for the requirements of the Round 5 handoff, its checker and the reconciliation's Round 5 summary
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not
mean implementation is complete. Generated unchecked; evaluated item by item at the close-out review (2026-12-04) against spec.md, plan.md and
contracts/round5-handoff-check.md after the Session 2026-12-04 spec fixes (status use conditions, "current" defined,
R13 rule, per-rule self-test minimum, measurable NFR-002, evidence location, resolved MG-642 divergence).

## Requirement Completeness

- [x] CHK001 - Are all eight required handoff sections named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the full set of Round 5 IDs (MG-612..MG-643) defined as the table scope, including MG-643 itself? [Completeness, Spec §FR-002]
- [x] CHK003 - Are every owner hold and owner check the handoff must name listed (OD-4, MG-642 cap, MG-621, MG-609, the three Round 5 owner-check keys)? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the lead-only end-of-round steps (merge, real run, gate, record, regenerate) documented as non-goals with exact commands to hand over? [Completeness, Spec §Non-goals]
- [x] CHK005 - Does the Round 5 summary requirement name every field (span, states, open, sub-gates, owner checks, hold, result)? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is each allowed status defined with the condition under which it may be used? [Clarity, Spec §FR-002, §FR-003]
- [x] CHK007 - Is "merged" defined by an objective, branch-independent criterion? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the derived owner-check state rule (pass vs owner-pending, no mapped sub-gate) unambiguous? [Clarity, Spec §FR-008]
- [x] CHK009 - Is "current" for the handoff and reconciliation defined (what makes them stale)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK010 - Are the Round 5 owner-check rules consistent with the Round 4 rules (R13, not_applicable needs a note)? [Consistency, Spec §FR-008]
- [x] CHK011 - Is the `owner hold` status for MG-621 consistent with FR-003's pass-claim rule? [Consistency, Spec §Clarifications]
- [x] CHK012 - Does the release-hold requirement agree across the handoff, the summary and SC-005? [Consistency, Spec §FR-005, §SC-005]

## Acceptance Criteria Quality

- [x] CHK013 - Is "0 pass claims ahead of the ledger" objectively measurable by the checker? [Measurability, Spec §SC-002]
- [x] CHK014 - Is the minimum number of self-test defects stated and tied to the rules? [Measurability, Spec §SC-003]
- [x] CHK015 - Is the plan acceptance "every Round 5 record is pass or an explicit owner hold" traceable to a lead step rather than claimed by this work? [Traceability, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are requirements defined for a ledger without the Round 5 declaration? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are requirements defined for a ledger record that is blocked or failed? [Exception Flow, Spec §FR-003]
- [x] CHK018 - Is the behaviour defined when the ledger moves ahead of the handoff (recorded pass, branch merged since)? [Recovery, Spec §FR-004]
- [x] CHK019 - Is the case of an owner check mapped to an ID absent from the ledger covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK020 - Are privacy constraints (no e-mail, no user-profile path, no attribution) specified for the handoff? [Security, Spec §FR-006, §FR-007]
- [x] CHK021 - Is the offline, read-only, no-tag constraint stated for both tools? [Security, Spec §FR-010, §NFR-001]
- [x] CHK022 - Is regression preservation of Round 1..4 reconciliation output stated measurably? [Regression, Spec §NFR-002]

## Dependencies and Assumptions

- [x] CHK023 - Is the dependency on the unrecorded predecessor MG-642 documented as a divergence? [Dependency, Spec §Assumptions]
- [x] CHK024 - Is the assumption that the spend ledger file is authoritative over handoff figures recorded? [Assumption, Spec §Edge Cases]
- [x] CHK025 - Is the evidence location for red/green logs and lead commands specified? [Gap, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
