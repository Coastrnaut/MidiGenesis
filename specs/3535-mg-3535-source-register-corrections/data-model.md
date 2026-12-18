# Data model: MG-3535

- **Source record** (one line of register/sources.jsonl; one block in source-register.md): fields used here are
  `id`, `category`, `decision`, `limitations`, `test`. Rule: the key order and the other fields of the line stay as
  they are.
- **Corrected field**: exactly one per record: S170 decision, S171 decision, S172 decision, S431 limitations,
  S453 test, S971 test. Its text ends with the correction note.
- **Correction note**: "Corrected by MG-3535 (2026-12-18): <reason>." The reason names what was wrong and the
  source of the current fact (packaging.md section 4, MG-856, RP-692 or specs/407).
- **Markdown view line**: `- Decision: ...`, `- Limitations / opposing findings: ...` or `- Test: ...` under the
  record's `**Snnn**` heading; it carries the same text as the JSON field.
