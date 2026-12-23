# Data Model: MG-2501

## Alert (existing, MG-537) - new kind
- kind RollEdit; level Polite (committed edit, roll undo/redo) or Assertive (refusal); text = undo label or refusal text.
- Repeat guard: off for RollEdit (every edit announced). History cap kAlertHistory = 20 (unchanged).
