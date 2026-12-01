# Feature Specification: MG-518 Playback cache

**Feature Branch**: `518-mg-518-playback-cache`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-518 Playback cache: Cache immutable rendered audio by revision/instrument/region/settings hash. Acceptance: Invalidation on edits and provider proposals; bounded cache."

**Dependency and seams**: Depends on MG-517 (meters, which render per-track stems) and MG-512 (the shared transport that renders song, instrument previews and candidate auditions). The cache holds derived audio only. It is never a second source of truth: the song in the document (and the workspace revision, MG-322..326) remains authoritative, and a cached buffer is reused only when every input that changes the sound is identical.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (worktree agent rules). None is an owner approval.

- Q: Who owns the cache: each panel, or one shared instance? → A: One cache owned by the shared transport (MG-512), so the song, instrument previews, candidate auditions and the MG-517 meter stems all use it; a second cache would duplicate audio and invalidation rules.
- Q: Which "revision" identifies a song: the workspace revision id or the content? → A: The SHA-256 of the canonical composition JSON that is actually rendered. It changes with every edit that can change the sound (and with metadata such as the title, which only costs a re-render). It does not depend on the MG-322 workspace path, which is not yet wired into the studio; when it is, the same content hash still applies.
- Q: Which edits invalidate? → A: Every document change drops all song-scoped entries (a new revision misses anyway; dropping frees memory at once). A change of instrument source drops everything. Replacing, approving, rejecting or revising candidates in the composer workbench drops all `candidate:` entries.
- Q: What happens to an audition that is already playing when its entry is evicted? → A: Nothing audible: entries are immutable and shared, so the player keeps its own reference; eviction only means the next load renders again.
- Q: Is the cache persisted or capped by entry count? → A: Memory only, capped by bytes (default 256 MiB), least recently used first.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Play again without waiting (Priority: P1)

The musician plays the song, stops, and plays again, or switches between the song and a candidate and back. When nothing that changes the sound has changed, playback starts from audio that was already rendered, without rendering again.

**Why this priority**: Rendering a long song takes noticeable time; repeated auditions are the common loop of the review workflow.

**Independent Test**: Render through the transport twice with identical inputs, with another owner in between: the second load is a cache hit and the render count is unchanged; the loaded samples are identical.

**Acceptance Scenarios**:

1. **Given** song audio was rendered, **When** a candidate audition preempts it and the musician then plays the song again, **Then** the song audio is reused (no render) and is sample-identical.
2. **Given** the meters measured stems for the song, **When** they are measured again for the same song, **Then** the stems come from the cache.

---

### User Story 2 - Never hear stale audio after an edit (Priority: P1)

After any edit to the song (notes, instrument, mute, tempo, controllers), after a change of instrument source, preview mix or render settings, the next playback renders new audio. Cached audio of an earlier version is never played for the current version.

**Why this priority**: Acceptance requires invalidation on edits; stale audio would mislead the musician.

**Independent Test**: For each kind of change (note, program, tempo, mute, preview trim, instrument source, sample rate, region), the cache key differs and the lookup misses; on an edit the entries of the previous song version are dropped.

---

### User Story 3 - Provider proposals stay separate (Priority: P1)

Audio rendered for a provider proposal or candidate audition is cached under that proposal. When the proposal is replaced, applied, rejected or withdrawn, its cached audio is dropped. A proposal can never be served as song audio, and a song can never be served as a proposal, even when the notes happen to be equal (each is a separate entry).

**Independent Test**: Insert song and proposal entries; invalidating proposals removes only proposal entries; a proposal key never equals a song key.

---

### User Story 4 - Bounded memory (Priority: P2)

The cache has a memory limit (default 256 MiB). When full, the least recently used audio is dropped first. A render larger than the limit is played but not kept. The current usage, limit, hits, misses and evictions are visible to tests and diagnostics.

**Independent Test**: With a small limit, inserting beyond the limit evicts least recently used entries; total bytes never exceed the limit; an oversized entry is refused.

### Edge Cases

- Render failure: nothing is cached; the error is reported as before.
- Two requests for the same key: the second is a hit; buffers are immutable and shared, so a cached buffer can never be changed by a later caller.
- Instrument source that cannot be identified (backend without a stable name): rendering is not cached.
- Region outside the song: the key still differs from the whole-song key; no partial entry is served as a whole render.
- Application restart: the cache is memory-only and starts empty (no disk cache in this feature).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The cache key MUST cover the song content revision (a hash of the full canonical song content), the instrument source identity, the region (whole song or a start/end range) and all render settings including the preview mix.
- **FR-002**: The key MUST also carry an owner scope (song, instrument preview, candidate or proposal id, stem of a track), so entries of different scopes are never interchangeable.
- **FR-003**: A lookup MUST return audio only when every key part matches exactly; cached audio MUST be immutable once stored.
- **FR-004**: An edit to the song MUST drop the song-scoped entries of other revisions; a change of instrument source MUST drop every entry.
- **FR-005**: Replacing, applying, rejecting or withdrawing a provider proposal or candidate MUST drop that proposal's entries; a new set of proposals MUST drop the previous set's entries.
- **FR-006**: Total cached audio MUST stay within a byte limit (default 256 MiB), evicting least recently used entries; an entry larger than the limit MUST NOT be kept.
- **FR-007**: Render failures MUST NOT be cached.
- **FR-008**: The cache MUST be safe for use from a worker thread (MG-519) and the GUI thread at the same time.
- **FR-009**: The cache and key derivation MUST be Qt-free; the transport and meters use it through the shared transport.
- **FR-010**: Hit, miss, eviction and invalidation counts and current bytes MUST be observable.
- **FR-011**: The cache MUST NOT persist anything, contact the network or change the song.

### Key Entities

- **Render key**: scope, revision hash, instrument id, region, settings key; its digest.
- **Cache entry**: key, immutable audio buffer, byte size, last-use order.
- **Cache statistics**: hits, misses, evictions, invalidated entries, bytes, entries, limit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A repeated audition with unchanged inputs performs 0 renders and is sample-identical.
- **SC-002**: 100% of the listed change kinds produce a different key and a miss.
- **SC-003**: After an edit, 0 song entries of earlier revisions remain; after a proposal set changes, 0 entries of earlier proposals remain.
- **SC-004**: Cached bytes never exceed the limit in a randomized insert/lookup sequence of 1,000 operations.

## Assumptions

- Memory-only cache; a disk cache of rendered audio is out of scope (workspace "previews/cache" is optional per autocreator section 5 and not needed here).
- 256 MiB default is about 25 minutes of stereo float audio at 44.1 kHz; configurable in code.
- The SoundFont backend name includes the SoundFont hash (MG-294 resolves backends by an approved SoundFont sha256), so a changed SoundFont changes the instrument id; a backend that does not expose a stable id is not cached.
