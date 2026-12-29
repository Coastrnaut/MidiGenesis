# Review Checklist: MG-1365 proxy, local reading, budgeted role calls

**Purpose**: Requirements quality for egress safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness

- [x] CHK001 Are the conditions under which a proxy may be used stated, including loopback? [Completeness, Spec FR-001] - met by FR-001 (never for this computer or an approved LAN server; an approved remote host keeps this computer's settings) and Edge Cases.
- [x] CHK002 Is what the local-share log line holds (and never holds) stated? [Completeness, Spec FR-003, Key Entities] - met by Key Entities (counts and share, no words).
- [x] CHK003 Are the budget option's range and default stated? [Completeness, Spec FR-004, Clarifications] - met by Clarifications (off by default, minimum 128) and contracts (1..65536).

## Clarity and Consistency

- [x] CHK004 Is "share kept local" defined in a unit the local reading can actually produce? [Clarity, Spec US2, FR-003] - met after fix: share is now explicit fields over all brief fields, matching what the local reading records.
- [x] CHK005 Is the relation to MG-1196 for remote hosts stated, and the open question marked for the owner? [Consistency, Spec Assumptions] - met by FR-001 and Assumptions (the rule stands; skipping the proxy is parked for the owner).
- [x] CHK006 Is the interpreter request stated as unchanged, consistent with the local reading? [Consistency, Spec Clarifications] - met by Clarifications Q1 (request text unchanged).

## Edge Cases

- [x] CHK007 Is the failure on a network that needs a proxy defined, without a silent retry? [Edge Case, Spec Edge Cases] - met by FR-001 (an approved remote host keeps this computer's proxy settings, so such a network works as before; nothing new is retried).
- [x] CHK008 Is the behaviour for replies without usage under a budget defined? [Edge Case, Spec Edge Cases] - met by Edge Cases (tools withheld from then on, MG-1954 rule).

## Safety and Replay

- [x] CHK009 Are old settings, unset budgets and old runs defined to behave as today? [Replay, Spec US3 scenario 3, Edge Cases] - met by US3 scenario 3 and Edge Cases (old settings read as off).
- [x] CHK010 Are tests limited to loopback fakes and scripted providers? [Safety, Spec FR-005] - met by FR-005.
- [x] CHK011 Is the GUI part named as a split and the preview display left to G019? [Scope, Spec Assumptions] - met by Assumptions (GUI split; G019 owns the preview).
