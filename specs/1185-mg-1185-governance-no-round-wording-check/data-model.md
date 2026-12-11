# Data model: MG-1185

- **RatchetRow**: `area` (MG-1184 FR-003 area string), `live_lines` (integer >= 0, distinct live (file, line) pairs),
  `live_paths` (integer >= 0, distinct live path rows). One row per area; duplicate areas, negative or non-integer
  values are refused (exit 2).
- **LiveMatch**: an MG-1184 inventory row with class `live` (area, path, line, term).
- **CheckResult**: per area: count, allowed value, verdict (`over`, `equal`, `under` with the lower value); overall
  pass when no area is `over` and no ratchet value is raised against the base.
