# Review Checklist: MG-1364 outbound request guards

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 Are every refusal condition of a resend and the "at most once" rule stated? [Completeness, Spec FR-001] - met by FR-001 and US1 scenarios 1-3 (no key, closed record, used key).
- [x] CHK002 Does a resend have the same consent, cap and reservation requirements as a first send? [Gap, Spec FR-001] - met after fix: FR-001 now requires the same consent, cap and reservation as a first send.
- [x] CHK003 Is the list of request fields a payload declaration may name defined? [Completeness, Spec FR-002] - met by Clarifications (default = fields sent today) and plan.md PayloadField list.

## Clarity

- [x] CHK004 Is the meaning of "idempotency" and "status check" defined without claiming a provider feature? [Clarity, Spec Assumptions] - met by Assumptions (local call record, MidiGenesis resend key, nothing new sent to the provider).
- [x] CHK005 Is the set of tempo and mood words fixed and reviewable? [Clarity, Spec Clarifications] - met by Clarifications (fixed reviewed list, not a metric).

## Consistency

- [x] CHK006 Is AC-5 consistent with the gated MG-493 auth failover? [Consistency, Spec FR-005, Clarifications] - met by FR-005 and the Clarification keeping 401/403 failover; flagged as a ruling.
- [x] CHK007 Is the boundary with the request preview (G019) and MG-3914 stated without overlap? [Consistency, Spec Assumptions] - met by Assumptions (G019 owns the preview; MG-3914 is the factory UI).

## Edge Cases

- [x] CHK008 Is the case of two resends with the same key arriving together addressed? [Edge Case, Gap] - met after fix: Edge Cases now cover two resends with the same key.
- [x] CHK009 Are old call lines and roles without a declaration defined to keep the old route? [Replay, Spec Edge Cases] - met by Edge Cases (old lines, undeclared roles use the default).

## Provider Safety

- [x] CHK010 Are tests limited to loopback or scripted providers that never count as real models? [Safety, Spec FR-007] - met by FR-007.
- [x] CHK011 Are the parts that already exist on main named with their guard, so no scope is rewritten? [Scope, Spec "What already exists"] - met by "What already exists on main".
- [x] CHK012 Is a split proposed for the work over 3 hours? [Scope, Spec Proposed split] - met by "Proposed split" (1364a/b/c).
