# Contract: history actions (MG-3815)

Names and keys: see [data-model.md](../data-model.md). Descriptions (status bar and tooltip of the menu entry):

- Undo: "Step back over the last change; Redo brings it back".
- Redo: "Bring back the change that Undo stepped over".
- Restore version: "Choose any earlier version and copy it forward as a new version; nothing is deleted".

Pressing Ctrl+Alt+R opens the same version list as Edit > Restore version, then the summary with Yes and No. No and Cancel
change nothing.
