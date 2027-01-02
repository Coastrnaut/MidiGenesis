# Feature Specification: beat-feel --regions and mgl compile tell the truth

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-4570. "beat-feel --regions reports swung=0 while its region lines say notes moved; mgl compile writes no file after a lint register error."

## The problem

`midigenesis beat-feel SONG --track LEAD --regions 1-2:0.66 --out NEW` prints `swung=0` in its first line and `16 moved` in its region line.
The first line counts only what `--swing` and the delay did. A note that was put back because it would have moved into locked bars is still
counted as moved, in both lines.

`midigenesis mgl compile` names an error of the plan and stops. It doesn't say that no file was written, so a person who finds an older file
under the `--out` name takes it for the new song.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: A region's notes were all put back. Done or not done? → A: Not done, with the reason; nothing in the file changed there.
- Q: Does the sentence also come when a wrong option ends `mgl compile`? → A: Yes; "every compile that ends without writing" (research, 2026-12-25).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The counts of beat-feel are true (Priority: P1)

A person swings some bars of a track and reads how many notes changed.

**Why this priority**: a wrong count makes the person doubt a right result, or trust a wrong one.

**Independent Test**: swing two of four bars of straight eighth notes; the first line, the region line and the stored notes agree.

**Acceptance Scenarios**:

1. **Given** four bars of straight eighth notes, **When** bars 1 and 2 are swung with `--regions`, **Then** the first line says `swung=8` and the region line `8 moved`.
2. **Given** a locked section that swung notes would enter, **When** the region before it is swung, **Then** notes put back count as unchanged in both lines.
3. **Given** a delay and `--swing` together, **When** the command runs, **Then** its counts are the same as before this feature.

### User Story 2 - A compile that writes nothing says so (Priority: P1)

A person compiles a plan with an error and reads on the screen that there is no new song file.

**Why this priority**: otherwise an older file is played as the new one.

**Independent Test**: compile the plan below twice, once with one anchor and once with both; read the messages and compare the file.

**Acceptance Scenarios**:

1. **Given** a plan with two anchors that no melody can join, **When** it is compiled, **Then** the error comes as before and is followed by "no file was written".
2. **Given** the same and an older file under the `--out` name, **When** it is compiled, **Then** the message adds that this is the older file, unchanged, and the file is byte for byte as before.
3. **Given** a plan without an error, or one whose bass engine has no room in its register and is replaced with a warning, **When** it is compiled, **Then** the sentence doesn't appear.

### Edge Cases

- All notes of a region are put back: the region line says `not done` and why.
- Writing itself fails: the message that already names the state of every file stands alone.
- A wrong option ends the command: the sentence comes there too.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `delayed`, `swung` and `unchanged` MUST count the notes whose stored start differs from the input because of the delay, because of `--swing` or `--regions`, and the rest. The three MUST add up to the notes of the track.
- **FR-002**: A note put back because of locked bars MUST count as unchanged, in the first line and in its region line.
- **FR-003**: `locked_kept` MUST include the locked notes that a region would have moved.
- **FR-004**: Every `mgl compile` that ends without writing MUST say "no file was written" on stderr; if the `--out` file exists, it MUST add that this is the older file, unchanged.
- **FR-005**: If writing fails, the message MUST name the state of the files, as it does today, without FR-004's sentence.
- **FR-006**: Exit codes, notes and written files of both commands MUST stay as they are.

### The plan that shows the fault

`TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN A { ANCHOR G4 AT BAR 1 LENGTH 1/4; ANCHOR C6 AT BAR 1 BEAT 2 LENGTH 1/4 } }`
in a plan with the chords Am, F, C, G, compiled with `midigenesis mgl compile PLAN --out OLD.mid`. The plan named first, `bass_octave` in
`REGISTER C2..E2`, ends with no error today: the engine is replaced, a warning says so and the song is written. The test uses it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested run, delayed + swung + unchanged equals the number of notes, and swung equals the sum of the region lines.
- **SC-002**: Every tested compile without a new file says so, and no tested compile with one does.

## Assumptions

- No risk area (decision 494): an ordinary test is enough. The ledger notes' planted faults are left out for that reason.
- The older `mgl render` and the other commands are not part of this feature.
