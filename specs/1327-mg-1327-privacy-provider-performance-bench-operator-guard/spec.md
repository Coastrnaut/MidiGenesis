# Feature Specification: Whole-song bench with proposal hatching and notes that start off screen (MG-1327)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1327-mg-1327-privacy-provider-performance-bench-operator-guard`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1327 Privacy/provider: performance bench, operator: guard (source CAP-0041; units codex-wave-009:382,
codex-wave-009:383, codex-wave-009:442; nearest MG-551, MG-316), started under owner decisions 311 and 323. AC-1:
"Whole-song view with 100k notes and proposal hatching; time present plus offscreen-onset overlap checks. Plant fast
culling that drops sustained crossing notes." The ledger names no test; this spec names it
`backlog.cap_0041.ac01_whole_song_hatching_crossing_notes` after the source CAP-0041 (mismatch noted for the lead).

## Context

The whole-song bench (MG-1296) times complete piano-roll frames of the 100,000-note stress song zoomed out to fit the
window and checks that clicks land on the drawn note. Two things it does not see. First, a musician reviewing an AI
proposal sees it drawn over the song as hatched marks (added, removed and changed notes, MG-406); that overlay is the
heaviest frame and is never timed on a large song. Second, the bench only checks the whole-song view, where nothing is
off screen. As soon as the view is scrolled or zoomed in, a long note (a pad or a held bass note) that started before
the left edge still crosses the view. A fast culling shortcut that keeps only notes whose start lies inside the view
makes frames quicker and silently drops those sustained notes, and the musician no longer sees that a note is sounding.

