# Lifecycle Requirements Quality Checklist: MG-3629

**Purpose**: Requirements quality for the experiment controller (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Determinism and recovery

- [x] CHK001 Is serial and parallel equivalence stated with a measurable criterion? [Clarity, Spec FR-5, SC-1]
- [x] CHK002 Is resume defined so that completed, pending and credited steps are each handled explicitly? [Completeness, Spec FR-6]
- [x] CHK003 Is "no double credit" measurable at every step boundary? [Measurability, Spec SC-2]
- [x] CHK004 Is "last good pointer" defined? [Clarity, Spec Definitions]

## Safety and refusals

- [x] CHK005 Are offline, no-provider, no-DAW and no-automatic-resend rules stated? [Completeness, Spec FR-9]
- [x] CHK006 Are refusal causes listed for a missing guard, stale source, lost metric and exact tie? [Coverage, Spec SC-5, Edge cases]
- [x] CHK007 Is the boundary between proposing a candidate and crediting it unambiguous? [Consistency, Spec FR-7, Definitions]

## Rotation and limits

- [x] CHK008 Is "material new evidence" for 9A defined, including what does not reset the allowance? [Clarity, Spec Definitions, Scenario 3]
- [x] CHK009 Are worker, memory and wall-clock limits each given an observable outcome? [Measurability, Spec SC-4]
- [x] CHK010 Are dependencies on MG-3605, MG-3626, MG-3627, MG-3628 and MG-3609 and the out-of-scope items documented? [Dependencies, Spec Assumptions]

## Re-run 2026-12-16 (implementation readiness against MGCHART-TAKEOVER.md F20 and the Decision trace table)

- [x] CHK011 Are status, cancellation and per-step timeout each given a defined persisted state and an observable outcome? [Completeness, Spec FR-1, FR-8, Gap]
- [x] CHK012 Is stale plan rejection defined, including what counts as a changed plan or a changed parent and dependency on restart? [Clarity, Gap]
- [x] CHK013 Does the spec require every title to be inspected for completion independently of the process exit code? [Completeness, Gap]
- [x] CHK014 Is one writer per title defined across workspaces (a lease shared by worker directories), not only per directory? [Coverage, Gap]
- [x] CHK015 Is the persisted state set (queued, running, paused, completed, retained, failed) enumerated? [Completeness, Gap]
- [x] CHK016 Is the 124 interruption drill (after the singles, before the joint choice, resumed with one and two workers) stated with what must survive (dependencies, hashes, ranking, reasons)? [Measurability, Spec SC-1, SC-2]
- [x] CHK017 Are predicate outcomes defined for verified true, verified false and unknown, with unknown leaving the dependency unresolved? [Clarity, Decision trace]
- [x] CHK018 Does the spec state that a malformed request, failed worker or timeout is not a measured loss and cannot satisfy a predicate other than an explicitly declared refusal? [Consistency, Decision trace]
- [x] CHK019 Is closure of the declared required set defined as a precondition for any recommendation, with optional attribution unable to erase a verified primary? [Completeness, Decision trace]
- [x] CHK020 Is persistence of the 9A allowance across restarts stated, including a renamed follow-up on a fresh worker and an interrupted proof resumed without a second spend? [Coverage, Spec FR-4, SC-3]
- [x] CHK021 Is the F19 verdict contract the controller consumes named, with a divergence note while MG-3628 is unbuilt? [Dependency, Spec FR-7, Assumption]
- [x] CHK022 Is the mixed case (an incomplete title alongside a successful one in the same run) addressed? [Edge Case, Gap]
