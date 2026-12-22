# Review Checklist: MG-1365 proxy, local reading, budgeted role calls

**Purpose**: Requirements quality for egress safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness

- [ ] CHK001 Are the conditions under which a proxy may be used stated, including loopback? [Completeness, Spec FR-001]
- [ ] CHK002 Is what the local-share log line holds (and never holds) stated? [Completeness, Spec FR-003, Key Entities]
- [ ] CHK003 Are the budget option's range and default stated? [Completeness, Spec FR-004, Clarifications]

## Clarity and Consistency

- [ ] CHK004 Is "share kept local" defined in a unit the local reading can actually produce? [Clarity, Spec US2, FR-003]
- [ ] CHK005 Is the reversal of MG-1196 for remote hosts stated and marked for an owner ruling? [Consistency, Spec Assumptions]
- [ ] CHK006 Is the interpreter request stated as unchanged, consistent with the local reading? [Consistency, Spec Clarifications]

## Edge Cases

- [ ] CHK007 Is the failure on a network that needs a proxy defined, without a silent retry? [Edge Case, Spec Edge Cases]
- [ ] CHK008 Is the behaviour for replies without usage under a budget defined? [Edge Case, Spec Edge Cases]

## Safety and Replay

- [ ] CHK009 Are old settings, unset budgets and old runs defined to behave as today? [Replay, Spec US3 scenario 3, Edge Cases]
- [ ] CHK010 Are tests limited to loopback fakes and scripted providers? [Safety, Spec FR-005]
- [ ] CHK011 Is the GUI part named as a split and the preview display left to G019? [Scope, Spec Assumptions]
