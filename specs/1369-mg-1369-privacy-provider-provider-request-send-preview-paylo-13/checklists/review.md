# Review Checklist: MG-1369 pace from rate-limit headers

**Purpose**: Requirements quality for header pacing, the 429 stop and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [ ] CHK001 Is the wait rule stated exactly (which remaining counts trigger a wait and how long)? [Clarity, Spec FR-002]
- [ ] CHK002 Is "the call's worst case" for the token check defined? [Clarity, Gap]
- [ ] CHK003 Are both header families and an unreadable value covered? [Completeness, Spec Edge Cases]
- [ ] CHK004 Is the content of a pace log entry specified? [Completeness, Spec FR-003, Key Entities]
- [ ] CHK005 Is the refusal code and its "nothing sent" meaning stated? [Clarity, Spec FR-004]

## Consistency

- [ ] CHK006 Is the relation to the existing retry count and to MG-1363's hold stated without conflict? [Consistency, Spec Clarifications]
- [ ] CHK007 Is the key-switch rule consistent with the owner's MG-493 rule (switch only on 401/403)? [Consistency, Spec "What already exists"]
- [ ] CHK008 Is the relation to the existing local requests-per-minute pace stated when both are on? [Consistency, Gap]

## Replay and Safety

- [ ] CHK009 Is it stated that the option is off by default and stored limits read as off? [Replay, Spec FR-006]
- [ ] CHK010 Is the replayed call (journal) covered? [Replay, Spec Edge Cases]
- [ ] CHK011 Is cancellation during a pace wait covered? [Edge Case, Gap]
- [ ] CHK012 Are tests limited to scripted providers and a test clock with no spend? [Safety, Spec FR-007]
- [ ] CHK013 Is the fail mode (fixed sleep) given a planted case? [Acceptance, Spec US1 scenario 4, SC-003]
