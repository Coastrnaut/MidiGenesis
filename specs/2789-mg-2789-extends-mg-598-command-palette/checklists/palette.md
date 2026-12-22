# Palette History, Focus and Panel Opening Checklist: MG-2789

**Purpose**: Requirements-quality review of the palette history, focus-on-open and real-panel-opening requirements
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are the ordering keys for an empty query listed in a complete, strict priority order? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the ordering keys for a non-empty query listed in a complete, strict priority order? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every event that records history (and every event that must not) enumerated? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the caps on recent ids, use counts and counted ids all stated with numbers? [Completeness, Spec §Edge Cases, data-model.md]
- [ ] CHK005 - Is the stored value's location and format specified so a reader can find and read it? [Completeness, Spec §FR-005, contracts/palette-history-contract.md]

## Requirement Clarity

- [ ] CHK006 - Is "the requested editor gets focus" defined as a checkable condition (focused widget inside the opened panel)? [Clarity, Spec §FR-006]
- [ ] CHK007 - Is "song remains intact" defined in measurable terms (content and revision unchanged)? [Clarity, Spec §FR-007]
- [ ] CHK008 - Is "the panel really opened" defined per panel kind (dock, tab, hub view, class widget)? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK009 - Is "corrupt stored value" defined (what counts as invalid)? [Clarity, Spec §FR-005, research.md R3]

## Requirement Consistency

- [ ] CHK010 - Is the "nothing stored" rule consistent with the existing MG-598 guarantee that opening and escaping leave settings byte-identical? [Consistency, Spec §FR-004]
- [ ] CHK011 - Do the ranking rules leave MG-598 order unchanged when the history is empty? [Consistency, Spec §User Story 1 scenario 1, contract]
- [ ] CHK012 - Is the focus rule for command and settings entries consistent with MG-598 (focus restored)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK013 - Is a planted fault named for AC-1 with the test it must fail? [Measurability, Spec §SC-002]
- [ ] CHK014 - Are the AC-3 proof tests named exactly, with the existing cases they run? [Traceability, Spec §FR-009, research.md R5]
- [ ] CHK015 - Does each ledger ask AC-1..AC-5 map to at least one requirement and one success criterion? [Traceability, Spec §Requirements, §Success Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are ids no longer present (removed command, other shell) addressed? [Edge Case, Spec §Edge Cases, FR-001]
- [ ] CHK017 - Is the behaviour for an unavailable entry (never run, never recorded) specified? [Exception Flow, Spec §Edge Cases]
- [ ] CHK018 - Is the case of a panel with no focusable child addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is the panel-route failure (route returns false) addressed for both focus and history? [Exception Flow, Spec §FR-008, data-model.md Lifecycle]

## Non-Functional Requirements

- [ ] CHK020 - Is the privacy content of the history bounded (ids only, no song content, local only, nothing sent)? [Privacy, Spec §FR-010, plan Constitution Check]
- [ ] CHK021 - Is the Qt-free placement of history and ranking stated as a constraint? [Constraint, plan §Technical Context]
- [ ] CHK022 - Is keyboard accessibility preserved (no new action, no access-key clash)? [Accessibility, Spec §FR-010]

## Notes

- Reviewed by the feature agent right after generation (project rule: review every item before analyze).
