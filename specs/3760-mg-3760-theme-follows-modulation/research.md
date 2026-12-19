# Research: MG-3760

- Decision: follow by default, keep by flag (ledger wording). No compile fixture has an authored cell under a
  modulation (ex04_modulation, mixed_meter and extended.canonical play ENGINE cells), so no pin moves.
- Decision: tonic interval, smaller way round. Rationale: keeps the hook's register; a mode change is left to the lint.
- Decision: `KEY_CHANGE` plain word, not KEY. Rationale: KEY is a statement keyword and starts block recovery.
