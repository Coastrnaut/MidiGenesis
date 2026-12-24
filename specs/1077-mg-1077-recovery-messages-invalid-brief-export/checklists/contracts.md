# Contract Requirements Checklist: Recovery messages (MG-1077)

**Purpose**: Unit tests for the requirements of the recovery catalogue, routes, song integrity, partial output, single
attempt, message privacy and fault coverage
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/recovery-catalogue.md](../contracts/recovery-catalogue.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every refusal and failure code covered by the catalogue listed explicitly? [Completeness, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK002 - Are all five routes that show messages named? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK003 - Are the four fault kinds and the per-case record fields specified, including where the record is written? [Gap, Spec §FR-006] (reader ae11, 2026-12-23: right)
- [ ] CHK004 - Is the generic message for unknown or internal codes specified? [Completeness, Spec §US3, contract] (reader ae11, 2026-12-23: wrong; the repair sentence is in spec.md, Clarifications 2026-12-23; for a second look)

## Requirement Clarity

- [x] CHK005 - Are wording rules (one sentence each, no internal code, no path, length bound) measurable? [Clarity, contract] (reader ae11, 2026-12-23: right)
- [x] CHK006 - Is "no partial output" defined by an observable comparison? [Clarity, Spec §Clarifications, §FR-004] (reader ae11, 2026-12-23: right)
- [x] CHK007 - Is "exactly one attempt" defined by an observable count? [Clarity, Spec §FR-004, research R4] (reader ae11, 2026-12-23: right)
- [x] CHK008 - Is the focus target after a refusal stated per kind (brief field vs command)? [Clarity, Spec §FR-002] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK009 - Is the existing-destination behaviour consistent between the bundle route (MG-1041 replace offer) and the production route (refusal)? [Consistency, Spec §US2 scenario 2] (reader ae11, 2026-12-23: right)
- [x] CHK010 - Is the read-only-folder case consistent with the honesty rule (not run with a reason where not simulable)? [Consistency, Spec §Assumptions, research R3] (reader ae11, 2026-12-23: right)
- [x] CHK011 - Is the audio-preview partial failure in the assistant consistent with "no partial output"? [Conflict, Spec §Edge Cases, §FR-004] (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 stated as percentages or counts? [Measurability, Spec §SC] (reader ae11, 2026-12-23: right)

## Non-Functional

- [x] CHK013 - Does the spec forbid provider contact and fallback on refusal or failure? [Offline, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK014 - Is the full detail's destination (tooltip, accessible description, log) stated? [Observability, Spec §FR-005] (reader ae11, 2026-12-23: right)
- [x] CHK015 - Is wording comprehension by people recorded as "not evaluated"? [Honesty, Spec §Assumptions] (reader ae11, 2026-12-23: right)

## Dependencies & Assumptions

- [x] CHK016 - Are MG-1041 and MG-1091 relations stated (dependency vs later-id ordering)? [Dependency, Spec §Input] (reader ae11, 2026-12-23: right)
- [x] CHK017 - Is the test-only write-failure hook stated as default-off with unchanged export output? [Assumption, plan, research R2] (reader ae11, 2026-12-23: right)

## Notes

- Review 2026-12-10 (agent evaluation at the lead's request): CHK003 fixed (FR-006 names the JSON report and the
  not-run rule), CHK011 fixed (audio-preview failure distinguished from a partial MIDI export); every other item met.
  17/17.

- `/speckit-implement` reads checklist state but does not change markers.
