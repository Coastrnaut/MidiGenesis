# Research: Panel into reach, reset isolation

- Decision: dock an unreachable floating panel (`setFloating(false)`), not move it. Rationale: a docked panel is always
  inside the window on the window's screen; Qt puts it back where it was last docked. Alternative: move the floating
  frame onto the primary screen (needs a size/position policy and can cover the editor).
- Decision: "unreachable" = the floating frame intersects no `QScreen::availableGeometry()`. Rationale: a partly
  visible panel can still be dragged (FR-003).
- Decision: fix in showPanel. Rationale: every show-panel route (View > Panels, Inspector command, buttons, palette)
  ends there.
- Decision: drop the edit-splitter key only on the Edit page. Rationale: the key is per level and only the Edit page's
  splitter uses it, so it is part of the Edit page's layout (FR-004/FR-005).
