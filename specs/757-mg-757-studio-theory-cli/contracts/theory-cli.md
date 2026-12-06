# Contract: studio theory commands (MG-757)

| Command | Params | Result | Errors (exit) |
|---|---|---|---|
| `theory check` | rules (string, `all` or comma list), notes (file, instead of input), humanize (`off`) | mg.studio.theory_check/1 with family_outcomes, rule_outcomes, outcome, notes_sha256, realisation | studio.usage.rules, studio.usage.input, studio.usage.params (humanize other than off), studio.usage.humanize (with --notes) (2), studio.io.notes (3), studio.theory.realisation_unknown (7), input errors (3, 4, 5) |
| `theory key` | mode, profile, bass_weight (string number) | mg.studio.theory_key/1 | key.unknown_option (2), key.invalid_option (2) |
| `theory export-notes` | passage_id, out, overwrite, humanize (`off`) | `{notes: mg.theory.notes/1 + not_carried, reference, voice_order, notes_sha256, realisation, output?}` | output rules (3, 7), studio.theory.realisation_unknown (7) |

All: side effect read, no base revision, offline, envelope mg.studio.cli/1, exit classes of R6-061 only.
