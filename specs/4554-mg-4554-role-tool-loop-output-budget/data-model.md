# Data model: MG-4554

- **Provenance** (role record): new `toolsWithheld` (bool, default false): true when at least one request of the role's loop was sent without tools for
  lack of budget. Existing fields unchanged (calls, toolCalls, usage, truncatedResponses).
