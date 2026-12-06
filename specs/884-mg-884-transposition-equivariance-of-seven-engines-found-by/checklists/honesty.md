# Metamorphic Suite Honesty Checklist: Transposition equivariance of seven engines (MG-884)

**Purpose**: Unit tests for the requirements of the exemption route (exemptions, bounds, recorded verdicts)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.
Autonomous run: depth standard, audience PR reviewer, focus exemptions/bounds and recorded verdicts (defaults).

## Requirement Completeness

- [ ] CHK001 Are all seven engines named with their reason source documented? [Completeness, Spec §FR-001, research R2]
- [ ] CHK002 Is each bound kind defined with exactly what must match and what may differ? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the bound parameters chosen per engine documented (range, octaves, moved or fixed)? [Completeness, data-model]
- [ ] CHK004 Is the recorded form of an exemption (fields, which rows) specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "tightest kind that holds" defined by an order or by the probe evidence? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "stale exemption" defined in measurable terms (exact relation holds on every applied case)? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the bound violation report content (engine, shift, first note) specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do the Clarifications (verdict stays `fails`) and FR-005 agree with SC-001's "0 unexplained failures"? [Consistency]
- [ ] CHK009 Does the four-kind FR-002 agree with the clarification that added `voicing` and with the "three kinds" wording elsewhere? [Consistency, Spec §Clarifications]
- [ ] CHK010 Is "285 engine rows unchanged" (SC-002) consistent with 292 engines times two relations? [Consistency, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are inapplicable cases and engine errors excluded from the bound and kept as failures respectively? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is an exemption whose engine is missing from the catalog addressed? [Edge Case, Gap]
- [ ] CHK013 Are planted self-tests required for each refusal (unexplained, stale, bound violation)? [Coverage, Spec §FR-004, SC-003]

## Dependencies and Assumptions

- [ ] CHK014 Is the no-engine-change decision recorded as reversible with its alternative? [Assumption, Spec §Assumptions]
- [ ] CHK015 Is the golden change (seven rows of verdicts.json) stated explicitly? [Traceability, plan Constitution Check]
