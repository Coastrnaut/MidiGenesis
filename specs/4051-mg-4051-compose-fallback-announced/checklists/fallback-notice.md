# Fallback Announcement Requirements Checklist: MG-4051

**Purpose**: Requirements quality of the Compose fallback announcement (both routes, failure kinds, notice, status, no resend)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met. `/speckit-implement` reads these markers; it does not change them.

## Requirement Completeness

- [x] CHK001 Are both Compose routes (Claude, local model) named as in scope? [Completeness, Spec §US1, §US2]
- [x] CHK002 Are the failure kinds to announce named (timeout, refusal, rejected plan)? [Completeness, Spec §Input, §US1]
- [x] CHK003 Is the content of the notice specified (the failure, the request count, offline making, nothing sent again)? [Completeness, Spec §FR-001]
- [x] CHK004 Is the status bar text requirement stated beyond the single word? [Completeness, Spec §FR-002]
- [x] CHK005 Is every writer of the fallback reason required to be listed (AC-2)? [Completeness, Spec §FR-005; research R2]

## Requirement Clarity

- [x] CHK006 Is "nothing was sent again" defined for the local route's repair retry? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "one notice" quantified (exactly one per failed plan)? [Clarity, Spec §FR-001, §SC-001]
- [x] CHK008 Is the failure naming defined as the failure code (and kind or message)? [Clarity, Spec §FR-003; data-model]

## Requirement Consistency

- [x] CHK009 Do the notice wording in the data model and the contract table agree? [Consistency, data-model, contracts/fallback-notice.md]
- [x] CHK010 Is keeping the existing note substrings consistent with existing readers? [Consistency, Spec §Assumptions; plan Constraints]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..003 countable (notice count, request count, zero notices)? [Measurability, Spec §SC]
- [x] CHK012 Is the planted fault stated and expected to fail the test? [Acceptance, Spec §FR-006; quickstart]

## Scenario Coverage

- [x] CHK013 Are the no-provider and successful-plan cases specified as no notice? [Coverage, Spec §Edge Cases, §SC-003]
- [x] CHK014 Is the cancelled plan specified (not announced as a fallback)? [Coverage, Spec §Edge Cases; contract]
- [x] CHK015 Is the person's-way test (studio window, real chain, MOCK adapter) required? [Coverage, Spec §FR-006]

## Non-Functional and Dependencies

- [x] CHK016 Is the no-network / MOCK-labelled constraint stated? [Non-functional, plan Constraints]
- [x] CHK017 Is the Qt-free core boundary respected by the planned change? [Constitution, plan Constitution Check]
- [x] CHK018 Is the dependency on MG-2570 (no resend rule) recorded? [Dependency, Spec §Input]
- [x] CHK019 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 23 (reader EE at 4af90482cd): docs/guides/ai-composer.md:10-13, :58-59, :1338-1345 and :161; no change

## Notes

- Reviewed 2026-12-22 against spec, plan, data model and contract; 18/18 met.
