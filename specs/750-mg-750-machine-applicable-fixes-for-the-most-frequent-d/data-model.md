# Data model: MG-750

- FixEdit: text form {start: byte offset, end: byte offset (exclusive), replacement: string} or JSON form
  {pointer: JSON pointer, value: JSON value}; exactly one form.
- Fix: {rationale: one line, edits: [FixEdit, at least one]}.
- Diagnostic (existing) gains `fixes: [Fix]` (empty by default; at most one in this feature).
- Coverage row (results.json): {code, seeded, offered, applied_clean, new_errors}.
