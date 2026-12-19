# Feature Specification: Whole-song zoom frame and hit check on the piano roll

**Feature Branch**: `feat/g002-privacy` (group branch; spec folder `1296-mg-1296-privacy-provider-piano-roll-musician-interact`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1296 Privacy/provider: piano roll, musician: interact. AC-1: Whole-song zoom, measure
warmed/cold raster frames and note hit target at same zoom. Plant fast density rendering that selects wrong underlying
notes. AC-2: Read wall time distribution on stated 100k/1M stress scenes; compare p95 to 33 ms. Plant work deferred until
draw after preparation finishes. AC-3: Force raster at whole-song zoom, measure p95 and independently map clicks to note
identities. Plant incorrect level-of-detail hit grid with unchanged frame times."

## Context

The frame budget bench (MG-544) measures scroll, zoom and overlay gestures and the hit testing of MG-407 is checked at
ordinary zooms. Nobody checks the view a musician uses to find a place in a large song: the whole song zoomed out to fit
the window, where thousands of notes share one pixel column. Two failures hide there. A drawing shortcut for dense views
can make frames fast while a click lands on a different note than the one drawn under the pointer. And a measurement that
stops when the frame is prepared misses work that was only deferred to the moment the frame is drawn. This feature
measures complete whole-song frames (prepared and drawn, first frame and repeated frames) on the software (raster) path
and checks every sampled click against the note drawn under it.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Which clicks are sampled? → A: A fixed 32 x 32 grid of points over the view (empty pixels included) plus the centre
  pixel of up to 1,024 drawn notes chosen evenly in paint order; 2,048 clicks at most per scene.
- Q: What view size is the whole-song view? → A: 1,600 x 512 logical pixels: 128 pitch rows of 4 pixels, and the
  smallest integer ticks-per-pixel that fits the song's last note end into 1,600 pixels.
- Q: How many warm frames are measured? → A: 20 for song160 and notes100k, 5 for notes1m (each row records its count);
  the cold frame is measured once before them.
- Q: Does missing the 33 ms target fail the CTest check? → A: No. The CTest verdict covers click identity and the plant
  detection; the 33 ms comparison is printed per scene ("met"/"missed") and enforced only when the caller asks for it in
  an optimized build.
- Q: How are the plants made cheap enough for CTest? → A: They run on song160: the deferred plant waits 40 ms inside
  drawing (3 warm frames), the two hit plants keep the product's frames and alter only the click mapping.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A click at whole-song zoom selects the note that is drawn there (Priority: P1)

A musician zooms out until the whole song fits the window and clicks a note. The note that is selected is the note drawn
front-most under the pointer, never a neighbour picked by a shortcut used for dense views.

**Why this priority**: a wrong selection edits the wrong music; speed means nothing if the click is wrong.

**Independent Test**: on a stress song at whole-song zoom, a fixed set of click points is mapped to notes by the view and,
independently, by the list of note rectangles actually drawn in that frame; every click must agree.

**Acceptance Scenarios**:

1. **Given** the song160, notes100k or notes1m stress song at whole-song zoom, **When** the sampled clicks are mapped,
   **Then** each click's selected note (or "no note") equals the front-most drawn note at that pixel, and the report
   gives the number of clicks, hits and mismatches.
2. **Given** a planted fast density renderer that draws the same picture but maps a click to another note of the same
   pixel area, **When** the check runs, **Then** it fails and names the mismatching clicks.
3. **Given** a planted level-of-detail hit grid that is wrong while its frame times are unchanged, **Then** the check
   fails on the hits although its timing figures equal the product's.

### User Story 2 - Whole-song frames are measured cold and warm, including the drawing (Priority: P1)

The owner reads, per stress song, the wall time of the first (cold) whole-song frame and the distribution of repeated
(warm) frames (p50, p95, max), each frame counted from the start of preparation to the end of drawing, compared with the
33 ms target.

**Why this priority**: it is the acceptance's measurement; the comparison must be honest about deferred work.

**Independent Test**: run the measurement on song160 and the stated notes100k and notes1m scenes; each row has the cold
figure, warm p50 <= p95 <= max, frame count and "33 ms: met" or "33 ms: missed".

**Acceptance Scenarios**:

1. **Given** the notes100k and notes1m scenes, **When** the measurement runs on the forced raster path, **Then** each row
   reports cold ms, warm p50/p95/max ms, the frame count and the 33 ms comparison of the warm p95.
2. **Given** a planted renderer whose preparation returns at once and whose work is deferred until drawing, **When** it is
   measured, **Then** the reported frame times include the deferred work (p95 at least the planted delay) and the 33 ms
   comparison reports "missed".
3. **Given** an unoptimized (debug) build, **Then** the figures are reported and the 33 ms comparison is labelled
   "not enforced" for the verdict; missing the target is a reported result, never hidden.

### Edge Cases

- A click on empty space maps to "no note"; the view and the drawn list must both say so.
- A song with no notes: the frame is measured, every click is "no note".
- Notes narrower than one pixel are drawn one pixel wide; the click rule uses the same rectangle.
- A refused stress case (unknown name, out of bounds) fails before anything is measured.
- The accelerated path is not used: the measurement always forces the software (raster) path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST fit the whole song into the view (every note's start and end inside the view horizontally,
  all 128 pitch rows vertically).
- **FR-002**: A measured frame MUST span preparation and drawing into a software pixel buffer; cold is the first frame
  with empty caches, warm frames repeat the same view.
- **FR-003**: The report MUST give, per scene, cold ms, warm p50, p95 and max ms, the warm frame count and the 33 ms
  comparison of the warm p95 ("met", "missed").
- **FR-004**: Click identity MUST be checked at the same zoom against an independent mapping built from the rectangles
  drawn in that frame (front-most drawn note: of the drawn note rectangles containing the pixel, the one painted
  last; the active layer is painted after every other layer), over a deterministic click sample that includes empty pixels and the
  centres of drawn notes.
- **FR-005**: The verdict MUST fail on any click mismatch, naming at most 10 example clicks, whatever the frame times.
- **FR-006**: The 33 ms comparison MUST be part of the verdict only in optimized builds when the caller asks for it;
  otherwise it is reported only.
- **FR-007**: The measurement MUST be deterministic in its inputs (stress cases from the MG-543 catalogue, fixed click
  sample), read no file, send nothing and change no rendering behaviour of the studio.

### Key Entities

- **Whole-song frame report**: scene name, note count, view size, cold ms, warm p50/p95/max ms, frame count, 33 ms
  comparison, clicks, hits, mismatches, example mismatches.
- **Frame renderer under test**: prepares a frame, draws it into a pixel buffer and maps a click to a note; the product
  renderer and the planted ones share this shape.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On song160, notes100k and notes1m at whole-song zoom, 100% of the sampled clicks agree with the drawn
  note under them.
- **SC-002**: Each of the three plants (wrong density hits, deferred drawing work, wrong level-of-detail hit grid) is
  caught: the two hit plants fail on mismatches, the deferred plant reports p95 at or above its planted delay.
- **SC-003**: Every scene row reports cold, warm p50/p95/max and the 33 ms comparison; the actual figures of this host are
  printed, never asserted for another host.

## Assumptions

- "Raster frame" is the software path: the toolkit-free draw list executed into an in-memory pixel buffer, the same
  commands the studio's raster backend paints; window presentation is excluded (as in MG-544).
- The notes1m scene is measured with 5 warm frames to bound the test time; each row records its frame count.
- Hit identity uses the inspection rule (every visible layer, active layer in front), matching how notes are drawn.
- The 33 ms target is the MG-544 fallback target for the software path; this host is not a documented reference host.
