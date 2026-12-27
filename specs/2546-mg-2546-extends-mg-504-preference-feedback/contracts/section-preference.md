# Contract: section-level preference (MG-2546)

- `recordPreference` with `PreferenceInput::section` set: refused `orch.preference.section` (nothing stored) when the label
  is longer than 64 bytes, has a line break, or is not the label of a section in both takes; otherwise stored with
  `section`. Other MG-504 errors unchanged and checked first (actor, read-only, same, reason), then candidates and task.
- Unlabelled choices: payload byte-identical to MG-504.
- `activePreferences` and `preferenceSummary` without a section: whole-take choices only.
- `activeSectionPreferences(song, task, label)` and `preferenceSummary(song, task, options, label)`: that section only; the
  summary text says "for section <label>".
- `resetPreferences`: retires all active choices (whole take and sections) and counts them.
