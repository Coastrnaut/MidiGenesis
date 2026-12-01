# Feature Specification: MG-430 Large-score indexing

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `430-mg-430-large-score-indexing`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-430 Large-score indexing: Build interval/pitch indexes and visible-range culling, batched painting and bounded caches. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: 100k note stress fixture, measured frame and hit-test latency; no per-note QWidget. Preserve existing functionality and approved Round 3 decisions."

**Context**: Full songs with many tracks can hold tens of thousands of notes. The roll must stay responsive: drawing a
frame and finding the note under the pointer must only look at what is near the view, and lookups by note identity
must not scan the whole song. AutoCreator section 7 sets design targets (not observed results): 100k-note stress p95
visible rendering at most 16.7 ms on a documented reference host, at most 33 ms on the fallback path, at most 100 ms
input feedback, reporting actual hardware and variance. This feature adds the missing indexes and bounded caches,
builds a 100k-note stress fixture and measures, on this host, what the roll actually achieves.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blocker: the "documented reference host" for the design targets is not designated; this run reports this host's hardware and numbers only.

- Q: What exactly is timed as a "frame"? → A: Two numbers: frame preparation (building the draw list from the scene for a view, Qt-free, in the core check) and raster paint (executing that list with the software painter into an image of the view size, in the MG-429 benchmark tool); both are reported, neither is claimed as display refresh latency.
- Q: How are timings kept from making CTest flaky? → A: The CTest checks assert correctness and loose sanity bounds only (frame preparation p95 under 250 ms, hit test p95 under 20 ms); the measured distributions are printed and copied into evidence; design targets are compared in the evidence text, not asserted.
- Q: What does the cache key cover? → A: View width, height, horizontal scroll and zoom, vertical scroll and row height, a digest of the theme colours used by background and grid, and a fingerprint of the meter map and ticks per quarter; a key mismatch always rebuilds.
- Q: How is "no per-note widget" demonstrated? → A: An offscreen widget test loads an empty song and then the 100k fixture into the roll and compares the recursive child widget count (and that no child count grows with notes); it also times one real raster paint of the roll with the fixture.
- Q: What does the stress fixture contain? → A: Seeded generator: 7 tracks (drums on channel 10, bass, piano chords, lead, pad, strings, arpeggio) over 160 bars of 4/4 at 480 PPQ, exactly 100,000 notes, pitches by track register, mixed lengths including a few whole-song pedal notes; deterministic for a seed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A large song stays responsive (Priority: P1)

A musician opens a song with about 100,000 notes across 7 tracks and 160 bars, scrolls, zooms and clicks notes. The
frame preparation and hit testing work only on the visible region; the time per frame and per click is measured and
reported with the host's hardware.

**Why this priority**: Acceptance "100k note stress fixture, measured frame and hit-test latency".

**Independent Test**: The stress fixture is generated deterministically; frame preparation and hit-test timings
(median, p95, max over many views) are printed with the host description; examined-note counts show culling (only a
small fraction of the song is examined per frame).

**Acceptance Scenarios**:

1. **Given** the 100k-note fixture, **When** 200 random views at typical zoom are prepared, **Then** the timings are reported and every view's draw commands equal those of a brute-force reference that scans all notes.
2. **Given** the fixture, **When** 10,000 random pointer positions are hit-tested, **Then** each result equals a brute-force scan and the latency distribution is reported.

---

### User Story 2 - Lookups by note do not scan the song (Priority: P1)

Selection outlines, previews, the overlap pick list and identity checks look notes up by ID. Those lookups take
constant expected time, so a frame with many visible notes does not degrade with song size.

**Why this priority**: Without it, identity lookups dominate frame time on large songs.

**Independent Test**: For the fixture, every note ID resolves to the same note as a linear scan; the lookup cost does
not grow with the song size (timed at 10k and 100k notes).

---

### User Story 3 - Bounded memory for caches (Priority: P2)

Repeated frames at the same view reuse the background and grid commands from a cache; the cache holds a fixed
maximum number of entries and is invalidated when the meter map, theme or view geometry changes.

