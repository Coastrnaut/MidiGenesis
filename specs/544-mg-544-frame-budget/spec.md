# Feature Specification: MG-544 Frame budget

**Feature Branch**: `worktree-agent-a2e7e24cc65b3bdef` (spec directory `544-mg-544-frame-budget`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-544 Frame budget: Measure raster and accelerated rendering under scroll/zoom/overlay. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Target p95 <= 16.7 ms visible-frame work on documented reference host, fallback target <=33 ms; actuals reported. Preserve existing functionality and approved Round 3 decisions."

**Context**: AutoCreator section 7 sets design targets, not observed results: 100k-note stress p95 visible rendering
<= 16.7 ms on a documented reference host, <= 33 ms as the fallback target, with actual hardware and variance reported.
MG-429/MG-430 measured single random frames of one view; nobody has measured what a musician actually does with a
large song - scrolling along it, zooming in and out, and looking at a proposal overlay with a selection and the
playhead - on both the software (raster) path and the optional accelerated (OpenGL) path. This feature measures those
three gestures on the named stress cases (MG-543) and reports the actual p50/p95/max per frame against both targets,
with hardware, build, load and run-to-run variance. It changes no rendering behaviour.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blockers: (1) no "documented reference host"
is designated - results describe this host only; (2) this session has no hardware OpenGL driver (only the software
llvmpipe renderer in a remote session, MG-429), so the accelerated-path numbers here are software OpenGL and the
hardware-GPU measurement is owner-pending.

- Q: What exactly is "visible-frame work"? → A: Everything the application does on the UI thread to produce one frame after the view changes: applying the new view to the roll, building the frame's drawing commands and painting them (raster: the roll's own paint path into an image; accelerated: the same commands painted into an OpenGL frame buffer, waiting for completion). Presentation to the screen and compositor time are excluded and named as excluded.
- Q: Which target applies to which path? → A: The 16.7 ms target is the primary (one 60 Hz frame); the 33 ms target is the fallback for the software path (raster, the default and the remote-desktop path). Both paths are reported against both targets as "met" or "missed"; no target is claimed for a host other than this one.
- Q: What are the scroll, zoom and overlay gestures? → A: Scroll: 240 frames panning steadily right across the song at a fixed zoom (about 8 bars visible), wrapping at the end. Zoom: 240 frames stepping zoom in and out around the view centre between about 2.5 bars and the whole 160-bar song visible. Overlay: the scroll gesture with a proposal preview of about 2% of the notes (added, removed, changed), 1,000 selected notes and a playing playhead with a loop.
- Q: Which songs? → A: The MG-543 cases song160 (7,000 notes), notes100k and notes1m; the 100k case is the acceptance case, 1M is reported as a stress beyond it. Convergence amendment (2026-12-01): a first native run with 240 frames per gesture for notes1m was stopped after 65 minutes without finishing on this loaded host (each zoomed-out 1M frame takes seconds on the software paths), so notes1m runs 24 frames per run; every row records its own frame count.
- Q: How is variance reported? → A: Each case x gesture x path runs three times in the same process after one warm-up pass; the report gives p50, p95 and max per run and the spread of p95 across runs, plus CPU load before and after.
- Q: Does any automated test fail when a target is missed? → A: No. CTest runs a smoke pass (few frames, offscreen, no OpenGL) and validates the report's structure and label consistency; missing a target is a reported result, never a test failure and never hidden.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know the frame cost of real gestures (Priority: P1)

The owner runs one command on a Release build and reads, for each song size, gesture and drawing path, the per-frame
p50, p95 and max and whether the 16.7 ms and 33 ms targets were met on this host.

**Why this priority**: It is the acceptance ("actuals reported" against the targets).

**Independent Test**: Run the benchmark with a small frame count; every case x gesture x path row is present with
p50 <= p95 <= max and a met/missed label for both targets; the accelerated rows say "not available" when no OpenGL
context exists.

**Acceptance Scenarios**:

1. **Given** the notes100k song, **When** the scroll gesture is measured on the raster path, **Then** the report
   gives frames, p50, p95, max (ms) and "16.7 ms: met|missed", "33 ms: met|missed".
2. **Given** a platform without OpenGL, **When** the benchmark runs, **Then** the accelerated rows are reported as not
   available, never as met.

---

### User Story 2 - Hardware, build and variance are recorded (Priority: P1)

Every report names the CPU, logical processors, OS, compiler, Qt, build type, platform, OpenGL renderer and whether it
is a software renderer, remote session, CPU load before/after, and the p95 spread across three runs.

**Independent Test**: A checker validates the report: every field present, three runs per row, labels consistent with
the numbers.

---

### User Story 3 - Same picture under measurement (Priority: P2)

The measured frames are the real frames: each measured frame's drawing commands are the roll's own, and the overlay
gesture really draws the overlay (its frames contain overlay commands, the others do not).

**Independent Test**: The benchmark asserts that overlay frames contain proposal-overlay commands and that both paths
consume the identical command list for a sampled frame.

### Edge Cases

- No OpenGL context (offscreen platform, CTest): accelerated rows "not available"; raster rows still measured.
- Software OpenGL (llvmpipe, GDI Generic): rows labelled "software OpenGL", never presented as hardware acceleration.
- Loaded host: load recorded; a report with load above 50% is labelled loaded.
- Zooming out to the whole song makes every note visible: reported as measured, even when far above the targets.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A benchmark MUST measure the scroll, zoom and overlay gestures (Clarifications) on song160, notes100k and
  notes1m, on the raster path and, where an OpenGL context exists, on the accelerated path.
- **FR-002**: Visible-frame work MUST be timed per frame as defined in the Clarifications; presentation is excluded.
- **FR-003**: Per row: frames, p50, p95, max (nearest rank) per run, p95 spread across three runs, and met/missed for
  16.7 ms and 33 ms using the median-of-runs p95.
- **FR-004**: The report MUST record hardware, OS, compiler, Qt, build type, platform, OpenGL renderer/vendor, software
  renderer flag, remote-session flag, CPU load before/after and a UTC timestamp.
- **FR-005**: A checker MUST validate reports (rows complete, statistics consistent, labels match numbers, accelerated
  rows either measured or "not available").
- **FR-006**: Overlay frames MUST contain overlay drawing commands; for one sampled frame per row both paths MUST
  consume an identical command list.
- **FR-007**: The benchmark MUST NOT change any rendering behaviour or product default (software stays default).
- **FR-008**: The recorded result on this host, with its limits, MUST be stored as evidence and summarized.

### Key Entities

- **Row**: case, gesture, path, frames, runs[3] {p50, p95, max}, p95 spread, target labels.
- **Report**: schema `mg.frame.budget.v1`, metadata, rows.

## Success Criteria *(mandatory)*

- **SC-001**: The recorded report contains 3 cases x 3 gestures x 2 paths = 18 rows (accelerated rows measured or
  explicitly not available).
- **SC-002**: Every row has three runs and a met/missed label for both targets that agrees with its numbers.
- **SC-003**: The notes100k raster scroll p95 and its target labels are stated in the summary without rounding toward
  the target.
- **SC-004**: Existing roll tests remain green; no rendering default changes.

## Assumptions

- View 1200 x 600 logical pixels, row height 8, active track 3 of 7, as in MG-429/MG-430 benchmarks.
- Non-goals: optimizing rendering (later features), input latency (MG-545), display/compositor latency, GPU driver
  qualification.
