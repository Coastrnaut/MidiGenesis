# Data model: MG-539 First-run accessibility

No stored data changes. In-memory only.

- **FirstSongFlow** (existing, `mg::shell`): state, job id, plus `playbackUnavailable` flag (set only in Created,
  cleared by `start`). `next()` returns `NextAction{id, label, primary, altId, altLabel}`:

  | State | Primary | Alternative |
  |---|---|---|
  | Empty | describe | - |
  | Ready | create "Create song" | - |
  | Creating | cancel | - |
  | Created | listen "Listen" | edit "Open in Edit" |
  | Created + playback unavailable | edit "Open in Edit" | listen "Try listening again" |
  | Listened | edit "Open in Edit" | - |
  | Failed / Cancelled | retry "Try again" | - |

- **GuideStep**: `id` (describe, create, save, help), `text`, `key` (portable key text, empty when unbound).
- **First run**: derived from the stored workspace setting being empty; nothing new is stored.
