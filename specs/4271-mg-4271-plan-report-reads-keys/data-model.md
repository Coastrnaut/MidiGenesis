# Data model: MG-4271

- **Key row** (`PlanPart`): `part` = "key", `brief` (the brief's text as written), `plan` (the plan's tonic and mode, for
  example "E major"), `result` (kept | changed | brief_used).
- **Stored report**: JSON list in the plan attempt event's `translation` field, one object per row with `part`, `brief`,
  `plan`, `result`; read by the history as written.
- Rule: kept when the key note's pitch class and the mode are equal (no mode = major); otherwise changed; a brief text
  that is no key is compared as words.
