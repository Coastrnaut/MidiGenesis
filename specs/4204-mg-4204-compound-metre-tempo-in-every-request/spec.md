# Feature Specification: a song asked for in a compound metre plays at the asked speed

**Feature Branch**: `fix/compound-tempo`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4204: "A song asked for in 6/8, 9/8 or 12/8 plays at the asked speed". Research, 2026-12-22: 21 of 43
compound-metre songs of one 200-song set play at two thirds of the asked speed.

## The fault

A factory brief gives a felt tempo, the speed of the beat a listener taps. In 6/8, 9/8 and 12/8 that beat is a dotted
quarter, but the chart's TEMPO line counts plain quarters. A felt 88 must therefore be written as TEMPO 132. The product
has a sentence that gives this number. It reaches only the prompt sheets that have a place for the counted metre. The
two harness sheets (`funk-harness-used-001-200@1` and `industrial-harness-1212@1`) have no such place, and neither has
the short "Create a song from this brief" request. A request made from them says "Tempo: 88 bpm (felt)" and nothing
more. A model that copies the 88 writes a song at two thirds of the asked speed.

The brief itself is in every one of these requests, so the number belongs there. No prompt sheet has to change.

## Clarifications

### Session 2026-12-22

Answered by the author with documented defaults, under the project rule for reversible choices.

- Q: How does the remark know what was asked for? → A: From the request text itself: the `Tempo:` line directly followed
  by the `Metre:` line. Two such pairs with different values mean that the request isn't known.
- Q: Which file is the request when nothing is pinned? → A: `request.txt` in the folder of the reply, else `request.txt`
  one folder up when the reply lies in a folder named `attempt-…`. No other place is searched.
- Q: How can a reader of the record tell which request the remark speaks of? → A: The remark holds the request's
  sha256. A record without a remark names nothing new, so its bytes stay.
- Q: Sheets with a place for the counted metre already give the number. Do they get the new line too? → A: Yes. The line
  belongs to the brief, one brief has one text in every sheet, and both places give the same number.
