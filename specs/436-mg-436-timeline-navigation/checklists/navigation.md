# Timeline Navigation Requirements Checklist: MG-436 Timeline navigation

**Purpose**: Reviewer-owned unit tests for the requirements of fit/zoom/scroll, the overview strip and the shared playhead.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/navigation-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead. `/speckit-implement` reads checklist state but does not modify markers.

Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus exact navigation at scale and the shared playhead.

## Requirement Completeness

- [ ] CHK001 Are fit song, fit section, fit selection, zoom, scroll, overview and follow each specified? [Completeness, Spec §FR-001..FR-007]
- [ ] CHK002 Is every navigation action given a keyboard path? [Completeness, Spec §FR-008]
- [ ] CHK003 Are the shared playhead's ownership (who writes, who reads) and notification rules defined? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [ ] CHK004 Is "fit" defined with exact margins and the rational zoom formula including the bound case? [Clarity, Clarifications, data-model]
- [ ] CHK005 Is the zoom step factor and its limit behaviour stated? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK006 Are the paging position for follow and the suspension/resume conditions explicit? [Clarity, Spec §FR-006, US3]

## Requirement Consistency

- [ ] CHK007 Are navigation rules consistent with the MG-408 viewport bounds and anchored zoom contract? [Consistency, plan]
- [ ] CHK008 Is follow suspension per view consistent with a shared follow preference? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 Are the 160-bar and large-fixture outcomes stated as exact invariants plus recorded measurements, without unverified performance claims? [Measurability, Spec §SC-001, §SC-005]
- [ ] CHK010 Are the width range and number of zoom steps for acceptance stated? [Measurability, Spec §SC-001, §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are empty song, songs too long to fit, maximum widths and out-of-range playhead positions covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is the behaviour of two views at different zooms sharing one playhead specified? [Coverage, Spec §US3/AC1]

## Non-Functional Requirements

- [ ] CHK013 Is it explicit that navigation never changes the song and is not persisted? [Consistency, Spec §FR-009, Clarifications]
- [ ] CHK014 Is reduced motion respected (paging rather than animated scrolling)? [Accessibility, plan Constitution Check]
- [ ] CHK015 Is the absence of network/provider involvement and the core-only build requirement stated? [Non-Functional, Spec §SC-005]

## Dependencies and Assumptions

- [ ] CHK016 Is the decision not to wire the view into the main window (and why) recorded, with the follow-up owner? [Assumption, Spec Assumptions]
- [ ] CHK017 Is the piano roll's later consumption of the shared playhead assigned to a named feature range? [Dependency, Spec Assumptions]
