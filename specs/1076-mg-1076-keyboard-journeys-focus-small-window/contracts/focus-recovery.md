# Contract: focus recovery (MG-1076)

- Installed once per Studio 2.0 window by `StudioShell`; `FocusRecovery* StudioShell::focusRecovery() const`.
- Trigger: window active, no modal dialog, and the focus widget is null, hidden or disabled after an event.
- Target order: (1) visible enabled default button of the current workspace page, (2) next visible enabled control
  after the lost one in the page's Tab sequence, (3) the page's centre editor.
- Workspace switch: focus = first control of the new page's Tab sequence. Fold of the area holding focus: the page's
  centre editor. Job finished: focus unchanged.
- `QString FocusRecovery::lastRecovery() const` - "<case>: <from> -> <to>" for tests; nothing persisted.
