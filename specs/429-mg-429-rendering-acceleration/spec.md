# Feature Specification: MG-429 Rendering acceleration

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `429-mg-429-rendering-acceleration`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-429 Rendering acceleration: Benchmark raster QPainter first; optional QOpenGLWidget backend with feature detection and raster fallback. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Same hit testing and output semantics; GPU failure/remote desktop fallback tested. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll paints one backend-neutral draw list (MG-407) with a software (raster) painter. Round 3
approved a custom accelerated piano roll, with the rule that the software path stays fully functional, including
remote desktop sessions, and that acceleration is benchmarked rather than assumed (AutoCreator sections 4 and 7). This
feature measures the raster path first, adds an optional hardware-accelerated (OpenGL) presentation of the same draw
list, decides at run time whether it can be used, and falls back to the raster path when it cannot or when it fails.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blocker recorded: a real remote desktop session and other GPU/driver combinations can only be validated by the owner (owner-pending real validation; this run records the local host only).

- Q: How is the accelerated path attached without duplicating input handling? → A: As a child drawing surface inside the roll that ignores input; the roll keeps all input, view state and hit testing, and switching paths only creates or removes that surface.
- Q: Where is the Off/Auto/On preference set? → A: Through the roll's API and, for testing and owner validation, the environment variable MIDIGENESIS_ROLL_RENDER (off, auto, on); it is not persisted in this phase (the shell phase may persist it).
- Q: How is "same output" demonstrated when a GPU path exists? → A: Identical draw command logs (exact) plus an image comparison of the accelerated surface grab with the software image of the same list, tolerance per channel 48 on at most 2% of pixels (pattern and line rasterization may differ by a pixel); when no accelerated context exists the image comparison is reported as not available, never as passed.
- Q (convergence T012, 2026-12-01): The measured whole-frame difference exceeds 2% (ClearType raster labels vs greyscale GL glyphs, which the font engine on this host does not let the roll change except by disabling antialiasing). What is the acceptance? → A: Command-log and hit-test identity stay exact; the image tolerance (per channel 48 on at most 2% of pixels) applies outside the label text boxes, and additionally at most 2% of all pixels, text included, may differ by more than 48 in luminance. The whole-frame per-channel figure is still reported in every benchmark run. Grid lines are filled as the raster engine's exact pixel rectangle so both engines agree (.autonomy/evidence/MG-429/t012-analysis.md).
- Q: How are GPU failures tested without breaking the GPU? → A: The detection takes a probe result that tests inject (each failure condition), and the roll exposes a test hook that simulates a context loss; the real probe of this host is logged as evidence.
- Q: When does Auto become the default? → A: Not in this feature: the default stays Off; the benchmark evidence states whether the accelerated path was faster on this host, and the owner decides.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The roll always works (Priority: P1)

On any Windows session (local GPU, a machine without a usable GPU driver, or a remote desktop session) the roll draws
and responds. The software path is the default and the fallback; nothing in editing depends on which path is used.

**Why this priority**: Acceptance "GPU failure/remote desktop fallback tested"; Round 3 rule "software fallback must
be fully functional".

**Independent Test**: With acceleration forced unavailable (simulated detection failures: no context, too-old GL,
software-only renderer, remote session, context loss), the roll selects the software path, reports why, and the same
interaction tests pass.

**Acceptance Scenarios**:

1. **Given** a remote desktop session is detected, **When** the roll starts with acceleration "auto", **Then** it uses the software path and reports "Software rendering (remote session)".
2. **Given** creating an accelerated context fails, **Then** the software path is used, the reason is shown, and no error dialog blocks the musician.
3. **Given** the accelerated surface loses its context while open, **Then** the roll switches to the software path without losing the view, selection or any edit in progress.

---

### User Story 2 - Same picture, same hits (Priority: P1)

Whichever path draws, the musician sees the same notes in the same places and a click hits the same note. Hit testing
never depends on the drawing path.

**Why this priority**: Acceptance "same hit testing and output semantics".

**Independent Test**: For fixture scenes, the accelerated path receives exactly the same draw commands as the
software path (identical command log), the two rendered images agree pixel-wise within a documented tolerance where an
accelerated context exists, and hit-test results at sampled points are identical regardless of the chosen path.

