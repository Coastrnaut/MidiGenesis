# Data model: RP-181

- **ScanLine**: `file`, `line` (as scanned), `script` (deleted path named). Source: the scan list.
- **Decision**: ScanLine + `class` (history | updated | noted | protected | gone), `basis` (rule applied: protected-path,
  data-file, table-row, past-tense, inventory-file, plan-text, instruction, missing), `successor` (command or retirement,
  for updated/noted), `new_line` (for updated/noted), `reviewer` (pre-classifier or agent group).
- Rules: exactly one class per ScanLine (FR-001); updated/noted require `successor` (FR-002/003); history/protected
  lines unchanged (FR-004). Counts per file and class sum to the scan total (SC-001).
