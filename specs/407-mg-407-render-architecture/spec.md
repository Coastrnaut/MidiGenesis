# Feature Specification: MG-407 Render architecture

**Feature Branch**: `worktree-agent-a7a892f10ec719927` (spec directory `407-mg-407-render-architecture`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-407 Render architecture: Separate musical scene, viewport transform, hit testing and renderer backend. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Same scene drives raster and optional accelerated paint; Qt-free core preserved. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: the ledger names MG-406 (studio shell) as the conservative predecessor. MG-407 is built ahead
of the shell phase (MG-392..MG-406) because it is a pure model and render contract with no shell dependency; the
shell will host the roll widget later. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Is the scene persisted or saved anywhere? → A: No. The scene is a derived, disposable read model rebuilt from a song snapshot; nothing about it is written to disk. Persisted view state (visibility, order, colour) belongs to the layer model (MG-409) and the future workspace view preferences.
- Q: When the song changes, is the scene patched incrementally or rebuilt? → A: Rebuilt from the new snapshot (one build per published revision, never per mouse event). Incremental updates are a later optimisation (MG-542+) and must produce an identical scene.
- Q: On which thread may the scene be built and used? → A: Built from an immutable snapshot on any thread; a built scene is immutable and safe to read concurrently; painting and hit testing happen on the UI thread only. No provider or generation work touches it.
- Q: How is "same scene drives raster and optional accelerated paint" demonstrated without implementing a GPU backend? → A: The GUI paint routine takes a generic painter target, not a specific widget; tests run the same routine on two different paint targets (an image and a recorded picture) and a toolkit-free recording backend, and check identical command streams and matching pixels. The accelerated widget is a documented hook that will call the same routine; no GPU claim is made.
- Q: What does a failed scene build do to the display? → A: The build returns a typed error and the caller keeps showing the previous valid scene (or an empty scene with the error text); the song is never modified by a failed build.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Several tracks drawn from one musical scene (Priority: P1)

A musician opens a song with several tracks. The piano roll shows the notes of every visible track at the same
time. What is drawn comes from one shared musical scene built from the song (notes with their stable IDs, grouped by
track), never from a second copy of the score, so the roll always shows exactly the notes the song contains.

**Why this priority**: The layered roll (MG-407..MG-431) cannot exist without a scene that holds more than one track;
the current roll draws and hit-tests a single track only.

**Independent Test**: Build a scene from a fixture song with several tracks and check that every note appears once
with its stable note ID and track ID, and that querying a time/pitch window returns exactly the notes that overlap
it (compared against a brute-force scan).

**Acceptance Scenarios**:

1. **Given** a song with three tracks, **When** the scene is built, **Then** it contains every note of every track once, keyed by stable note ID and track ID, and the song is unchanged.
2. **Given** a visible window covering bars 5-8 and pitches 48-72, **When** the scene is queried, **Then** it returns exactly the notes overlapping that window (same set as a brute-force scan), including long notes that started earlier.
3. **Given** the song changes, **When** the scene is rebuilt, **Then** the scene reflects the new notes and nothing from the old version remains.

---

### User Story 2 - Same scene, same picture on any paint backend (Priority: P1)

The roll paints in software (raster) on every machine, including remote desktop. A later, optional accelerated
backend must draw the same picture from the same scene. The scene produces a backend-neutral list of drawing
commands; each backend only executes that list.

**Why this priority**: This is the acceptance criterion: same scene drives raster and optional accelerated paint;
the software fallback must be fully functional.

**Independent Test**: Produce the draw list for a fixture viewport, execute it with the raster backend into an
image and with a Qt-free recording backend, and check both consumed the identical command sequence; check the raster
image has note pixels exactly where the draw list says.

**Acceptance Scenarios**:

1. **Given** a scene and viewport, **When** the draw list is produced twice, **Then** both lists are identical (deterministic).
2. **Given** a draw list, **When** the raster backend and the recording backend execute it, **Then** both report the same command count and order.
3. **Given** a rendered raster image, **When** a pixel inside a note rectangle is sampled, **Then** it has that note's fill colour; a pixel in an empty grid cell does not.

---

### User Story 3 - Clicking selects the right note on the right track (Priority: P1)

The musician clicks a note. Only notes of tracks that are visible and editable can be hit, and by default only the
active track; overlapping notes resolve deterministically; the right edge of a note is a resize handle.

**Why this priority**: Hit testing restricted to the active track by default is a stated Round 3 decision; wrong
hits edit the wrong track.

**Independent Test**: Hit-test points over a fixture with overlapping notes on two tracks under each policy and
compare with the expected note, track and part (body or resize edge).

**Acceptance Scenarios**:

1. **Given** two tracks with overlapping notes and track A active, **When** the user clicks the overlap, **Then** the hit is the track A note.
2. **Given** the "all editable tracks" policy, **When** the user clicks a region where two tracks' notes overlap, **Then** the hit is the topmost (front) layer's note and the result lists every overlapping candidate.
3. **Given** a point within the last few pixels of a note, **When** hit-tested, **Then** the part is "resize end".
4. **Given** a hidden track or a locked note, **When** clicked, **Then** it is not returned for editing (locked notes are reported as locked, not editable).

---

### User Story 4 - Offscreen notes are not drawn (Priority: P2)

A long song with tens of thousands of notes scrolls smoothly because only notes in the visible window are turned
into drawing commands, and commands are grouped by style so a backend can batch them.

**Why this priority**: Culling and batching are prerequisites for the 100k-note design target (MG-542..MG-551),
which this feature does not itself claim.

**Independent Test**: Build a 100,000-note scene, query a small window and check the number of examined items is
bounded (far fewer than the total) while results equal brute force; check draw commands are grouped by style key.

**Acceptance Scenarios**:

1. **Given** 100,000 notes spread over a long song, **When** a one-screen window is queried, **Then** the result equals brute force and the index examines fewer than 10% of the notes.
2. **Given** a draw list, **When** inspected, **Then** rectangles appear in contiguous batches per style, background before grid before ghost layers before active layer before overlays.

---

### Edge Cases

- Empty song or song with tracks but no notes: scene is empty, draw list has background and grid only, hit tests return nothing.
- Zero-duration or malformed notes: scene build skips notes with duration <= 0 or pitch outside 0..127 and counts them as rejected (never crashes, never draws them).
- Notes far outside the visible window (very long songs): no drawing coordinate exceeds the bounded drawable range (no giant coordinates handed to the backend).
- Very long notes starting long before the window: still found by the query.
- Duplicate note IDs within the song: the build reports an error rather than silently merging.
- Track removed from the song: rebuilding drops its items; hit testing never returns a removed note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a musical scene, independent of any GUI toolkit, built from the canonical song, holding for each note its stable note ID, stable track ID, start, duration, pitch, velocity and lock state, grouped by track.
- **FR-002**: The scene MUST be a read model: building or querying it MUST NOT modify the song, and it MUST NOT be a second editable copy of the score.
- **FR-003**: The scene MUST answer "which notes overlap this time range and pitch range" exactly (no misses, no false results) using an index that examines a bounded subset rather than every note.
- **FR-004**: The system MUST provide a viewport transform between musical positions (integer ticks, pitch rows) and viewport-relative drawing positions, whose exact definition and inverse are specified by MG-408; MG-407 MUST use it for every coordinate it produces.
- **FR-005**: The system MUST provide hit testing in the GUI-independent layer that returns note ID, track ID, part (body or resize end), whether the note is editable, and all candidates at the point, under a policy: active track only (default) or all visible editable tracks.
- **FR-006**: Hidden tracks MUST never be hit; locked notes and notes of locked tracks MUST be reported as not editable.
- **FR-007**: The system MUST produce a backend-neutral, deterministic draw list (rectangles, lines, text labels) with style keys, ordered by layer (background, grid, ghost tracks, active track, selection and overlays) and grouped by style within a layer.
- **FR-008**: Every coordinate in the draw list MUST be clipped to a bounded drawable range around the viewport so no backend receives giant coordinates.
- **FR-009**: The system MUST define a renderer backend interface that executes a draw list; MUST provide a raster software backend for the GUI and a toolkit-free recording backend for tests.
- **FR-010**: The design MUST allow an optional accelerated backend to execute the same draw list through the same paint routine; it is not implemented in this feature.
- **FR-011**: The existing single-track piano roll editor MUST keep working unchanged; the new scene MUST be able to represent its single-track view (one active visible track) for later migration.
- **FR-012**: The core composition library MUST remain free of GUI toolkit and network dependencies; the GUI-independent scene MUST build and pass its tests in the core-only configuration.
- **FR-013**: Scene build errors (duplicate note IDs, too many notes beyond a stated bound) MUST be reported as typed errors, not crashes; a failed build MUST leave the song untouched so the caller can keep its previous scene.
- **FR-014**: A built scene MUST be immutable and not persisted; a song change produces a new scene from the new snapshot.
- **FR-015**: The GUI paint routine MUST accept any painter target so the same routine serves the raster widget, offscreen images and a future accelerated widget.

### Key Entities

- **Note item**: one drawable note: note ID, track ID, start tick, duration, pitch, velocity, locked flag.
- **Track layer**: the items of one track, in a time index; layer order and visibility come from the layer model (MG-409); until then, song order and all visible.
- **Interval index**: per-layer structure answering overlap queries over time.
- **Viewport**: visible window and zoom (MG-408).
- **Hit result**: note ID, track ID, part, editable flag, candidates.
- **Draw list**: ordered commands with style keys and layer tags; the render contract.
- **Renderer backend**: executes a draw list (raster, recording; accelerated later).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For randomised fixtures (at least 1,000 random windows over a 100,000-note song), window queries match brute force in 100% of cases.
- **SC-002**: A one-screen query over a 100,000-note song examines fewer than 10% of the notes.
- **SC-003**: The same draw list executed by the raster and the recording backend yields the same command sequence in 100% of fixture cases, and sampled raster pixels match the draw list.
- **SC-004**: Hit testing returns the expected note, track and part for every scripted case (active-only, all-editable, overlaps, hidden, locked, resize edge).
- **SC-005**: The core-only configuration builds and runs the scene tests with zero GUI or network dependencies.
- **SC-006**: All existing tests of the single-track piano roll continue to pass unchanged.

## Assumptions

- The canonical score stays the source of truth (`Composition`); the durable workspace service (MG-317+) will publish read models later; the scene is rebuilt from whatever composition snapshot it is given.
- Scene bound: at most 2,000,000 notes per scene (well above the 100k design target); larger songs return a typed error.
- Resize handle width is 4 logical pixels, clamped to at most half the note width, matching the existing editor.
- Front-most layer for overlap resolution: active track first, then layer order (MG-409), later notes (higher start, then higher ID) on top within a track.
- Performance timing targets (16.7 ms p95) are measured in MG-542..MG-551, not claimed here.
- Accessibility equivalents (note list, keyboard) are later features (MG-527..MG-541); the scene exposes stable IDs they can use.
- No network, provider, durability or privacy surface: the scene reads an in-memory song and writes nothing; no user data leaves the process. Keyboard editing stays with the existing editor until MG-527+.
- Sources: Qt QPainter (S420), QOpenGLWidget (S421), 2D painting example (S422), Graphics View (S423), coordinate system (S424), QRhiWidget (S429, research only).