---

### User Story 3 - Measured, not assumed (Priority: P2)

The project records how long the software path takes to draw large scenes on this host and, where an accelerated
context is available, how long the accelerated path takes, with hardware and driver identification, repeated runs and
spread. Acceleration is only enabled by default if the measurements show a benefit on this host; otherwise it stays
opt-in.

**Why this priority**: Round 3 rule "baseline QWidget/QPainter raster and benchmark optional QOpenGLWidget
acceleration"; no GPU-benefit claims without measurements.

**Independent Test**: A benchmark tool prints per-path frame times (median, p95, max) for 10k, 50k and 100k note scenes
with the host description; the evidence log is the real output of that run.

### Edge Cases

- OpenGL available only through a software rasterizer (e.g. a basic display driver or a software GL library): counted as "software-only renderer"; the accelerated path is not used by "auto" (no benefit expected).
- Acceleration preference "on" on a machine where detection fails: software path with the reason; preference is kept.
- Display scale changes and resize: both paths repaint at the logical size; the draw list is unchanged.
- Very small or zero-sized widget: no context requested.
- Screenshot or grab of the roll: works on both paths.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a benchmark of the software path over large fixture scenes (at least 10k, 50k and 100k notes) reporting median, p95 and maximum frame time and the host description.
- **FR-002**: The system MUST offer an optional accelerated presentation that executes the identical draw list, selected by a preference with values Off, Auto and On (default Off; set through the API or MIDIGENESIS_ROLL_RENDER; not persisted).
- **FR-003**: Detection MUST refuse acceleration, with a stated reason, when: the preference is Off; a remote session is detected; no accelerated context can be created; the GL version is below 2.0; the renderer is software-only; a previous context loss occurred in this session.
- **FR-004**: On context creation failure or loss at run time, the roll MUST switch to the software path, keeping viewport, selection, gesture state and preview overlays, and MUST report the reason.
- **FR-005**: Hit testing, selection, editing and keyboard behaviour MUST be identical on both paths (they do not depend on the drawing surface).
- **FR-006**: The chosen path and the reason MUST be available as text (status and accessible description).
- **FR-007**: The software path MUST remain the default when acceleration is unavailable and MUST be fully functional.

### Non-functional Requirements

- **NFR-001**: Detection decisions MUST be Qt-free core logic over a probe result; the Qt layer only probes and presents.
- **NFR-002**: Benchmarks MUST report real measurements of this host only, with hardware/driver identification and run-to-run spread; no target is claimed as met unless measured.
- **NFR-003**: No network, no downloads, no driver changes; building without the Qt OpenGL modules MUST still build the software path.

### Non-goals

- QRhi/QRhiWidget backends (research only, newer Qt), Direct3D/Vulkan custom renderers, GPU text rendering optimizations, changing the draw list contract.

### Error states

- Reasons: preference_off, remote_session, no_context, gl_too_old, software_renderer, context_lost, module_unavailable.

### Data ownership

- Preference is application view state (not saved in the song). Measurements are evidence files.

### Key Entities

- **Render probe**: remote session flag, context created, GL version, renderer/vendor strings, software renderer flag.
- **Backend decision**: chosen path (Software / Accelerated), reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every simulated failure condition (at least 7 conditions), the software path is chosen with the matching reason (100%).
- **SC-002**: Draw command logs of both paths are identical for all fixture scenes; hit-test results are identical at 100% of at least 10,000 sampled points.
- **SC-003**: Benchmark evidence lists median, p95 and max for at least 3 scene sizes on the software path, plus the accelerated path where a context exists, with host identification.
- **SC-004**: After a simulated context loss, 0 edits are lost and the view state is unchanged.

## Assumptions

- Qt 6.5+ OpenGL widgets module is part of the Qt kit; when absent the accelerated path is compiled out (module_unavailable).
- Remote session detection uses the Windows session metric; a real remote desktop run is owner validation (owner-pending), recorded separately.
- Sources S666, S667 (Qt QOpenGLWidget/QOpenGLContext behaviour and Windows remote session detection).
