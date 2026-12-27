# Review Checklist: MG-1369 pace from rate-limit headers

**Purpose**: Requirements quality for header pacing, the 429 stop and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [x] CHK001 Is the wait rule stated exactly (which remaining counts trigger a wait and how long)? [Clarity, Spec FR-002] - met by FR-002 and US1 scenarios 1-2.
- [x] CHK002 Is "the call's worst case" for the token check defined? [Clarity, Gap] - was a gap; FR-002 now defines the worst case (input estimate + requested output limit), matching research R3.
- [x] CHK003 Are both header families and an unreadable value covered? [Completeness, Spec Edge Cases] - met by Edge Cases (missing/unreadable headers, compatible form) and research R1.
- [x] CHK004 Is the content of a pace log entry specified? [Completeness, Spec FR-003, Key Entities] - met by FR-003 and Key Entities (wait in ms, source).
- [x] CHK005 Is the refusal code and its "nothing sent" meaning stated? [Clarity, Spec FR-004] - met by FR-004 and US1 scenario 3 (`budget.pace_header`, nothing sent).

## Consistency

- [x] CHK006 Is the relation to the existing retry count and to MG-1363's hold stated without conflict? [Consistency, Spec Clarifications] - met by Clarifications Q3 (retry count ignored; MG-1363 hold only for the next new call).
- [x] CHK007 Is the key-switch rule consistent with the owner's MG-493 rule (switch only on 401/403)? [Consistency, Spec "What already exists"] - met by "What already exists" and FR-005 (no key switch on 429).
- [x] CHK008 Is the relation to the existing local requests-per-minute pace stated when both are on? [Consistency, Gap] - was a gap; Edge Cases now says the longer of the local and header waits is used and named; contract step 1 updated.

## Replay and Safety

- [x] CHK009 Is it stated that the option is off by default and stored limits read as off? [Replay, Spec FR-006] - met by FR-006 and Clarifications Q1.
- [x] CHK010 Is the replayed call (journal) covered? [Replay, Spec Edge Cases] - met by Edge Cases (replay sends nothing, no pace).
- [x] CHK011 Is cancellation during a pace wait covered? [Edge Case, Gap] - was a gap; Edge Cases now covers cancelling during a pace wait.
- [x] CHK012 Are tests limited to scripted providers and a test clock with no spend? [Safety, Spec FR-007] - met by FR-007.
- [x] CHK013 Is the fail mode (fixed sleep) given a planted case? [Acceptance, Spec US1 scenario 4, SC-003] - met by US1 scenario 4 and SC-003.
