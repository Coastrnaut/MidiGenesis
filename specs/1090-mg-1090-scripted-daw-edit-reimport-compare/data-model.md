# Data model: Scripted DAW edit and reimport compare

- **Edit**: track (string), index (int >= 0), field (pitch|velocity|start|end), amount (signed int); or none.
- **Note**: channel, pitch, velocity, start tick, end tick, flag (muted or off grid), from a schema 2 `note_list`.
- **Report pair**: before and after schema 2 reports; tracks matched by name in order.
- **Roundtrip record (Part B)**: `host_version`, `edit`, `export_method` (scripted|owner), `sha256` of input, export,
  before, after, reimport reports; `delta_edit` and `delta_reimport` verdict lines.

## Planted cases (on after.json)

| Name | Mode | Change | Expected line |
|------|------|--------|---------------|
| other_note_changed | edit | Bass pitch 43 -> 44 | `Bass: after note not expected` |
| note_lost | edit | one Bass note removed | `Bass: expected note missing in after` |
| edit_missing | edit | Keys note 0 back to 60 | `expected edit not found` |
| wrong_amount | edit | Keys note 0 61 -> 62 | `expected edit not found` |
| reimport_loss | none (before = after.json) | one Bass note removed | `Bass: expected note missing in after` |
