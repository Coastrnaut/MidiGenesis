# Contract: guided export, keyboard only

- Tab from the first check box visits all 14 focus stops of data-model.md and returns to the start.
- Typing a folder in the folder field and pressing Alt+E writes `<folder>/<name>/<name>.mid`; the status line starts
  with "Exported ".
- `namingDefects(dialog)` is empty.
- A stop removed from the Tab order is reported as `unreachable: <objectName>`; a control without a name is reported
  by the scan with its object name in the defect path.
