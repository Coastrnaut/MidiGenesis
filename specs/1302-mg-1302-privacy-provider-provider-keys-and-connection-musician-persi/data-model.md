# Data model: MG-1302

- **KeyCustodyChoice**: `session_only` | `work_offline` | `local_model`. `keyCustodyChoices(e)`: exactly
  [session_only, work_offline, local_model] when `e.kind == StoreFailed`; [] otherwise.
- **SessionCredentialStore** (memory only): map target → secret. `write` validates with `validateApiKey` (cred.* codes,
  messages without key text); replacing a value wipes the old one first; `remove` wipes; destructor wipes all.
  `backendName()` = "this session only". Never writes a file, a setting or an environment variable.
- **Session-only connect result**: the `ConnectResult` of the commit plus the notice "Claude key kept for this session
  only" (first in `notices`, and in `statusText`).
- No stored format changes (settings keys and consent records as for a stored-key connect, without key text).