- Q: Is a separate command needed to give an old pool the new text? → A: No. A seeded pool is made again with the same
  seed and an imported one is imported again, each into a new file. The songs asked for are the same; only the tempo line
  and the hashes differ.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Which scenario proves FR-008 (the note of `factory plan`)? → A: Given an old pool with two compound briefs, when a run is planned, then one line says that 2 briefs give only the felt tempo and how to get the new text, and the plan and the exit code are those without the line (US2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The request says which tempo number to write (Priority: P1)

A person makes a pool of briefs. One of them is in 12/8 at a felt 88. Whatever sheet the person sends it with, the
request names the number 132.

**Why this priority**: this is the fault. Without it half of these songs are too slow.

**Independent Test**: make a pool or a brief in 12/8, print its request with the funk harness sheet, and read the
tempo line.

**Acceptance Scenarios**:

1. **Given** a new brief in 12/8 at a felt 88, **When** its request is printed with `factory prompt --sheet
   funk-harness-used-001-200@1`, **Then** the request has the line `Tempo: 88 bpm (felt). Write TEMPO 132 (each beat is
   a dotted quarter: the felt 88 times 1.5)`.
2. **Given** a new brief in 6/8 at a felt 101, **When** its request is printed, **Then** the number is 152 (151.5
   rounded, halves up).
3. **Given** a new pool with a 12/8 brief, **When** a run is planned with the short create request or with a sheet,
   **Then** the planned request of that cell has the same line.

### User Story 2 - Everything already made keeps its bytes (Priority: P1)

A person has an approved plan over an older pool, or works in 4/4. Nothing changes for them.

**Why this priority**: a plan is approved for exact bytes. A program update must not make an approved plan
unusable, and must not send bytes nobody approved.

**Independent Test**: plan a run over a pool written before this change, approve it, run it with the mock route; and
compare the requests of 4/4 and 3/4 briefs with recorded hashes.

**Acceptance Scenarios**:

1. **Given** a brief in 4/4, 3/4, 5/4 or 7/8, **When** it is made and its request is printed, **Then** the brief and
   the request are byte for byte those of the version before this change.
2. **Given** a pool written before this change that holds a 12/8 brief, **When** its request is printed or planned,
   **Then** the bytes are the old ones, with the felt tempo only.
3. **Given** a plan over such a pool that was approved before this change, **When** it is run, **Then** it runs under
   that approval and sends the old bytes.
4. **Given** the same pool made again after this change, **When** a run is planned over it, **Then** the plan has
   another hash, and a run is refused until this new plan is approved.
5. **Given** an old pool with two compound briefs, **When** a run is planned, **Then** one line says that 2 briefs give
   only the felt tempo and how to get the new text, and the plan and the exit code are those without the line.

### User Story 3 - A song that still has the felt number gets a remark (Priority: P2)

A reply comes back in 12/8 with TEMPO 88 although 132 was meant. The person who posts it is told.

**Why this priority**: the request text lowers the number of slow songs but cannot rule them out, and songs from older
plans have the fault too.

**Independent Test**: post a 12/8 chart with TEMPO 88 beside its request and read the output.

**Acceptance Scenarios**:

1. **Given** a request in 12/8 at a felt 88 and a reply whose chart is in 12/8 with TEMPO 88, **When** the reply is
   posted, **Then** the output has a remark that names 88, 132 and 12/8, and the attempt record holds the same remark.
2. **Given** the same reply, **When** it is posted with and without its request, **Then** chart, MIDI, state, reasons
   and exit code are the same in both.
3. **Given** the same request and a chart with TEMPO 132, **When** it is posted, **Then** there is no remark.
4. **Given** a 4/4 request at 88 and a chart with TEMPO 88, **When** it is posted, **Then** there is no remark.

### Edge Cases

- A reply that writes 12/8 music as 4/4 with triplets at TEMPO 88 plays at the asked speed: no remark.
- The song's TEMPO changes later in the song: only the first TEMPO is compared.
- The reply is posted without a request that can be read: no remark, and the output is the one of today.
- The request has no tempo line directly followed by a metre line, or has two such pairs with different values: treated
  as no known request, no remark.
- 9/8: the pool and brief commands refuse this metre today, with a message that lists the accepted ones, so no request
  in 9/8 is sent. The wording rule and the remark cover it all the same, so that nothing is missing when it is allowed.
- A pool file is edited by hand so that a 4/4 brief claims the new tempo text, or any brief claims an unknown one: the
  pool check refuses it and names the brief.
- A program from before this change reads a new pool with a compound brief: it refuses the pool because the hash
  differs. It never sends a half-understood request.
- A song archived before this change is proved again: its record has no remark and still compares equal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief made after this change (one brief, a seeded pool, an imported pool, a pool made in the studio
  window or by `factory ask`) whose metre is compound MUST carry tempo text version 2. Compound means eighths in a
  multiple of three from six up: 6/8, 9/8, 12/8.
- **FR-002**: The request text of a brief with tempo text version 2 MUST have, in place of the line `Tempo: N bpm
  (felt)`, the line `Tempo: N bpm (felt). Write TEMPO M (each beat is a dotted quarter: the felt N times 1.5)`, where M is
  N times 1.5 rounded to a whole number, halves up. No other line changes.
- **FR-003**: FR-002 MUST hold for every request built from a brief: every prompt sheet and the short create request,
  whether printed, planned, asked for with `factory ask` or shown in the studio window.
- **FR-004**: A brief whose metre isn't compound MUST carry no tempo text version. Its stored form, its hash and its
  requests MUST be byte for byte those of the version before this change.
- **FR-005**: A stored brief without a tempo text version MUST give the old text in every metre, now and later. The
  text follows from the stored brief, never from the version of the program.
- **FR-006**: The tempo text version MUST be part of the brief's hash and so of the pool's hash and the plan's hash. A
  plan over a pool with the new text therefore needs its own approval; an approval for another plan is refused as today.
- **FR-007**: The pool check MUST refuse a tempo text version other than 2, and version 2 on a metre that isn't
  compound, with the brief's number and the code `factory.pool_range`.
- **FR-008**: `factory plan` MUST say how many compound briefs of the pool have the old tempo text, and how to get the
  new one (make or import the pool again), when there is at least one. It changes nothing in the plan and the exit code.
- **FR-009**: Posting a reply MUST add a remark with the code `factory.tempo.felt` when all of these hold: the request
  is known, it asks for a compound metre, the chart builds, its first metre is compound, and its first TEMPO equals the
  felt number asked for. The remark names the felt number, the number expected, the metre and the sha256 of the
  request.
- **FR-010**: The remark MUST stay a remark: chart, MIDI, state, reasons, first-pass mark and exit code are those of the
  same post without a request. It is printed by `factory post`, and it is in the attempt record and in `--json`.
- **FR-011**: The request is taken from the pinned prompt (`--pin prompt=FILE`) when there is one, else from the
  `request.txt` in the reply's folder, else from `request.txt` one folder up when the reply's folder is named
  `attempt-…`. The first of these files that exists decides. When there is none, or when it can't be read, is larger than
  1 MiB or doesn't give exactly one asked tempo and metre, the request isn't known; that is no error.
- **FR-012**: An attempt record without a remark MUST have the same bytes as before this change. Proving an archived
  song again MUST compare against the remark it was archived with, so that songs from before this change still pass.
- **FR-013**: The regeneration of requests sent by the old harness (`factory prompt --x1-brief-sha256`) MUST keep giving
  the recorded bytes, for compound briefs too.
- **FR-014**: The bytes and hashes of all prompt sheets MUST stay as they are.
- **FR-015**: The documentation of the factory commands MUST describe the tempo line, the version in the brief, the
  note of `factory plan` and the remark of `factory post`.
- **FR-016**: No step of this feature contacts a model or provider, and nothing is sent again by itself.

### Key Entities

- **Brief**: one song request with its hash. New: an optional tempo text version, present only in a compound metre.
- **Remark**: a code, a message and the numbers it speaks of, in the attempt record. It never decides anything.

## Success Criteria *(mandatory)*

- **SC-001**: In a new pool of 200 funk briefs, every request in a compound metre names the tempo number to write, with
  each of the two harness sheets' texts and with the short create request (before: none of the harness or create requests).
- **SC-002**: For briefs in 4/4 and 3/4, 100 % of the requests have the hashes recorded before this change.
- **SC-003**: A plan approved over an old pool runs to the end with the mock route without a new approval; the same pool
  made again needs one.
- **SC-004**: Of four posted replies (12/8 with the felt number, 12/8 with the right number, 4/4 with triplets, 4/4
  asked and written), exactly the first gets the remark, and its MIDI file has the same hash as without the remark.

## Assumptions

- Ledger acceptance: AC-1 is covered by US1 and FR-001 to FR-003, AC-2 by US2 and FR-004, AC-3 by US3 and FR-009 to
  FR-012, AC-4 by US2 and FR-005 to FR-008.
- The sheets stay as they are: research sends one list of wording changes for one new sheet version, and this number
  doesn't wait for it.
- Sheets that have a place for the counted metre then name the number twice, both times the same. That is accepted.
- Whether the new line makes models write the right number is measured by research on the next paid set, not here.
- Free-text cell lists (`mg.factory.cells/1`) are the person's own words and stay as they are.
- Songs already made are not changed. Correcting their speed is a decision for the person who owns them.

## Out of Scope

- Allowing 9/8 as a metre of a brief.
- Any change of a prompt sheet, of the chart language or of the song requests outside the factory.
- Correcting a TEMPO in a reply.
