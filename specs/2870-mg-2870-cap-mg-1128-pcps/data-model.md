# Data model (MG-2870)

- Prerequisite: `name` (brief|provider|consent|budget), `status` (ok|refused|not_checked), `detail` (string).
- RefusedPlan: `attempt`, `text_sha256`, `lines`, `located` {`code`, `where`, `message`}, `reasons` (int), `repair_turns_used`, `repair_limit`.
- Retained: `draft`, `steps` [string], `revision` (draft head id).
