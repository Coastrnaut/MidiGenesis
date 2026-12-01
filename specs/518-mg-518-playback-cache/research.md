# Research: MG-518 Playback cache

Sources S541 (Ableton Live 12 manual, 38.1.4 Track Freeze) and S542 (Qt QCache) are registered in docs/research/sources.json and the source register, and are summarised in docs/round3/research/mg-518-playback-cache.md.

## Decision 1: Content-addressed keys instead of locking edits

- **Decision**: the key contains the SHA-256 of the canonical composition JSON, the instrument identity, the region, the settings and an owner scope.
- **Rationale**: S541 describes how Live freezes a track and locks the edits that would change its rendered sound. A content key gives the same safety (stale audio can never match) without blocking editing.
- **Alternatives**: freeze-style locking (rejected because it blocks edits); time-based expiry (rejected because it can serve stale audio).

## Decision 2: Byte-bounded LRU

- **Decision**: the cost of an entry is its sample bytes. When the total exceeds the bound, the least recently used entries are evicted first, and an oversized entry is refused.
- **Rationale**: S542 (QCache) bounds by cost and evicts the least recently accessed entries. One long render can be hundreds of MB, so an entry count cannot bound memory.
- **Alternatives**: QCache itself (rejected because the core is Qt-free); an unbounded map (rejected).

## Decision 3: Explicit invalidation besides content keys

- **Decision**: drop entries of superseded song revisions, all proposals on a proposal-set change, and everything on an instrument change.
- **Rationale**: memory is released at once and the acceptance gate asks for invalidation explicitly. The content key alone already prevents stale hits.

## Decision 4: Thread safety

- **Decision**: one mutex and immutable shared buffers.
- **Rationale**: S542 notes QCache is reentrant but not thread-safe. The MG-519 worker and the GUI thread share this cache.
