# Envelope Requirements Quality Checklist: MG-320 Canonical revision envelope

**Purpose**: Reviewer-owned unit tests for the envelope requirements (completeness of the token, no recompilation,
canonical form, invariants, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Does the envelope cover every element of the autocreator.md revision token (score, canonical AST or detached state, constraints, locks, stable IDs, sequence)? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 - Are the canonical bytes of every component specified exactly? [Completeness, contracts/envelope-api.md]
- [x] CHK003 - Are all invariant violations given error codes? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "detached" defined (plan kept only as reference, reason required)? [Clarity, Spec §FR-001, §FR-006]
- [x] CHK005 - Is "independent hash" defined (separate implementation in the oracle) rather than implied? [Clarity, Spec §FR-008]
- [x] CHK006 - Is it explicit that the unsaved editor draft is not part of a version? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 - Do component hash columns and plan_state values match the MG-319 revisions table? [Consistency, contracts/envelope-api.md]
- [x] CHK008 - Is reuse of the existing lock invariant and constraint validation required rather than new logic? [Consistency, Spec §FR-004, §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 - Is per-component sensitivity measurable (exactly that component and the fingerprint change)? [Measurability, Spec §SC-001]
- [x] CHK010 - Is "no recompilation" verifiable (byte equality with the edit)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are missing, altered and non-canonical stored components addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is ABA (same content, new sequence) addressed? [Edge Case, Spec §US3]
- [x] CHK013 - Are edits to locked material addressed? [Exception Flow, Spec §US2]

## Non-Functional and Regression

- [x] CHK014 - Is the core-only/Qt-free requirement explicit? [Regression, Spec §FR-009]
- [x] CHK015 - Is preservation of existing orchestration behaviour required for the shared refactor? [Regression, plan.md Complexity Tracking]
- [x] CHK016 - Is the golden-hash change policy (version explicitly) stated? [Governance, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spec cross-checked against the feature's checker or native tests and its research note.
