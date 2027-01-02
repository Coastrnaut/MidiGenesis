# Feature Specification: A reference melody given to the originality check can state its time grid (MG-4009)

**Feature Branch**: set by the lead
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4009: a reference given as a list of notes is always read on a grid of 480 ticks for each quarter, and the report doesn't
say so.

## What happens today

Read on the branch of MG-5009 (c05fc6c17b, on main 1c325d1420), not run:

- src/analysis/originality_screen.cpp:168 (`sourcePpq`) takes 480 for every reference without a song behind it. The report builder uses it for
  the exact run (:518) and for the question whether a reference is long enough to be compared (:644). `referenceSong` (:70, and its twin in
  detector_comparison.cpp:28) builds such a reference on the default grid, and so do the bars of its lines.
- The MCP tool `score.screen` (src/mcp/tools/inspection_tools.cpp:490-512, input form near :656) takes notes in ticks and has no field for
  the grid. Its description doesn't name 480.
- The overlap value compares ratios of lengths and doesn't depend on the grid. The exact shared run (:114-137) does: a melody copied
  in 960 ticks looks half as fast, the run isn't found, `run_hit` stays false, and a copied passage that is short against the whole
  melody can end as "clear". With all tracks read together the error goes both ways: 8 quarter notes in 96 ticks read as 1.6 beats and are
  missed, and 8 eighth notes in 960 ticks read as 8 beats and are a false hit.
- src/analysis/album/album_duplicates.cpp:109-112 gives the songs of an album without their grid as well. Two songs in 960 ticks are
  compared in the same wrong way in the values `a_vs_b` and `b_vs_a`. Its list `hit_tracks` (:120) reads only the overlap, so a pair can be
  a hit by the exact run and name no track.
- `studio screen` and the page "Originality" read song files with their own grid (src/workspace/screen_reference.cpp). They are right.

## Clarifications

### Session 2026-12-23

No person was asked; each answer is the careful default, chosen by the writer of this specification.

- Q: Must a reference state its grid from now on? → A: No. An older caller keeps working and gets today's result with a visible note.
- Q: Is the "assumed" note also written when the opened song itself is not in 480 ticks? → A: Yes, always when 480 was assumed. A guess
  from the grid of the opened song would be a second silent assumption.
- Q: Do the album reports of songs in other grids change? → A: Yes, only the values `a_vs_b` and `b_vs_a` of such songs; they were wrong.
  Stored reports stay.

### Session 2026-12-26

No person was asked. The answers follow research's reading of this specification.

- Q: In which modes must the grid be proven? → A: In Top line and in All tracks together, with a missed copy and with a false hit.
- Q: When do three grids give equal results? → A: Only when every start and length falls on a whole tick in each grid. Otherwise values are
  rounded and may differ.
- Q: What does the report say for a reference that an assistant gives as notes, when the tool builds a whole song from them? → A: Still
  "stated" or "assumed". "song" stands only for a reference that was read from a song file.
- Q: When is the grid checked? → A: Before anything is built from it, in every route.
- Q: Does the album report name a track that hit only by the exact run? → A: Yes, in `hit_tracks`. The values, thresholds and verdict stay.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The melody counts in its own grid (Priority: P1)

An assistant gives a melody in 960 ticks for each quarter and says so. A copied passage is found as if it were given in 480.

**Why this priority**: a missed copy is the one fault this check must not have.

**Independent Test**: one melody in three grids against the same song.

**Acceptance Scenarios**:

1. **Given** one melody in 480, 960 and 96 ticks, each with its grid, **When** it is screened, **Then** outcome, overlap, exact run in notes
   and beats, and the bars of the passage are the same, in Top line and in All tracks together.
2. **Given** two songs of an album in 960 ticks with a copied passage, **When** the album is checked for duplicates, **Then** the screen of
   the pair finds the passage as it does in 480 ticks, and `hit_tracks` names the track.
3. **Given** a reference of 8 eighth notes (4 beats) in 960 ticks that the song shares, **When** it is screened with all tracks together and its grid,
   **Then** it is no hit, because the passage is under 8 beats.

---

### User Story 2 - An assumed grid is named (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a reference without a grid, **When** it is screened, **Then** the result is that of today and the report says for this
   reference that 480 was assumed.
2. **Given** a reference with a grid or with its own song, **When** it is screened, **Then** the report names the grid and that it was
   stated or came from the song.

---

### User Story 3 - A wrong grid is refused (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a grid of 0, a negative one or one above 32767, **When** it is sent, **Then** the call is refused with the label of the
   reference, and nothing is screened.
2. **Given** a reference with its own song and a different stated grid, **When** it is screened, **Then** it is refused; an equal one is
   accepted.

### Edge Cases

- Ticks in the report stay in the grid of the reference, as it was given.
- The content version of a reference without a stated version is made from the numbers as given, as today. It differs between grids.
- Starts and lengths that don't fall on a whole tick of 480 (for example thirds of a beat in 1000 ticks) are rounded to the nearest tick, as today
  for songs. Two grids can then give different runs.
- Several references may have different grids in one call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every reference given as notes MUST be able to state its ticks for each quarter, a whole number from 1 to 32767.
- **FR-002**: The stated grid MUST be used for the exact run, for the bars of the passage and wherever the reference is read as a whole
  song.
- **FR-003**: Without a statement 480 MUST be used, as today, and the report MUST say for each such reference that it was assumed.
- **FR-004**: The report MUST give the grid of every reference and where it comes from: stated, assumed or the song. "The song" stands
  only for a reference that was read from a song file, also when a tool builds a whole song from given notes.
- **FR-005**: A grid outside the limits, or one that differs from the reference's own song, MUST be refused with the reference's label,
  before anything is built from it.
- **FR-006**: The input form of the tool MUST name the field and the assumed value. Its text and the tool's own sentence are approved by the owner
  (decision 505, T36). The public page that names this behaviour is docs/mcp/README.md, the row of `score.screen`; it changes with this feature.
- **FR-007**: The album duplicate check MUST give each song's own grid. Its `hit_tracks` MUST also name the tracks that hit only by the exact run.
- **FR-008**: Every other value of a report MUST be that of today for references in 480 ticks, except `hit_tracks` (FR-007). Thresholds MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The same melody in 3 grids gives the same outcome, overlap, run and bars; the test melody is a hit only by its exact run. This is run through
  the MCP tool in Top line, and in the core with all tracks together for the missed copy and for the false hit. Planted faults: the tool ignores a valid
  grid and passes 480 on; the whole-song reading keeps 480.
- **SC-002**: Without the field the report equals today's plus the grid with "assumed". Planted fault: the source of the grid left out.
- **SC-003**: 3 of 3 wrong grids and 1 of 1 contradicting grid are refused with the label. Planted fault: the check left out.
- **SC-004**: Two album songs in 960 ticks give the same screen as in 480, with the same named tracks. Planted faults: the album route without the
  grid; `hit_tracks` reads only the overlap.

## Assumptions

- The report keeps its schema name; the two new keys are additions, as with MG-3807.
- MG-5009 comes before this feature on the same branch: a grid also decides whether a reference is long enough to be compared.
- MG-4006 changes the verdict in the same album file and comes after this feature, because both change stored album output. FR-007 can change `a_vs_b` and `b_vs_a` only for albums
  whose songs are not in 480 ticks.
