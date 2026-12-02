# Reviewer Checklist: Round 4 integration and reconciliation (MG-610)

**Purpose**: Requirements-quality review (honesty, completeness, regression, privacy) before the lead records MG-610
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is the full ID scope (MG-001..MG-610 plus MG-611) stated, including how an absent amendment record changes it? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Are all ten owner hands-on checks named with their mapped ledger IDs? [Completeness, Spec §FR-003, Assumptions]
- [x] CHK003 - Are the handoff's required sections (status, resume, prompt, what changed, open work, owner actions, real-run results, limitations, backlog) enumerated? [Completeness, Spec §FR-008]
- [x] CHK004 - Is the new checkpoint's required content (handoff link, first resume command, next-action line) specified? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 - Is the derived state of an owner check defined unambiguously (when "pass", when "owner-pending")? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "complete" defined in terms of feature states and integrity errors only, with the owner holds named? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the treatment of a check with no mapped sub-gate (Ableton manual import) stated? [Clarity, Clarifications]

## Honesty and Consistency

- [x] CHK008 - Do the requirements forbid counting owner-pending sub-gates or owner checks as passed anywhere in the reports? [Consistency, Spec §FR-002, §FR-003]
- [x] CHK009 - Is the release HOLD required in every Round 4 output and is any release claim excluded? [Consistency, Spec §FR-005]
- [x] CHK010 - Are the Round 4 readiness area semantics consistent with the existing precedence (no-go > pending > hold > go)? [Consistency, Spec §FR-007, Clarifications]
- [x] CHK011 - Is it explicit that this work records no feature and never edits the ledger? [Consistency, Spec §FR-011, Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-002 (incomplete now, complete when MG-607/609/610 pass) be verified objectively on synthetic data? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the minimum number of new handoff self-test defects quantified? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are ledgers without a Round 4 declaration required to behave exactly as before (MG-301/MG-580 regression)? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is a blocked or failed Round 4 feature's reporting specified? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the case of an owner check mapped to a missing ledger ID defined as an integrity error? [Edge Case, Spec §FR-004]

## Non-Functional (privacy, offline, evidence)

- [x] CHK017 - Are privacy constraints for the handoff and checkpoint (no user-profile paths, e-mail addresses or key text) stated? [Non-Functional, Plan §Constitution Check]
- [x] CHK018 - Are offline/no-tag/no-network constraints for the tools stated? [Non-Functional, Spec §FR-011]
- [x] CHK019 - Is the spend figure in the handoff required to be dated and to defer to the spend ledger file? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is the dependency on MG-607 and MG-609 being recorded first documented, with the lead's finishing steps? [Dependency, Spec §Assumptions]

## Notes

- Generated 2026-12-02 by the MG-610 worktree agent; all items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
