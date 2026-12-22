# Privacy-provider Requirements Checklist: MG-2515

**Purpose**: Requirements quality for disclosing a changed role model before anything is sent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all compared attributes named (profile, model, mock flag)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the preview's line order stated (change line before size, hash and scope)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the no-change and offline-route behaviour stated? [Coverage, Spec §US1/AC4-5, §FR-002]
- [ ] CHK004 Is the announcement's unit (one line per changed role) stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "latest proposal" defined (creation time, then record hash)? [Clarity, Spec §US2/AC3]
- [ ] CHK006 Is "role order" defined (the caller's role list)? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the label comparison rule stated (exact, case included)? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is the wording for an empty model and for a scripted mock defined? [Clarity, Spec §Edge Cases, data-model.md]

## Requirement Consistency

- [ ] CHK009 Do the offline cases agree (offline request: no line; role now offline: a line saying nothing is sent)? [Consistency, Spec §US1/AC5, §Edge Cases]
- [ ] CHK010 Is FR-004 (describe only) consistent with the no-silent-switch rule? [Consistency, Constitution]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..003 countable? [Measurability, Spec §SC]
- [ ] CHK012 Is each planted fault defined with its expected outcome? [Measurability, Spec §FR-005]

## Privacy and Non-Functional

- [ ] CHK013 Is it stated that no request text, key or reply appears in any line? [Privacy, Spec §Edge Cases]
- [ ] CHK014 Is it stated that the tests use no provider or network? [Privacy, Spec §FR-005]

## Dependencies and Scope

- [ ] CHK015 Are MG-455, MG-505 and MG-483 named as the sources of the compared values? [Dependency, Spec §Dependency]
- [ ] CHK016 Is the studio display named as a split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.
