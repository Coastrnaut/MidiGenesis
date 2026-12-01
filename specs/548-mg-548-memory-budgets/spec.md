# Feature Specification: MG-548 Memory budgets

**Feature Branch**: `548-mg-548-memory-budgets`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-548 Memory budgets: Measure score snapshots, caches, revision blobs and audio memory. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Configurable caps and clear degradation; no O(notes*revisions) unnecessary copies. Preserve existing functionality and approved Round 3 decisions."

**Context**: The studio holds music in memory in several places: the shown song, the stored head (song workspace), the
legacy (non-workspace) undo history, which keeps up to 200 full copies of the song, the roll's scene, and the playback
render cache of rendered audio (bounded at 256 MB, not configurable from the studio). In a song workspace the versions
themselves live in the database, not in memory. Nobody has measured these on the MG-543 stress songs, and nothing
tells the person when a limit changes behaviour.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: Where are the caps configured? → A: In the studio settings file (`memory/undoHistoryMb`, `memory/renderCacheMb`, megabytes); read at window start; no dialog in this feature. Invalid values fall back to the defaults with a status message.
- Q: Does the undo cap apply in a song workspace? → A: No: workspace undo/redo is durable history in the database (MG-379) and keeps no song copies in memory; the cap applies to legacy (non-workspace) mode, where every step holds a full copy.
- Q: How is "measured memory" defined? → A: Process private bytes (Windows PrivateUsage) before and after the action in the bench process, plus the peak working set; the estimate counts element storage (notes, controls, strings) only.
- Q: Where is the degradation notice shown? → A: As a status message and in the studio's notification list (existing hub), worded plainly with the limit; nothing modal.
- Q: Is the doubled head copy after an off-thread store (shown copy + stored head) a defect? → A: It is a constant factor (two copies), not per version; measured and reported; not removed in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Large songs do not exhaust memory through history (Priority: P1)

The person edits a 100,000-note song for a long session. Memory does not grow with the number of versions or undo
steps beyond a configured limit; when the legacy undo history reaches its limit the oldest steps are dropped and the
studio says so ("Undo keeps the last N steps to stay within the 512 MB memory limit").

**Why this priority**: Unbounded copies per edit (notes x steps) are the main way a large song can exhaust memory.

**Independent Test**: Make 30 edits of notes100k in a song workspace and in legacy mode; measure process private memory
after each; workspace growth per version is flat; legacy history bytes stay under the cap and the notice appears.

**Acceptance Scenarios**:

1. **Given** a song workspace, **When** 30 versions of a 100k-note song are stored, **Then** the measured memory growth per version is reported and does not scale with the number of versions (versions live in the database).
2. **Given** legacy mode and an undo cap, **When** edits exceed it, **Then** the history's estimated bytes stay at or below the cap, at least the current state and one undo step remain when they fit, and a plain notice says how many steps are kept.

---

### User Story 2 - Caps are configurable and validated (Priority: P1)

The owner sets the undo-history and rendered-audio limits (settings file); values outside the allowed range are
refused and the defaults are used with a plain message.

**Independent Test**: Valid, too small and too large values; the effective caps reported by the studio match.

---

### User Story 3 - Audio memory is bounded with clear degradation (Priority: P2)

When rendered audio would exceed the rendered-audio limit, older renders are evicted; a render larger than the limit is
played but not kept, and the studio says why replay renders again.

**Independent Test**: Render-cache cap smaller than one render: playback works, the cache refuses to keep it, the notice
text is available.

---

### User Story 4 - Measured memory report (Priority: P1)

A benchmark reports, per stress song, the estimated and measured size of one song copy, the scene, the workspace head,
growth per stored version, legacy history growth with and without the cap, and rendered audio bytes per minute, with
host metadata and load.

### Edge Cases

- Cap smaller than one song copy: the history keeps only the current state (no undo) and says so.
- Cap changed while a history exists: applied at once (oldest dropped).
- Zero or negative values, or values above 64 GB: refused (`memory.options`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free memory budget MUST define the undo-history cap (default 512 MB, 16 MB..64 GB) and the rendered-audio cap (default 256 MB, 16 MB..64 GB), validated with `memory.options`.
- **FR-002**: A Qt-free estimate of a song copy's bytes MUST be provided and checked against measured process memory (within a stated factor).
- **FR-003**: The legacy undo history MUST enforce the byte cap by dropping the oldest steps, keep the current state, count dropped steps, and expose the kept step count.
- **FR-004**: The studio MUST apply the caps from settings (`memory/undoHistoryMb`, `memory/renderCacheMb`), fall back to defaults on invalid values with a plain message, and show a plain notice when history steps were dropped or a render was too large to keep.
- **FR-005**: The song workspace path MUST not keep per-version song copies in memory: memory growth per stored version is measured and must not grow with the version count (bench checks the slope).
- **FR-006**: The benchmark MUST report the measurements of User Story 4 in a JSON report with a checker and negative fixtures.

### Non-functional requirements

- **NFR-001**: Budget, estimate and history cap are mg_core (no Qt); constants checked with static_assert.
- **NFR-002**: Measurements on this host with load recorded; no claim beyond the measured songs.
- **NFR-003**: Existing undo, workspace, playback and cache tests stay green.

### Key Entities

- **MemoryBudget**: undoHistoryBytes, renderCacheBytes.
- **History memory state**: kept steps, estimated bytes, dropped steps.

### Non-goals

- Paging songs to disk, compressing history, limiting the workspace database size (MG-546), a settings dialog.

## Success Criteria *(mandatory)*

- **SC-001**: Legacy history estimated bytes never exceed the cap after any edit in the test (0 violations).
- **SC-002**: Workspace memory over at least 40 stored versions (60 for song160 and notes100k) is reported; the memory retained over the second half (lowest private bytes of the second half minus the lowest of the first half) is below a tenth of what one retained song copy per version would take. (Implementation finding: private bytes form a sawtooth - transient serialization memory rises for several versions and is released - so the floor, not the slope, measures what is retained; the slope and the peak are reported as measured.)
- **SC-003**: Every refused cap value yields the defaults and a message (100% of invalid cases).
- **SC-004**: The estimate of one song copy is within a factor of 2 of the measured private-memory delta for notes100k and notes1m.

## Assumptions

- Defaults: 512 MB history (about 25 copies of a 100k-note song by the estimate, at least 2.5 of a 1M-note song) and the existing 256 MB render cache.
- Measured private memory includes allocator slack; the estimate counts element storage only.
