# Privacy-provider Requirements Checklist: MG-2515

**Purpose**: Requirements quality for disclosing a changed role model before anything is sent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all compared attributes named (profile, model, mock flag)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the preview's line order stated (change line before size, hash and scope)? [Completeness, Spec §FR-002]
- [x] CHK003 Is the no-change and offline-route behaviour stated? [Coverage, Spec §US1/AC4-5, §FR-002]
- [x] CHK004 Is the announcement's unit (one line per changed role) stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 Is "latest proposal" defined (creation time, then record hash)? [Clarity, Spec §US2/AC3]
- [x] CHK006 Is "role order" defined (the caller's role list)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the label comparison rule stated (exact, case included)? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the wording for an empty model and for a scripted mock defined? [Clarity, Spec §Edge Cases, data-model.md]

## Requirement Consistency

- [x] CHK009 Do the offline cases agree (offline request: no line; role now offline: a line saying nothing is sent)? [Consistency, Spec §US1/AC5, §Edge Cases]
- [x] CHK010 Is FR-004 (describe only) consistent with the no-silent-switch rule? [Consistency, Constitution]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..003 countable? [Measurability, Spec §SC]
- [x] CHK012 Is each planted fault defined with its expected outcome? [Measurability, Spec §FR-005]

## Privacy and Non-Functional

- [x] CHK013 Is it stated that no request text, key or reply appears in any line? [Privacy, Spec §Edge Cases]
- [x] CHK014 Is it stated that the tests use no provider or network? [Privacy, Spec §FR-005]

## Dependencies and Scope

- [x] CHK015 Are MG-455, MG-505 and MG-483 named as the sources of the compared values? [Dependency, Spec §Dependency]
- [x] CHK016 Is the studio display named as a split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.

## Review notes (2026-12-22, per item)

- CHK001: FR-001 (profile, model, mock for the preview); Assumptions (fixed in this commit) say why FR-003 leaves mock out.
- CHK002: FR-002 (change line first, before size and hash).
- CHK003: US1/AC4 (no change) and AC5 (offline route), FR-002.
- CHK004: FR-003 (one line per changed role).
- CHK005: US2/AC3 (creation time, then record hash).
- CHK006: Clarifications Q1 and FR-003 (the caller's role list).
- CHK007: Clarifications Q2 and FR-003 (exact, case included).
- CHK008: Edge Cases (fixed in this commit): empty model, scripted mock and offline wording.
- CHK009: US1/AC5 (offline request: no line) and Edge Cases (role now offline: a line saying nothing is sent) agree.
- CHK010: FR-004 (describe only) is the no-silent-switch rule made visible; nothing is switched.
- CHK011: SC-001..003 are counts.
- CHK012: FR-005 (planted reverted preview and announcement, caught).
- CHK013: Edge Cases (no request text, keys or replies).
- CHK014: FR-005 (no provider, no network).
- CHK015: Dependency line names MG-455, MG-505, MG-483.
- CHK016: Assumptions (studio display is a split).
