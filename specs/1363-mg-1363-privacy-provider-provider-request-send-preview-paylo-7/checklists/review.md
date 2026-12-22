# Review Checklist: MG-1363 ceiling verdict and retained 429

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Are all inputs of the ceiling verdict and every reason it fails named? [Completeness, Spec FR-001]
- [ ] CHK002 Is an "authorized" final turn defined as a setting fixed before the run starts? [Clarity, Spec FR-002]

## Measurability

- [ ] CHK003 Is the expected number of provider calls stated for both final-turn settings? [Measurability, Spec US1]
- [ ] CHK004 Are no replay and no key rollover stated as counts? [Measurability, Spec SC-003]

## Consistency

- [ ] CHK005 Is the "no automatic resend" arm setting consistent between the requirements, the clarifications and the defaults? [Consistency, Spec FR-004, FR-006]

## Edge Cases

- [ ] CHK006 Are the source of the arm wait and the case with no retry-after header defined? [Edge Case, Spec FR-003]
- [ ] CHK007 Are spend refusals and cancellation during the wait defined? [Edge Case, Spec Edge Cases]

## Provider Safety and Replay

- [ ] CHK008 Is replay of stored ledgers and old output stated as unchanged? [Replay, Spec Edge Cases, FR-006]
- [ ] CHK009 Are tests limited to loopback or scripted providers, with mocks never counted as real models? [Safety, Spec FR-006]
- [ ] CHK010 Are consent and the no-silent-switch rule addressed for this change? [Safety, Gap]
- [ ] CHK011 Is the boundary with proactive pacing (MG-1369) explicit? [Scope, Spec Assumptions]
