# Review Checklist: An unstored first answer says that a request was sent

**Purpose**: Requirements-quality review for the outside judge (money wording, no resend, nothing-sent case, arrived vs sent, made-up data, plants)
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement well written; it does not mean the work is done. The
builder leaves every item open.

## Requirement Completeness

- [ ] CHK001 - Is the full window text written out word for word for one request, for several, and for no arrived answer? [Completeness, Spec §FR-001, §FR-002, contracts/window-text.md]
- [ ] CHK002 - Does the spec say that the possible charge is named whenever a request was sent and nothing was stored? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK003 - Is the reason (the store's own message) required in every variant? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "arrived" defined so that a sent request without an answer is not counted as arrived? [Clarity, Spec §Clarifications, §FR-002]
- [ ] CHK005 - Is "nothing stored" told apart from MG-4400's case where earlier answers were stored? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Do FR-003 and US2 keep every existing "Not created ... Nothing was sent." text unchanged? [Consistency, Spec §FR-003, US2]
- [ ] CHK007 - Is the core left unchanged consistently (error code and request count), matching the MG-4400 core test? [Consistency, Spec §FR-004, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 - Can SC-003 ("asked exactly as many times as before") be measured with a count of model calls in each test? [Measurability, Spec §SC-003]
- [ ] CHK009 - Does each acceptance scenario name a test and a plant that turns it red? [Acceptance Criteria, Spec §FR-005]

## Non-Functional and Safety

- [ ] CHK010 - Is it stated that nothing is ever sent again by itself and that the Create button behaves as today? [Safety, Spec §FR-001, §FR-004, §Clarifications]
- [ ] CHK011 - Is it stated that tests use a stand-in model and a temporary store only, with no real provider or `claude`? [Assumption, Spec §Assumptions]
- [ ] CHK012 - Is the new wording marked as a default listed for the owner? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes but never changes them.
