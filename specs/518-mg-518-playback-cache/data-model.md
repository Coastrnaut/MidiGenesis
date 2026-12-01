# Data model: MG-518 Playback cache

Memory-only session state.

| Entity | Fields | Rules |
|---|---|---|
| RenderKey | scope, revision (SHA-256 hex), instrument, region {startFrame, frameCount (-1 = whole)}, settings | valid only when scope, revision, instrument and settings are non-empty; `text()` joins the fields with unit separators |
| Cache entry | key, `shared_ptr<const Buffer>`, bytes = samples x 4 | immutable once inserted |
| RenderCacheStats | hits, misses, inserts, evictions, invalidated, refused, bytes, entries, maxBytes | bytes <= maxBytes at all times |

Scopes: `song`, `preview`, `candidate:<proposal id>`, `stem:<track id>`.

Lifecycle: miss, then render, then insert, then hit (most recently used). Entries leave by eviction (least recently used beyond the bound), by scope, prefix or instrument invalidation, or by clear.
