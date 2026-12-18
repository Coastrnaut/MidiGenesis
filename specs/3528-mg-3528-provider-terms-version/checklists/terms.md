# Requirements Checklist: provider terms on paid keys (MG-3528)

**Purpose**: Review the spec, plan and contract for completeness, clarity and safety before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

## Completeness

- [x] CHK001 Are all fields of a key's terms named with their rules? [Completeness, Spec FR-001, FR-004, data-model.md]
- [x] CHK002 Is every refusal code of `studio keys terms` listed with its exit code? [Completeness, contracts/keys-terms.md]
- [x] CHK003 Is the exact refusal message of the preflight specified, naming the fix command? [Completeness, Spec FR-006]
- [x] CHK004 Is the owner-facing note about decision 198 and the Jan 1 API experiments present? [Completeness, Spec header]

## Clarity

- [x] CHK005 Is "paid run" defined so that the check point is unambiguous? [Clarity, Spec Assumptions, Clarifications]
- [x] CHK006 Is "looks like a key" defined by a testable rule? [Clarity, Spec FR-004, research R3]
- [x] CHK007 Is it clear which key is checked on a rollover and that a stop is not checked? [Clarity, Clarifications, research R4]

## Consistency

- [x] CHK008 Do FR-002 (byte-identical old ledgers) and the data model (optional closed object) agree? [Consistency]
- [x] CHK009 Do the clarifications (no GUI editor) and FR-010 agree? [Consistency]

## Safety and privacy

- [x] CHK010 Is it stated that no key text is read, stored, logged or shown, including in tests? [Spec FR-008]
- [x] CHK011 Is it stated that refusal messages never repeat a refused value? [Spec FR-004, contract]
- [x] CHK012 Is it stated that a refused preflight reserves, rolls over, records and sends nothing? [Spec FR-006, Edge Cases]
- [x] CHK013 Is it stated that the CLI subscription route and the factory plans are unaffected? [Spec FR-009, owner note]
- [x] CHK014 Is the offline default kept (terms typed by the person, never fetched)? [Spec Assumptions, plan Constitution Check]

## Acceptance

- [x] CHK015 Does every user story have Given/When/Then scenarios? [Spec User Stories 1-3]
- [x] CHK016 Are the success criteria checkable by tests named in the quickstart? [Spec SC-001..004, quickstart.md]
