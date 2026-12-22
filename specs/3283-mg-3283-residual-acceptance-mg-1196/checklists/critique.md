# Requirements Quality Checklist: MG-3283 facts text and located findings

**Purpose**: Unit tests for the requirements of the s5a facts text and the host-side findings check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the three acceptance rules (location, fact, uncertainty) each defined with what counts? [Completeness, Spec §FR-002, contracts/s5a-findings.md]
- [x] CHK002 Is the fixed list of rejection reasons and their order stated? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK003 Is the facts text defined against the facts command's output? [Completeness, Spec §FR-001]
- [x] CHK004 Is it stated when facts_text, accepted_findings and rejected_findings appear? [Completeness, Clarifications, contracts]

## Requirement Clarity

- [x] CHK005 Is "cites a bar" in free text defined without ambiguity? [Clarity, Clarifications]
- [x] CHK006 Is "unknown fact" defined against the ids this run sent? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 Do FR-005/FR-006 and the clarifications agree that nothing sent, written or frozen changes? [Consistency]
- [x] CHK008 Do the acceptance scenarios and SC-001 give the same counts (1 accepted, 4 rejected)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Is each success criterion countable? [Measurability, Spec §SC-001..SC-004]
- [x] CHK010 Is each residual AC mapped to a named test? [Traceability, research.md R2]

## Scenario, Edge Case and Exception Coverage

- [x] CHK011 Are a missing or empty findings array, a non-object finding and several failing rules covered? [Edge Cases]
- [x] CHK012 Is the not-JSON reply path kept as it was? [Exception Flow, Edge Cases]
- [x] CHK013 Is the planted non-loopback run (zero requests) covered? [Coverage, US1 scenario 2]

## Privacy, Provider and Scope

- [x] CHK014 Is "no real LM Studio, model or network in the tests" stated? [Non-Functional, Spec §FR-007]
- [x] CHK015 Is the real-model run named as an owner step rather than claimed? [Scope, Clarifications, research.md R3]
- [x] CHK016 Is the frozen prompt's gap (no bar or uncertainty asked) recorded as an open point for research? [Assumption, Edge Cases]

## Re-run 2026-12-21 (Skill): empty replies, warning, read-only guarantee

- [x] CHK017 Is the result defined for a reply object with no `findings` array, consistently in Clarifications, Edge Cases and the contract? [Consistency, Spec §Edge Cases, contracts/s5a-findings.md]
- [x] CHK018 Is it stated when the warning appears (some findings rejected) and when it does not (none rejected, or no findings array)? [Clarity, Spec §Edge Cases]
- [x] CHK019 Is the order of reasons for a finding that breaks several rules stated? [Clarity, Spec §Edge Cases, §FR-004]
- [x] CHK020 Is the read-only guarantee measurable (same reply file, hashes record, prompt and request count)? [Measurability, Spec §FR-005]
- [x] CHK021 Is the confidence range (0 to 1) stated with its ends, so that 0 and 1 are known to count? [Clarity, Spec §FR-002]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md, research.md, data-model.md and contracts/: all items met.
- Re-run review 2026-12-21: CHK017-021 met; CHK018 and CHK021 after the spec stated when the warning appears and that
  confidence 0 and 1 both count.
