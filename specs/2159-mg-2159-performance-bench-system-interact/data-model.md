# Data model: MG-2159

**CompositeChoice** (existing): `profile` (name), `source` (`explicit` | `project` | `declared_style` | `default`; `declared_style` is new), `note` (empty for explicit and project).

Note texts (new):
- chosen: `profile chosen from the declared style 'V' (mgl.style)` or `... declared genre 'V' (mgl.genre)`
- genre chosen after an unmatched style: the chosen-genre text followed by `; the declared style 'S' has no weight profile`
- unmatched: `the declared style 'V' has no weight profile; scored with the default profile D` (genre likewise; when both are present and unmatched, both are named).

Validation: a declaration is used only when its trimmed value is non-empty and names a catalogue profile.
