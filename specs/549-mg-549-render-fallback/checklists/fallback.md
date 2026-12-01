# Render Fallback Requirements Quality Checklist: MG-549

**Purpose**: Unit tests for the render-fallback requirements (reviewer, before merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` = reviewer judged the requirement quality satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are all fallback triggers (context loss, remote session starting later, unavailable acceleration) listed with their user-visible reason? [Completeness, Spec §FR-001, contracts]
- [x] CHK002 - Is the state that must survive a fallback enumerated (gesture, selection, active track, viewport, accessible note list)? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the remote-session detection method specified, including the RemoteFX case? [Completeness, plan, research]

## Requirement Clarity

- [x] CHK004 - Is the check interval for the remote-session watch quantified and bounded to the accelerated state? [Clarity, Spec §FR-002]
- [x] CHK005 - Is "one alert per fallback" defined precisely (transition accelerated -> software only)? [Clarity, Spec §SC-003]
- [x] CHK006 - Is the alert wording and level (polite, non-modal) specified? [Clarity, Spec Clarifications]

## Requirement Consistency

- [x] CHK007 - Are the reason codes consistent with MG-429's decision reasons? [Consistency, contracts]
- [x] CHK008 - Is "no automatic switch back" consistent with the preference semantics (Off/Auto/On)? [Consistency, Spec Non-goals]

## Acceptance Criteria Quality

- [x] CHK009 - Is "retains correct edits" made measurable as equality with a raster control run? [Measurability, Spec §SC-001]
- [x] CHK010 - Is the simulated nature of the evidence stated so it cannot be read as real GPU/RDP validation? [Honesty, Spec §NFR-002]

## Scenario / Edge Coverage

- [x] CHK011 - Are repeated losses, loss while already on software, and preference Off addressed? [Edge Case, Spec Edge Cases]
- [x] CHK012 - Is a fallback during an open pick list or proposal preview addressed? [Gap]

## Non-Functional / Dependencies

- [x] CHK013 - Is the Qt-free placement of decision and wording stated? [Spec §NFR-001]
- [x] CHK014 - Is the dependency on MG-429's always-available raster path recorded? [Dependency, Spec Assumptions]
- [x] CHK015 - Are accessibility outcomes (announcement, accessible description) specified, not only visual ones? [Accessibility, Spec §FR-004, §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured on a loaded host with labels; misses reported as misses; the 1M .mgproj import failure is a recorded defect (fix in progress)
