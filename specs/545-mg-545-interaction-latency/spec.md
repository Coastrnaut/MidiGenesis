# Feature Specification: MG-545 Interaction latency

**Feature Branch**: `worktree-agent-a2e7e24cc65b3bdef` (spec directory `545-mg-545-interaction-latency`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-545 Interaction latency: Measure selection, hit testing, drag preview and commit responsiveness. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Target p95 <=100 ms input feedback on 100k notes, no fake benchmark. Preserve existing functionality and approved Round 3 decisions."

**Context**: AutoCreator section 7 sets a design target (not an observed result) of at most 100 ms input feedback on
a 100,000-note song, with actual hardware and variance reported. MG-430 timed the core hit test in isolation. Nobody
has measured what the musician feels: from a mouse press, move or release arriving at the roll to the roll showing the
result (selection drawn, drag preview drawn, edit applied and drawn), with the song attached to a real durable
workspace. This feature measures those interactions through the real input path on the MG-543 stress cases and
reports p50/p95/max per interaction against the 100 ms target. It changes no behaviour.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. Owner blocker: no designated reference host;
results describe this host only. "No fake benchmark" is read as: real mouse events delivered through the toolkit's
event dispatch to the real roll widget with the real editor, document and durable workspace; no shortcut calls into
internal functions for the timed interactions (the core hit test is reported separately and labelled as such).

- Q: What is "input feedback" for each interaction? → A: The time from delivering the input event to the roll until the roll has finished repainting the frame that shows its effect: click select (press + release on a note -> selection outline drawn), drag preview (one pointer move during a drag -> preview drawn), commit (release ending a drag -> the edit is applied to the song through the editor and the new frame drawn). Operating-system input queueing and display presentation are excluded and named as excluded.
- Q: Is the durable save part of the commit latency? → A: No - the studio shows the edit first and stores it after a short pending window (MG-342). The commit row measures visible feedback; a separate row measures the durable flush of that edit (store returns), reported but not compared with the 100 ms input target.
- Q: How are repeated drags kept from changing the song? → A: Each drag is undone after measurement (untimed), so every repetition starts from the same song; the undo itself is not timed.
- Q: How many samples? → A: 200 click selects, 20 drags of 25 moves each (500 preview samples), 20 commits and 20 durable flushes per case and run; three runs; core hit test 10,000 points per run. Convergence amendment (2026-12-01): notes1m uses 3 drags per run (a run with 20 was stopped after about 70 minutes: each 1M-note commit and undo stores a full version); points are note centres where the press is unambiguous (exactly one candidate, its body), because a press on overlapping notes opens the MG-415 pick list instead of selecting.
- Q: Which songs? → A: song160, notes100k (acceptance) and notes1m (stress beyond the target), loaded into a temporary workspace.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know how fast the roll answers (Priority: P1)

The owner runs one command on a Release build and reads, per song size and interaction, p50/p95/max of the input
feedback time and whether the 100 ms target was met on this host.

**Independent Test**: A short run reports every case x interaction row with p50 <= p95 <= max and a met/missed label.

**Acceptance Scenarios**:

1. **Given** notes100k in a workspace, **When** 200 notes are clicked, **Then** the click-select row gives p50/p95/max
   and "100 ms: met|missed".
2. **Given** a drag of a note, **When** the pointer moves, **Then** every preview sample is the time from the move event
   to the finished repaint.
3. **Given** a drag release, **When** the edit is applied, **Then** the song changed through the editor (one new
   version after the flush) and the measured time includes the repaint.

---

### User Story 2 - Real path, not a fake (Priority: P1)

The interactions use real input events through the event dispatch into the real widget; the benchmark verifies that
each interaction had its effect (selection equals the clicked note; drag preview active; song changed after commit;
the undo restored it), and fails otherwise.

**Independent Test**: The benchmark's own effect checks; a run where an interaction had no effect fails.

---

### User Story 3 - Hardware and variance (Priority: P2)

Reports record hardware, OS, build, platform, load before/after, and the p95 spread over three runs.

### Edge Cases

- Click on empty space: not part of the sample (points are chosen on notes of the active track).
- A drag refused (locked note): not part of the fixture (no locks in the stress cases); a refusal fails the run.
- Loaded host: load recorded and labelled.
- notes1m may miss the target: reported as measured.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A benchmark MUST measure click select, drag preview, commit (visible) and durable flush on song160,
  notes100k and notes1m attached to a temporary durable workspace, plus the core hit test (labelled core).
- **FR-002**: Input MUST be delivered as real mouse events through the toolkit's event dispatch to the roll; the
  measured interval ends after the synchronous repaint of the roll.
- **FR-003**: Each sample's effect MUST be verified; a missing effect fails the run.
- **FR-004**: Per row: samples, p50/p95/max per run (nearest rank), median p95, spread, and met/missed for 100 ms
  (durable flush and core hit test: reported, label marked not applicable to the input target).
- **FR-005**: Reports MUST carry hardware/OS/build/platform/load metadata and be validated by a checker in CTest.
- **FR-006**: The song is restored after each drag (undo); the user's files are never touched (temporary workspace).
- **FR-007**: No product behaviour changes; offline.

### Key Entities

- **Row**: case, interaction (hit_test_core | click_select | drag_preview | commit | durable_flush), runs, median p95,
  spread, label.

## Success Criteria *(mandatory)*

- **SC-001**: The recorded report has 3 cases x 5 interactions = 15 rows with three runs each.
- **SC-002**: The notes100k click-select, drag-preview and commit p95 values and their 100 ms labels are stated in the
  summary.
- **SC-003**: Every timed sample passed its effect check.
- **SC-004**: Existing roll and workspace tests remain green.

## Assumptions

- Roll 1200 x 600, row height 8, zoom 1/13, active track 3 (MG-544 view), focus edit mode on the active track.
- Non-goals: optimization, OS input latency, display latency, keyboard interactions (MG-528 covers keyboard paths).
