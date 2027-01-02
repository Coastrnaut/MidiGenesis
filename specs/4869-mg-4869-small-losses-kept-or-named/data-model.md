# Data model: MG-4869

No stored data changes.

- **Import line** (`ImportWarning`): code, message, track (-1), tick. New codes: `import.pedal_at_note_end`, `import.silence_at_end`,
  `import.text_unreadable` (losses); `import.copyright_kept_here`, `import.key_respelled` (notes).
- **Changed name** (chart-import report, `names_changed`): `kind` (`title`, `section` or `lane`), `from`, `to`; only when a name was changed.
