# Data model: MG-380 Named versions

No new table. Events (subject = workspace id, append-only):

| Kind | Payload |
|---|---|
| `version.named` | `{"actor": label, "name": text, "revision": rev id, "envelope_hash": 64 hex}` |
| `version.unnamed` | `{"actor": label, "name": text, "revision": rev id}` |

Active set = fold in event order: named adds (key = ASCII-lowercased name), unnamed removes.

`NamedVersion` (service.h): name (as typed, trimmed), revision, envelopeHash, author, createdAt, event (EventId).

Validation (`normalizeVersionName`): trim ASCII spaces; 1..128 bytes; valid UTF-8 (no overlong, surrogate or truncated
sequences); no bytes < 0x20 or 0x7f. Errors `ws.version.name`.
