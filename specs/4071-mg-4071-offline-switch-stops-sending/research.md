# Research: MG-4071

- Decision: both a key and a notification. Rationale: the key covers any writer of the settings file (another window); the
  notification is the only place that can cancel a running request. Alternatives: key only (no cancel), notification only (a
  writer outside the panel is missed); both rejected by the report's "Fix" line.
- Decision: cancel only on a network change. Rationale: the connect dialog, local offer and AI settings page keep today's
  behaviour; cancelling there is a separate decision. Alternative: cancel in every `configurationChanged()`; rejected (scope).
- Decision: compare the stored key with the last seen one before acting. Rationale: `configurationChanged()` reloads the Models
  panel, which emits `providerChanged` again; the equal key ends that loop and FR-004 holds.
- Decision: the key reads the settings file, not the Models panel's copy. Rationale: the adapters' copies come from the file
  (ai_connection.cpp:268-269).
- Fault origin: 47fcc709f1 (2026-12-02, round 4) built the kept chain with this key; every studio from main since has it.
