# Contract: studio theory commands (MG-757)

| Command | Params | Result | Errors (exit) |
|---|---|---|---|
| `theory check` | rules (string, `all` or comma list) | mg.studio.theory_check/1 | studio.usage.rules (2), input errors (3, 4, 5) |
| `theory key` | mode, profile, bass_weight (string number) | mg.studio.theory_key/1 | key.unknown_option (2), key.invalid_option (2) |
| `theory export-notes` | passage_id, out, overwrite | `{notes: mg.theory.notes/1 + not_carried, output?}` (output: write record with --out) | output rules (3, 7) |

All: side effect read, no base revision, offline, envelope mg.studio.cli/1, exit classes of R6-061 only.
