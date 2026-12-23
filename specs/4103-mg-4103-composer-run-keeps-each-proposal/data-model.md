# Data model: MG-4103

- **Stored answer** = the existing candidate record (draft-branch revision, envelope hash, stem "session/<proposal id>",
  reason "composer session candidate <id> (<role>)", provider reference of the author). No new fields.
- **Run marker**: run id, state (running | done), origin; written before the first request, cleared at the end.
- No schema change.
