# Review Checklist: MG-602 Simple and professional levels

**Purpose**: Reviewer-owned audit of requirements quality (per-level rule, view-only, no hidden data, regression,
keyboard, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Is the level rule fully stated, including every override and its reason? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all the surfaces the level acts on listed (composer tabs, Compare tabs, docks, Review hub) and those it never acts on (Settings, Panels tab)? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 - Is the behaviour for uncatalogued live items specified? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "AI flow and core editing" operationalised in measurable terms (catalogue flags)? [Clarity, Spec §Assumptions]
- [ ] CHK005 - Is "view only" defined by the list of things that must not change? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 - Is the rule consistent with the MG-395 Simple defaults (FR-007) and the MG-584 "never hides a primary task" rule? [Consistency]
- [ ] CHK007 - Is "explicit request wins" consistent with closing Professional docks at the moment Simple is chosen? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 - Can SC-001..SC-003 be measured automatically against the catalogue? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are the hidden-current-tab, open-Professional-dock and classic-shell cases specified? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is switching from every page covered? [Coverage, Spec §FR-003]

## Invariants, Privacy and Accessibility

- [ ] CHK011 - Is it stated that switching never changes song, revision, selection, locks, transport or settings beyond the level? [Spec §FR-004]
- [ ] CHK012 - Is the keyboard path for switching (Ctrl+Shift+L) kept? [Spec §FR-003]
- [ ] CHK013 - Is the "second way in" requirement measurable for every hidden item? [Spec §FR-006, §SC-003]

## Dependencies and Evidence

- [ ] CHK014 - Is the dependency on MG-596/597 for pages and the Panels tab recorded? [Dependency, Spec §Divergences]
- [ ] CHK015 - Is the drift check between the run-time table and the catalogue required? [Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
