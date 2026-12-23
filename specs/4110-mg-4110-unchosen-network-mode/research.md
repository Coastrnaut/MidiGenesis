# Research: MG-4110

- Decision: a note label beside the mode list. Rationale: no fourth mode for every gate to learn (clarification 1).
  Alternatives: a "not chosen" combo entry (rejected).
- Decision: the preview learns the state from the route (a check function set by the window, like MG-4104's offline check).
  Rationale: the route already reads the same settings file per send. Alternatives: the dialog reads QSettings itself
  (rejected: the dialog has no settings path).
- Decision: while unchosen, persistNetwork writes only `network/allowlist` and `network/localProfiles`. Rationale: AC-5.
  Alternatives: write a "not chosen" mode value (rejected: older builds would read it as invalid and empty the lists).
- Found: MG-4104 already connects `QComboBox::activated`, so FR-003 holds on 8c27d6d4e2; this id adds its test and planted
  fault.
