# Dock Consolidation Requirements Checklist: MG-399 Dock consolidation

**Purpose**: Unit tests for the requirements of the studio2 dock consolidation (capability preservation, commands,
diagnostics, duplicates, classic parity, network, privacy, keyboard, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Is every old dock mapped to a merged dock, tab and command? [Completeness, Spec §FR-001, FR-002, contracts]
- [ ] CHK002 - Is every flagged duplicate pair given a decision with evidence or reason? [Completeness, Spec §FR-003, FR-007]
- [ ] CHK003 - Are advanced diagnostics (payload inspector, status check, notices, transcripts) named as preserved? [Completeness, Spec §US3]

## Requirement Clarity

- [ ] CHK004 - Is "duplicate" defined by an objective parity criterion rather than appearance? [Clarity, Clarifications]
- [ ] CHK005 - Is "moved, not copied" defined so state ownership is unambiguous? [Clarity, Spec §FR-001, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Are the merged docks consistent with the MG-395 layout rules (Professional union covers the catalog)? [Consistency, Spec §FR-005]
- [ ] CHK007 - Is keeping classic unchanged consistent with AutoCreator section 7 (old studio until parity)? [Consistency, Spec §FR-006]
- [ ] CHK008 - Do the capability-map "alias of" notes and the kept/hidden decisions agree? [Consistency, Gap]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-003 measurable with explicit counts (4 commands, 7 pairs)? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are stale saved layouts naming old docks covered? [Edge Case, Spec Edge Cases, Clarifications]
- [ ] CHK011 - Is the showPanel redirect for programmatic requests covered? [Coverage, Spec §FR-002]
- [ ] CHK012 - Is focus traversal (F6) behaviour with merged docks addressed? [Coverage, Edge Cases]

## Network, Privacy, Control

- [ ] CHK013 - Is "opening merged panels contacts nothing" required? [Spec §FR-008]
- [ ] CHK014 - Is it explicit that credentials stay in their existing stores and nothing enters a song? [Privacy, Data ownership]
- [ ] CHK015 - Is consent behaviour unchanged by the move (same dialogs, same gates)? [Human control, Gap]

## Accessibility and Keyboard

- [ ] CHK016 - Are command ids and keys required to stay identical in both shells? [Keyboard, Spec §FR-004]
- [ ] CHK017 - Are spoken names required for the new tabs and placeholders? [Accessibility, Gap]

## Evidence and Regression

- [ ] CHK018 - Are the classic regression suites listed? [Regression, Spec §SC-004, plan]
- [ ] CHK019 - Is the capability-map and inventory update required in the same change? [Evidence, plan]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
