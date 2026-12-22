# Review Checklist: MG-1363 ceiling verdict and retained 429

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 Are all inputs of the ceiling verdict and every reason it fails named? [Completeness, Spec FR-001] - met by FR-001 (inputs) and data-model.md (four reasons).
- [x] CHK002 Is an "authorized" final turn defined as a setting fixed before the run starts? [Clarity, Spec FR-002] - met by FR-002 ("authorized it beforehand").

## Measurability

- [x] CHK003 Is the expected number of provider calls stated for both final-turn settings? [Measurability, Spec US1] - met by US1 scenarios 1-2 (limit + 1, limit).
- [x] CHK004 Are no replay and no key rollover stated as counts? [Measurability, Spec SC-003] - met by SC-003 (1 request, 0 key rollovers).

## Consistency

- [x] CHK005 Is the "no automatic resend" arm setting consistent between the requirements, the clarifications and the defaults? [Consistency, Spec FR-004, FR-006] - met after fix: FR-004 and the clarification now name the hold option, off by default, matching plan.md.

## Edge Cases

- [x] CHK006 Are the source of the arm wait and the case with no retry-after header defined? [Edge Case, Spec FR-003] - met by FR-003 and Edge Cases ("no header" = 0).
- [x] CHK007 Are spend refusals and cancellation during the wait defined? [Edge Case, Spec Edge Cases] - met by Edge Cases (spend refusal never resent; cancellation sends nothing).

## Provider Safety and Replay

- [x] CHK008 Is replay of stored ledgers and old output stated as unchanged? [Replay, Spec Edge Cases, FR-006] - met by Edge Cases (old ledgers) and FR-006 (defaults unchanged).
- [x] CHK009 Are tests limited to loopback or scripted providers, with mocks never counted as real models? [Safety, Spec FR-006] - met after fix: FR-006 now says scripted results never count as real-model results.
- [x] CHK010 Are consent and the no-silent-switch rule addressed for this change? [Safety, Gap] - met after fix: Assumptions now state no new send path, consent and no-switch unchanged.
- [x] CHK011 Is the boundary with proactive pacing (MG-1369) explicit? [Scope, Spec Assumptions] - met by Assumptions (pacing from success headers is MG-1369).
