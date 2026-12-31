# Feature Specification: MG-3082 Whole-song zoom stays inside the frame budget on the 100,000-note song

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Review bundled RR16-0007 (source r8-decisions.tsv:351), studio window piano-roll-screen#2, start: the notes100k fixture. "raster p95 under 33 ms; clicks select same note with level of detail"; oracle: a planted run where the zoom-whole-song-within-frame-budget step is skipped must fail.

## What already exists on main

MG-1296 built the whole-song zoom bench: include/midigenesis/pianoroll/whole_song_bench.h, src/pianoroll (measureWholeSong), and tests/core_standalone/whole_song_bench_check.cpp with three tests:
- backlog.cap_0010.ac01_whole_song_zoom_hits: notes100k and song160 at whole-song zoom, every sampled click maps to the note drawn front-most under it (0 mismatches); a density plant that maps clicks to another note fails.
- backlog.cap_0010.ac02_stress_scene_p95: notes100k and notes1m timed cold and warm; a plant that defers preparation work into drawing misses 33 ms and, with the target enforced in optimized builds, fails.
- backlog.cap_0010.ac03_forced_raster_click_identity: a wrong level-of-detail hit grid with unchanged frames fails.

The "clicks select the same note with level of detail" half of RR16-0007 is therefore met on main (ac01, ac03). The gap is the other half: for the product renderer on notes100k the 33 ms target is printed ("met" or "missed") but never required.

## Clarifications

### Session 2026-12-22

- Q: Is the 33 ms target required on whichever host runs the gate? → A: Yes, in optimized builds, with the test running alone; this narrows MG-1296's "not a reference host" for notes100k and is a reversible lead default that needs a lead ruling.
- Q: Which planted fault stands for the skipped step? → A: The existing deferred-preparation plant, run on notes100k with the target required (its preparation step is skipped and done while drawing).
- Q (research, 2026-12-25): How many runs? → A: Five, after one warm-up. Other work can only add time, so the least disturbed run is judged; this replaces the single run and the rerun rule below.
- Q: Is this a new test or a change to the existing ones? → A: A new test, backlog.rr16_0007.ac01_notes100k_p95_required; backlog.cap_0010.ac01..ac03 are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The whole 100,000-note song draws within the frame budget (Priority: P1)

A musician zooms the roll out to the whole song on a very dense song (100,000 notes). Each redraw finishes within 33 ms at the 95th percentile on the software drawing path, so the roll stays responsive, and every click still picks the note drawn under the pointer.

**Why this priority**: It is the only unmet half of RR16-0007.

**Independent Test**: Run the bench on notes100k with the target required, in an optimized build: p95 of the warm frames is under 33 ms in at least one of five runs and there are 0 click mismatches; the planted renderer misses in all five.

**Acceptance Scenarios**:

1. **Given** the notes100k song fitted to the whole-song view, **When** five runs of 20 warm frames are drawn in an optimized build, **Then** the 95th-percentile frame time is below 33 ms in at least one run and the test passes.
2. **Given** the same song, **When** clicks are sampled over the frame, **Then** every click selects the note drawn front-most under it (0 mismatches).
3. **Given** a planted renderer that skips the whole-song preparation step and does it while drawing, **When** the same five runs are made with it, **Then** every one of them misses the target.
4. **Given** a debug build, **When** the test runs, **Then** the timing is reported but not required (as for the existing plant check), and click identity is still required.

### Edge Cases

- The 1,000,000-note scene stays reported only; this id requires the target on notes100k alone.
- A slow or loaded host: the test runs alone (no other tests at the same time), as the existing timing tests do. Other work can only add time, so the least disturbed run is judged; five misses block the batch and the numbers go to the lead.
- The empty song: unchanged, covered by ac01.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In an optimized build the test warms up once, then makes five runs of 20 warm frames on notes100k, prints every p95 (nearest rank) and marks each run at 33 ms or more MISSED. It passes when at least one run is under 33 ms and fails when all five miss.
- **FR-002**: Every run MUST report 0 click mismatches.
- **FR-003**: A planted renderer that adds 40 ms to every frame MUST miss the target in all five runs. A p95 of exactly 33.0 ms is a miss for this id (the bench line may still print met).
- **FR-004**: Debug builds MUST report the timing without requiring it; click identity is required in every build.
- **FR-005**: The requirement is checked by a new test, backlog.rr16_0007.ac01_notes100k_p95_required. The existing tests backlog.cap_0010.ac01..ac03 MUST keep their names and behaviour.
- **FR-006**: The test reads no file, sends nothing and calls no provider.

## Success Criteria *(mandatory)*

- **SC-001**: notes100k, five runs of 20 warm frames, optimized build: p95 < 33 ms in at least one run, 0 mismatches in all.
- **SC-002**: The planted renderer misses the target in 5 of 5 runs.
- **SC-003**: The three existing whole-song tests still pass unchanged.

## Assumptions

- "Raster" is the software drawing path the bench already measures (the fallback path the 33 ms target was set for).
- This is the smallest testable reading of RR16-0007: require the target the bench already measures. If the gate host misses 33 ms on notes100k, that is a real product finding to fix in the renderer, not a reason to loosen the test. The MG-1296 decision that "this host is not a reference host" is narrowed here for notes100k only; this needs a lead ruling (Clarifications Q1).
- No song is edited, so no edit path or song kind is involved; no lock or guard.
- No metric registry rows and nothing the CHART reads.
- Qt-free core test; about 1 h; no split.
