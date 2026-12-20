# Feature Specification: Apply a diagnostic's fix in the studio MGL editor (MG-1397)

**Feature Branch**: `feat/g010-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-1397 (CAP-0105 part 3, MGL editor in the studio). AC-3: For a diagnostic that offers a fix (MG-750), the studio MGL editor shows an Apply fix action; applying it changes only the fix's edit ranges, the plan then validates with that diagnostic gone and no new error, and Undo restores the previous text byte for byte. Test `gui.mgl_editor.apply_fix_and_undo` [fail: Apply rewrites text outside the fix range, introduces a new error, or Undo does not restore the exact bytes].

## Starting point (2026-12-19)

The plan check already attaches machine-applicable fixes to the most frequent diagnostics (MG-750: unknown engine, role, reference, instrument or scale, duplicate name, unclosed block, out-of-range value and others). The CLI prints them and `mgl fix` applies them; the studio MGL editor lists the diagnostics but offers no way to apply a fix.

## Clarifications

### Session 2026-12-19

- Q: When is a selected fix "stale"? → A: When the editor text differs from the text the shown diagnostics were computed from (any edit after the last check); Apply fix is then refused with the status "check the plan again" and nothing changes.
- Q: Does activating a diagnostic row (Enter or double-click) apply its fix? → A: No; it keeps moving the caret (MG-162). Applying is only the separate Apply fix button, so a fix is never applied by accident.
- Q: Does Apply fix mark the song changed or trigger a compile? → A: No; only the editor text (a draft) changes, exactly like typing; the debounced check, the draft autosave and the stale-preview rule apply as for any edit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply the offered fix from the diagnostics list (Priority: P1)

A musician types `ENGINE bass_octav` in the studio's MGL editor. The diagnostics list shows the unknown-engine error with "did you mean 'bass_octave'". With that row selected, an Apply fix button (also reachable from the keyboard) is enabled and names the fix. Pressing it replaces only the misspelled word; the plan is checked again at once, the error is gone and no new error appears. Undo puts the misspelled text back exactly.

**Independent Test**: In the offscreen studio, type a plan with a fixable diagnostic, select its row, apply the fix, compare the text with the core's own application of the same fix, check again, then Undo and compare bytes with the text before.

**Acceptance Scenarios**:

1. **Given** a plan whose check reports a diagnostic with a fix, **When** its row is selected, **Then** the Apply fix action is enabled and its label or description gives the fix's rationale.
2. **Given** that row, **When** Apply fix is pressed, **Then** the text outside the fix's edit ranges is unchanged byte for byte and the text equals the result of applying the same fix to the previous text.
3. **Given** the fixed text, **When** it is checked (immediately, without waiting for the typing delay), **Then** that diagnostic is gone and the number of errors did not grow, and no error code appears that was not there before.
4. **Given** the fixed text, **When** Undo is pressed once, **Then** the editor text equals the text before Apply byte for byte; Redo applies the fix again.

### User Story 2 - No fix, no action (Priority: P2)

**Acceptance Scenarios**:

1. **Given** no row selected, or a row whose diagnostic has no fix, **When** the musician looks at the action, **Then** it is disabled and nothing changes if it is triggered.
2. **Given** a selected row whose fix no longer matches the text (the text was edited after the check), **When** Apply fix is pressed, **Then** nothing changes and the status says the plan must be checked again.

### Edge Cases

- A fix with several edits (for example a duplicate name renamed in two places) is applied as one undo step.
- Text with non-ASCII characters (comments, titles) before the edit range: the edit lands on the same characters (byte offsets and editor positions agree).
- A fix that only edits a JSON plan by pointer is not offered in the text editor (the action stays disabled).
- Applying a fix never compiles or commits the song; only the editor text changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MGL editor MUST offer an Apply fix action that is enabled only when the selected diagnostic carries a text fix.
- **FR-002**: Applying MUST replace exactly the fix's edit ranges with their replacements, as one undo step, leaving every other character unchanged.
- **FR-003**: After applying, the editor MUST re-check the plan at once and show the new diagnostics.
- **FR-004**: A fix whose ranges no longer fit the current text, or that is computed from a stale check, MUST be refused with a status message and no change.
- **FR-005**: Undo once after Apply MUST restore the previous text byte for byte.
- **FR-006**: The action MUST be keyboard reachable and have an accessible name and description.
- **FR-007**: Test `gui.mgl_editor.apply_fix_and_undo` covers FR-001..FR-005 on a planted plan (an unknown engine and a non-ASCII comment before it).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted case, 0 bytes outside the fix ranges change, the fixed diagnostic count is 0 after Apply, and error count does not grow.
- **SC-002**: One Undo restores 100% of the bytes.
- **SC-003**: The fix needs one selection and one action (no typing).

## Assumptions

- The fixes come from the existing core (MG-750); no new fixer is added.
- Only the first offered fix of a diagnostic is applied (the core offers at most one).
