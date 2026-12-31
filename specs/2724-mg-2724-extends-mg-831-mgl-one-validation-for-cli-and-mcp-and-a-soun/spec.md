# Feature Specification: the adherence report shows whether a PICKUP sounds (MG-2724, extends MG-831)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2724 (R8-451), a rule-8 addition to the passed MG-831 (one validation for CLI and MCP, and a
sounding PICKUP). AC-1: adherence output comparing the requested pickup with the realised and the played note for any
plan, the residual after MG-831 (test `backlog.r8_451.ac01`; drafted as "check pickup note land before downbeat @
cli-adherence-output"). AC-2: assert that `lint.theme.bar_sum` is absent (covered, P-E-0051). AC-3: assert the hint text
for an unknown engine (covered, P-E-0053). AC-4: hints that contain statements start with MGL; oracle: none (P-E-0095).

## Context

MG-831 made a PICKUP sound for the guide's pickup example and added the warning `mgl.compile.pickup_empty` when nothing
plays in bar 0. For other plans and for delivered songs there is no report that says whether the pickup asked for in
the plan is the one the song has, and whether its first note really sounds before the first downbeat. The adherence
instrument (`midigenesis studio adherence`, MCP `evaluate.adherence` with a plan) already compares a song with its plan
field by field; it has no pickup field.

AC-2 is already checked on main: the check of the guide examples (`core.mgl_guide_examples_lint`) fails
on any finding of the guide examples other than its frozen list, and that list holds no `lint.theme.bar_sum` for the
pickup example; the current model reference must be lint-clean.

AC-3 is checked only indirectly today (the engine fix of `mgl.fix_preview` is built from the hint). This id adds a direct
assertion of the hint text. AC-4 has no oracle in the ledger; see Assumptions.

## Clarifications

### Session 2026-12-22

- Q: Which hints count as "hints containing statements" for AC-4? → A: The hints that tell the writer which header
  statement to write: those of `mgl.parse.missing_header` and of the version diagnostics of the header.
  Each must name the header exactly as `MGL 1`. A planted plan without a header and one with `MGL 2` make sure the
  check is never vacuous. This is the smallest testable reading; a wider reading needs a research or owner ruling.
- Q: Which unknown-engine hints are asserted? → A: Both forms: "did you mean bass_octave?" for a
  near name, and "list registered strategies with `midigenesis catalog`" for an engine with no near name.
- Q: In which unit are the pickup ticks given? → A: In the song's ticks (its PPQ), plus the requested length as the plan's
  fraction (for example "1/4").

### Session 2026-12-31 (before the build)

- Q: Where is the first downbeat of a song without a pickup bar? → A: At its start. Taking the end of its first bar would call any song
  "sounding before the downbeat". A song has a pickup bar when its first bar is shorter than its second one.
- Q: And a song of one bar, or one whose metre changes at bar 1? → A: The metre goes on behind the end of a song, so the only bar of a
  one-bar song isn't shorter than the next: no pickup bar. A song whose first bar is a full bar of a shorter metre (3/4, then 4/4 from bar
  1 on) can't be told from one with a pickup of three quarters, because a pickup is stored in the same way. It counts as a pickup bar.
- Q: The plan and the song count ticks with a different PPQ? → A: Every tick is in the song's PPQ; a length that is no whole number of
  the song's ticks is null, never rounded.
- Q: Does a drum note count? → A: Yes, and so does a note of a muted track: the report reads the written notes.
- Q: Does the MCP tool's schema name the part? → A: No. The schema leaves the report's object open, and a changed schema would change
  what every model is sent. The command's catalogue names it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether the pickup sounds (Priority: P1)

A musician's plan asks for PICKUP 1/4. After the song is made, the adherence report shows the requested pickup length,
the pickup the compiled plan has, the tick of the song's first note and the tick of its first downbeat, and whether the
first note sounds before the downbeat.

**Independent Test**: `backlog.r8_451.ac01` (planted plans and songs, offline).

**Acceptance Scenarios**:

1. **Given** a plan with PICKUP 1/4 whose melody starts with an upbeat, and the song compiled from it, **When** the
   adherence report is made, **Then** its pickup part gives requested 1/4 (480 ticks at 480 per quarter), realised 480,
   first note at tick 0, downbeat at 480, and `sounds_before_downbeat` true.
2. **Given** the same plan and a song whose first note is on the downbeat (the pickup bar silent), **When** the report is made,
   **Then** the part gives first note at 480 and `sounds_before_downbeat` false.
3. **Given** a plan without PICKUP, **When** the report is made, **Then** the report has no pickup part and is byte-identical to today's.
4. **Given** a plan with PICKUP and a song with no notes, **When** the report is made, **Then** the part gives no first note and `sounds_before_downbeat` false.
5. **Given** a plan with PICKUP and a song whose pickup bar is silent, **When** the report is made with and without the pickup part, **Then**
   the outcome, the failed fields and the baseline attainment are the same, the schema name stays `midigenesis.adherence_instrument/1`, and
   the part is the only difference (backlog.r8_451.ac01).
6. **Given** one plan and the song compiled from it, **When** the MCP tool makes the report and the core does, **Then** both give the same
   pickup part (backlog.r8_451.ac01); the command prints the same part (cli.r6_studio_adherence).

