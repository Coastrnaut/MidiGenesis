# Review Checklist: MG-1364 outbound request guards

**Purpose**: Requirements quality for provider safety and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [ ] CHK001 Are every refusal condition of a resend and the "at most once" rule stated? [Completeness, Spec FR-001]
- [ ] CHK002 Does a resend have the same consent, cap and reservation requirements as a first send? [Gap, Spec FR-001]
- [ ] CHK003 Is the list of request fields a payload declaration may name defined? [Completeness, Spec FR-002]

## Clarity

- [ ] CHK004 Is the meaning of "idempotency" and "status check" defined without claiming a provider feature? [Clarity, Spec Assumptions]
- [ ] CHK005 Is the set of tempo and mood words fixed and reviewable? [Clarity, Spec Clarifications]

## Consistency

- [ ] CHK006 Is AC-5 consistent with the gated MG-493 auth failover? [Consistency, Spec FR-005, Clarifications]
- [ ] CHK007 Is the boundary with the request preview (G019) and MG-3914 stated without overlap? [Consistency, Spec Assumptions]

## Edge Cases

- [ ] CHK008 Is the case of two resends with the same key arriving together addressed? [Edge Case, Gap]
- [ ] CHK009 Are old call lines and roles without a declaration defined to keep the old route? [Replay, Spec Edge Cases]

## Provider Safety

- [ ] CHK010 Are tests limited to loopback or scripted providers that never count as real models? [Safety, Spec FR-007]
- [ ] CHK011 Are the parts that already exist on main named with their guard, so no scope is rewritten? [Scope, Spec "What already exists"]
- [ ] CHK012 Is a split proposed for the work over 3 hours? [Scope, Spec Proposed split]