The operator runs this bench as a guard before a performance claim: it times the frame with the proposal hatching
present, and it checks that every note and every proposal mark that overlaps the view is drawn, including those whose
onset is off screen.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which song and which proposal? → A: The notes100k stress case (MG-543, 100,000 notes, 160 bars, 7 tracks) with
  planted sustained notes added (16 notes of 8 bars each, one centred on each window's left edge, so crossing notes
  exist at every window edge; the stress song's three whole-song pedal notes cross every window too), and a planted proposal over it: 1,000 added, 1,000 removed and 1,000 changed notes spread evenly over the song
  (deterministic seed), drawn with the proposal overlay.
- Q: What does "time present" mean? → A: The frame time measured with the proposal hatching present: cold frame, then
  20 warm frames, each from the start of preparation to the end of drawing on the software path (as MG-1296), reported
  as cold, p50, p95 and max, next to the same figures without the overlay.
- Q: Which views are checked for off-screen onsets? → A: The whole-song view plus 16 scrolled windows at 16 times the
  whole-song zoom, their left edges evenly spaced over the song (window k at (k + 0.5) / 16 of the song's length), and
  each planted sustained note centred on one window's left edge, so every
  window has at least one note that starts before its left edge and ends inside or after it.
- Q: What is the reference for "should be drawn"? → A: An independent list computed from the song and the proposal by
  plain geometry: every note (and every proposal mark) whose rectangle intersects the view on a visible layer. It is
  never taken from the renderer's own index or culling.
- Q: Does the 33 ms target fail the check? → A: No, as in MG-1296: the target comparison is printed ("met"/"missed")
  and enforced only when asked for in an optimized build. The CTest verdict covers presence and the plant detection.
- Q: How is the plant made? → A: A planted renderer, built only in the test, whose culling keeps only notes and marks
  whose start lies inside the view's tick range (frames get faster). The check must fail on it and name at least one
  dropped crossing note.

### Session 2026-12-22 (clarify pass)

- Q: Do the planted sustained notes change the shared stress fixture? → A: No. They are added to a copy of the
  notes100k song inside the bench; the notes100k case and its fingerprint (MG-543) stay unchanged.
- Q: How is a proposal mark counted as drawn? → A: By note id and place: a mark is drawn when the overlay layer holds a
  rectangle with that note id intersecting the view at the mark's place (old place for removed, new place for added,
  both places for changed, each counted separately).
- Q: Can the check run in an ordinary CTest run without a reference host? → A: Yes; it runs serially (frame times are
  measured) with a 900-second limit, and only the presence and plant verdicts decide pass or fail.
- Q: Are notes off screen vertically (pitch above or below the view) part of the crossing check? → A: No; only time
  (left edge) crossings, as the acceptance item names; the whole-song and window views show all 128 pitch rows, so no
  pitch is off screen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The proposal frame on the large song is timed (Priority: P1)

The operator runs the bench on the 100,000-note song with a 3,000-change proposal drawn as hatching and reads the frame
times with the overlay present beside the times without it.

**Why this priority**: the acceptance item asks for the time with hatching present.

**Independent Test**: one run of the bench on the planted song and proposal prints both rows.

**Acceptance Scenarios**:

1. **Given** the planted song and proposal, **When** the bench runs, **Then** it prints one row with the overlay and one
   without, each with cold, p50, p95, max, the number of warm frames (20) and the 33 ms comparison.
2. **Given** the row with the overlay, **Then** the frame drew at least one hatched mark of each kind (added, removed,
   changed) and its frame count is the same as the row without.

---

### User Story 2 - Notes and marks that start off screen are still drawn (Priority: P1)

**Why this priority**: the acceptance item's overlap check; a sustained note missing from the view misleads the
musician about what is sounding.

**Independent Test**: for the whole-song view and the 16 scrolled windows, compare the drawn notes and marks with the
independent geometric list.

**Acceptance Scenarios**:

1. **Given** each checked view, **When** it is drawn by the product renderer with the overlay, **Then** every note and
   every proposal mark of the reference list is drawn (none missing).
2. **Given** each scrolled window, **Then** the reference list holds at least one note whose onset is before the left
   edge (the window really tests crossing notes), and those notes are drawn.
3. **Given** a planted renderer whose culling keeps only notes and marks that start inside the view, **When** the check
   runs, **Then** it fails and names at least one dropped crossing note (track, note id, start, end) and the window.

### Edge Cases

- A note that ends exactly at the left edge does not overlap the view and is not expected (end is exclusive).
- A note that starts exactly at the right edge does not overlap and is not expected.
- Hidden layers: notes and marks on hidden layers are not expected (the overlay already skips them).
- A removed note's mark is drawn at its old place, a changed note's at both places; each place is checked on its own.
- A window wider than the song's end: the part after the end has no notes; the check still runs.
- The overlay adds no hit-test targets; click identity stays MG-1296's check and is not repeated here.
- The shared notes100k fixture is never changed; planted sustained notes live in a copy (fingerprint unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bench MUST time whole-song frames of the 100,000-note stress song plus its 16 planted sustained notes, with the planted proposal overlay
  present, and the same frames without it, reporting cold, p50, p95, max, warm-frame count and the 33 ms comparison for
  each.
- **FR-002**: The bench MUST check, for the whole-song view and 16 scrolled windows, that every note and proposal mark
  whose rectangle intersects the view on a visible layer is drawn, against a reference computed independently of the
  renderer's index or culling.
- **FR-003**: Each scrolled window MUST contain at least one expected note whose onset is before its left edge; a window
  without one is a bench error (`bench.no_crossing_note`), not a pass.
- **FR-004**: A missing note or mark MUST fail the check with `bench.missing_crossing` (onset before the view) or
  `bench.missing_note` (onset inside), naming up to 10 examples.
- **FR-005**: A planted renderer that culls by start alone MUST make the check fail with `bench.missing_crossing`.
- **FR-006**: The 33 ms comparison MUST be printed and enforced only when asked for in an optimized build (MG-1296 rule).
- **FR-007**: The bench MUST be toolkit-free and send nothing: no provider, no network, no file outside the test's
  output; it MUST leave the product renderer's output for ordinary views unchanged.
- **FR-008**: The check MUST be registered as `backlog.cap_0041.ac01_whole_song_hatching_crossing_notes`.

### Key Entities

- **Checked view**: the whole-song view or one of 16 scrolled windows (size 1,600 x 512).
- **Reference list**: notes and proposal marks expected in a view, by geometry only.
- **Frame row**: timing figures of one scene with or without the overlay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both timing rows are printed for the 100,000-note song with 20 warm frames each.
- **SC-002**: The product renderer draws 100% of the reference notes and marks in all 17 views.
- **SC-003**: Every scrolled window holds at least one crossing note.
- **SC-004**: The planted start-only culling fails the check in 100% of runs.

## Assumptions

- The MG-1296 bench, the stress catalog (MG-543) and the proposal overlay (MG-406) are passed and stable.
- The studio window's own drawing path (Qt) is not timed here; a window-path bench would be a GUI split with its own id.
- This is a measurement guard, not a speed-up: no product drawing code is changed unless the check finds a real miss.

## Dependencies

- MG-1296 whole-song bench, MG-543 stress fixtures, MG-406 proposal overlay, MG-430 interval index, MG-551 performance
  gate (nearest).
