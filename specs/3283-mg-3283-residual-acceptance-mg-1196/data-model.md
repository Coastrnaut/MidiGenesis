# Data model: MG-3283

- **FindingCheck**: index (0-based), accepted (bool), reasons (subset, in order: "not an object", "no bar or note",
  "no fact", "unknown fact <id>"..., "no uncertainty").
- **S5aFindingsCheck**: checks (one per finding), accepted (count), present (the reply had a findings array).