**Why this priority**: "Cache grid and labels" (AutoCreator section 4) with bounded memory.

**Independent Test**: The cached output equals freshly built output for random sequences of views (including
returning to earlier views); the entry count never exceeds the bound; hits and misses are counted.

---

### User Story 4 - No per-note widgets (Priority: P2)

However large the song, the roll creates no widget per note: the number of child widgets of the roll is the same for
an empty song and for the 100k-note fixture.

**Why this priority**: Acceptance "no per-note QWidget"; Round 3 rule "no per-note QWidget or unbounded scene objects".

**Independent Test**: Count the roll's child widgets before and after loading the fixture.

### Edge Cases

- Very long notes spanning the whole song: still found by range queries (index bound by the longest note).
- Many notes at one tick and pitch (stacked duplicates): hit testing returns them all as candidates.
- A view that shows no notes (silence, out of pitch range): examines no or very few notes.
- Theme or meter change: cached grid is not reused.
- Song edits: the scene (and its indexes) is rebuilt; caches keyed on content are not reused across a different scene.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Range queries MUST examine only notes whose start lies within the queried time window extended by the longest note duration, skipping fixed-size blocks that cannot reach the window, and MUST additionally skip blocks whose pitch span lies outside the queried pitch range.
- **FR-002**: Note lookup by ID MUST be constant expected time and return the same note as a scan.
- **FR-003**: The roll's frame preparation MUST produce exactly the same draw commands as before this feature (index changes are not observable in output).
- **FR-004**: A bounded cache MUST reuse background and grid commands for identical view geometry, theme and meter map; at most 16 entries; least recently used eviction; hit/miss counters.
- **FR-005**: The system MUST provide a deterministic 100k-note, 7-track, 160-bar stress fixture generator.
- **FR-006**: The system MUST measure and report, on the host running the check, scene build time, frame preparation time (median/p95/max), hit-test latency (median/p95/max) and the fraction of notes examined per frame, with the host description.
- **FR-007**: The roll MUST NOT create widgets per note; child widget count is independent of song size.

### Non-functional Requirements

- **NFR-001**: Indexes and caches are Qt-free core logic; derived data only, never persisted.
- **NFR-002**: Memory for indexes is linear in the note count; caches are bounded by entry count.
- **NFR-003**: Reported numbers are real measurements of this host with spread; design targets are compared, not claimed, and a miss is reported as a miss.

### Non-goals

- Multi-threaded scene building, GPU instancing, incremental (per-edit) index updates, level-of-detail note merging.

### Error states

- Scene bound exceeded (existing pianoroll.too_many_notes), unchanged.

### Data ownership

- Indexes and caches are derived view data owned by the scene/roll; the song is never written.

### Key Entities

- **Note ID index**: note ID -> (track, position) for one scene.
- **Block pitch span**: lowest/highest pitch per block of the per-track interval index.
- **Grid cache**: bounded map from (geometry, theme, meter map) to background/grid commands.
- **Stress fixture**: deterministic song (seeded) of 100,000 notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of 200 stress views produce draw commands identical to the brute-force reference; 100% of 10,000 hit tests equal brute force.
- **SC-002**: At typical zoom (about 8 bars of 160 by 75 rows visible, i.e. 5.1% of the song's time), at most 6% of the fixture's notes and at most twice the notes actually inside the view's time and pitch window are examined per frame. (Revised at implementation: the first draft's 5% bound was below the view's own share of the song's time.)
- **SC-003**: Timings (scene build, frame preparation p50/p95/max, hit test p50/p95/max, raster paint from MG-429's benchmark) are recorded with host hardware; the 16.7 ms rendering design target is compared and reported as met or missed.
- **SC-004**: Cache entries never exceed 16; cached and fresh outputs are identical in 100% of at least 2,000 random view sequences.
- **SC-005**: The roll's child widget count is identical for an empty song and the 100k fixture.

## Assumptions

- Typical zoom: 1 px per 4 ticks at 480 PPQ and 8 px rows on a 1200 x 600 view (8.3 bars by 75 rows); sources S668, S669 (Qt painting performance guidance and interval query literature).
