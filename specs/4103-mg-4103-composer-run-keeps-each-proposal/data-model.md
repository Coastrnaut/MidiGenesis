# Data model: MG-4103

- **Stored answer** = the existing candidate record (draft-branch revision, envelope hash, stem "session/<proposal id>",
  reason "composer session candidate <id> (<role>)", provider reference of the author). No new fields.
- **Session record** (existing): written after each stored answer with status "running" and the stored proposals as
  staged with their candidates; restored as interrupted after a crash (research R6). No new item.
- No schema change.