### User Story 2 - Hint tests that say what they guard (Priority: P2)

**Independent Test**: `backlog.r8_451.ac02` (runs the existing `core.mgl_guide_examples_lint` check), `backlog.r8_451.ac03`,
`backlog.r8_451.ac04`.

**Acceptance Scenarios**:

1. **Given** the guide's pickup example, **When** it is linted, **Then** no `lint.theme.bar_sum` is reported (existing
   check).
2. **Given** a plan with the engine `bass_octav`, **When** it is validated by the command line and by MCP, **Then** the
   hint of `mgl.sem.unknown_engine` is exactly "did you mean bass_octave?" in both.
3. **Given** a plan without a header and a plan with `MGL 2`, **When** each is validated by the command line and by MCP,
   **Then** the hint names the header exactly as `MGL 1`.
4. **Given** a plan whose engine name has no near registered name, **When** it is validated by the command line and by MCP, **Then** the
   hint is "list registered strategies with `midigenesis catalog`" in both outputs.

### Edge Cases

- A song without a pickup bar (first bar not shorter than the second), such as a MIDI file that starts with a full bar, has its first
  downbeat at tick 0: `sounds_before_downbeat` is false.
- The song's PPQ differs from the plan's: every tick is in the song's PPQ.
- A pickup at least as long as bar 1 is refused by the plan check today (`mgl.time.pickup_too_long`); the report never
  sees it.
- A change of metre at bar 1 to a shorter bar (4/4, then 3/4) makes no pickup bar: the downbeat stays at tick 0. A change to a longer bar
  (3/4, then 4/4) looks like a pickup bar and counts as one.
- A song of one bar has no pickup bar: its downbeat is at tick 0.
- The pickup part never changes the existing pass and fail lists of the report or the baseline attainment (MG-2632).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a plan with PICKUP, the adherence report MUST carry a pickup part: requested length (fraction and
  ticks), realised pickup ticks of the compiled plan, the song's first note tick (or none), the song's first downbeat
  tick (the end of its pickup bar; 0 when its first bar is not shorter than its second), the margin (downbeat minus first note) and `sounds_before_downbeat`, which is true only when a first note exists
  and its tick is less than the downbeat tick.
- **FR-002**: The pickup part MUST be left out for plans without PICKUP, and the report for those plans MUST be
  byte-identical to today's.
- **FR-003**: The pickup part MUST NOT be counted in the report's failed list, its `plan_vs_brief` and `score_vs_plan`
  parts or the baseline attainment; those keep their meaning.
- **FR-004**: The command line and the MCP tool MUST show the same pickup part (one report builder).
- **FR-008**: The report keeps its schema name `midigenesis.adherence_instrument/1`; the pickup part is optional, and every other field
  keeps its place and value.
- **FR-005**: A test MUST assert the exact hint text of `mgl.sem.unknown_engine` in both its forms (near name, no near
  name), in the command line and MCP outputs.
- **FR-006**: A test MUST assert that the hints of the header diagnostics (missing header, wrong version) name the header
  exactly as `MGL 1`, in the command line and MCP outputs (smallest reading of AC-4).
- **FR-007**: `backlog.r8_451.ac02` MUST run the existing guide example lint check; no new product behaviour.

### Key Entities

- **Pickup part**: requested (fraction, ticks), realised ticks, first note tick, downbeat tick, margin ticks,
  sounds_before_downbeat.

## Success Criteria *(mandatory)*

- **SC-001**: For 10 planted plan and song pairs (sounding pickup, silent pickup, no PICKUP, no notes, only a drum pickup, a song without a
  pickup bar, a song with another PPQ, a song of one bar, a change to a shorter and to a longer bar at bar 1) the pickup part
  equals the expected values exactly, and the no-PICKUP report equals today's byte for byte.
- **SC-002**: The existing adherence checks (`core.r6_adherence_planted`, `mcp.r6_evaluate_adherence`) and the baseline
  check pass unchanged.
- **SC-003**: The unknown-engine hint assertion and the `MGL 1` assertion pass on main and fail on the planted faults.

## Assumptions

- AC-4 ("hint containing statements start with MGL; oracle: none") is read as in Clarifications; the wider reading
  (every statement quoted in any hint is valid MGL) needs a research or owner ruling.
- "played note" means the earliest note start over every track of the song given to the report, drum tracks included
  (a drum pickup is a pickup); "realised" means the plan compiled with
  seed 1, as the instrument already does.

## Notes

- Seen while reading, not part of this id: the report's `score_vs_plan.metre` and the brief's meter item read the metre of bar 0, so a
  song made from a PICKUP plan fails the metre of its own plan (1/4 against 4/4). Drafted as an own ledger row,
  metre-of-a-song-with-a-pickup.

- Shared with MG-2348 (validate hints; same output, different diagnostics) and MG-668/MG-2632 (adherence report files).
- The adherence report is not read by the CHART; no metric registry row; no CHART change; no prompt change; no GUI part.
- Stored projects and songs are unchanged; the report is computed when asked.
- Size about 3 h (AC-1 about 2 h, AC-3/AC-4 tests about 1 h); no split needed.
