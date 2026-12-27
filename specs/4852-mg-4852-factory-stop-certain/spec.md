# Feature Specification: Stop, Pause and Resume in the factory windows are certain

**Feature Branch**: `feat/mg-4852-4850-factory-window` (MG-4852)

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "In the studio's factory windows Stop, Pause and Resume are certain: Stop and Pause also live in memory and are checked directly before each send, so a flag file that can't be written never lets a song go out; the window says 'Stop asked' or why it failed; Resume names a flag that could not be removed and does not start; closing either factory window stops the run, and only sends already started finish. A flag file that can't be examined still counts as present." Evidence: sweep X, finding X-2 (read, not reproduced).

## Clarifications

### Session 2026-12-25

Answered by the builder with documented defaults (reversible; no question to the owner).

- Q: Does Start on the Run page go on past a Stop whose mark could not be written? → A: No. Only Continue ends a Stop or a Pause, as
  with a written mark (FR-011).
- Q: How does a report tell a Stop held in memory from one held by the mark? → A: By its own reason code, `factory.stop_asked` or
  `factory.pause_asked`; a written mark keeps today's codes (FR-012).
- Q: How long does a Stop or Pause without a mark hold? → A: For its run folder, as long as the studio runs: another folder in between,
  another spelling of the same path or the other factory window changes nothing (FR-011).
- Q: What ends a Stop in the batch window? → A: Resume, as Continue does on the Run page. It ends the Stop and sends only songs never
  tried; a pilot that waits for Release waits again (FR-005, FR-011).
- Q: What does Close, X or Esc do during a run? → A: It asks; that is MG-4850, User Story 4, which joins together with this feature. This feature
  covers the end of the window itself (FR-006).
- Q: Is a Stop seen while the studio still checks Claude Code for a song that is already on record? → A: Yes. It is looked at once more
  right before Claude Code starts; nothing is sent for this song. It is recorded as refused, and only a rerun makes it (FR-002, FR-013).
  The same for a Pause (MG-4562 FR-009, joined 2026-12-27: one last look for every reason to end a batch).
- Q: Where does the person make such a song? → A: On the Run page of the Song factory, with Rerun this cell. The batch window says how many
  songs it held this way (up to 8), that Resume doesn't make them, and this way (FR-013).

## User Scenarios & Testing *(mandatory)*

The factory windows are the batch window ("Make a batch of songs") and the Run page of the Song factory. A batch makes several
songs at once, so "songs already started" can be more than one (at most the number shown in the plan).

### User Story 1 - Stop and Pause hold, whatever the disk does (Priority: P1)

A person sees that a paid batch goes wrong and presses Stop. No further song is sent, even when the run folder refuses the stop
mark, and the window says so at once.

**Why this priority**: every further song costs allowance or money, up to the whole approved plan.

**Independent Test**: a stand-in batch with one song in flight and a run folder that refuses the stop mark: press Stop, let the
song finish, count the songs sent.

**Acceptance Scenarios**:

1. **Given** a running batch whose stop mark can't be written, **When** the person presses Stop, **Then** the window says that Stop
   was asked and why the mark could not be written, only the songs already started finish, and no further song is sent.
2. **Given** the same with Pause, **When** the person presses Pause, **Then** the same holds and the batch ends paused.
3. **Given** a running batch on a working disk, **When** the person presses Stop or Pause, **Then** the window says "Stop asked" or
   "Pause asked" at once, before the songs in flight end.
4. **Given** the person presses Stop while the usage figures for the next song are being read, **When** the reading ends, **Then**
   that next song is not sent.
5. **Given** a song on record whose Claude Code has not started yet, **When** the person presses Stop, or the stop mark is written,
   **Then** Claude Code doesn't start for it, the song says that nothing was sent, and no other song is tried.
6. **Given** 8 songs that were held at that moment, **When** the batch has stopped, **Then** the window says that nothing was sent for these
   8, that Resume doesn't make them, and that one is made with Continue and Rerun this cell on the Run page; done there, that song alone is
   sent once.

---

### User Story 2 - Resume never pretends (Priority: P2)

A person presses Resume. Either the batch goes on, or the window names the mark that could not be removed and the batch stays held.

**Why this priority**: a silent Resume leaves the person waiting for songs that never come.

**Independent Test**: a paused batch whose pause mark can't be removed: press Resume, read the window, then free the mark and press
Resume again.

**Acceptance Scenarios**:

1. **Given** a paused batch whose pause mark can't be removed, **When** the person presses Resume, **Then** the window names the
   mark with its full path and the reason, the batch stays paused, and nothing is sent.
2. **Given** a stopped batch, **When** the person presses Resume, **Then** the Stop ends, the songs not yet tried are sent once each, and a
   pilot that waits for Release waits for it again without a send.
3. **Given** the mark can be removed again, **When** the person presses Resume, **Then** the songs not yet tried are sent, each once.
4. **Given** a resumed, running batch, **When** the person looks at the button, **Then** it reads Pause and pauses the batch.

---

### User Story 3 - Closing a factory window stops its run (Priority: P2)

When a factory window goes away while its batch runs, the run ends after the songs already started.

**Why this priority**: today the window's end depends on the same mark; without it the program waits while further songs are sent.

**Independent Test**: for each window, end the window while one song is in flight and the stop mark can't be written; count the sends.

**Acceptance Scenarios**:

1. **Given** the batch window with a running batch and a blocked stop mark, **When** the window is destroyed, **Then** only the songs
   already started finish.
2. **Given** the Run page in the same state, **When** the page is destroyed, **Then** the same holds.
3. **Given** the person chose another run folder on the Run page while a run goes, **When** the person presses Stop, **Then** the
   running batch stops, not the other folder's.
4. **Given** a Stop on the Run page whose mark was refused, **When** the person uses another folder, comes back, also by another spelling
   of the path, and presses Start, **Then** nothing is sent and the run ends as stopped, until Continue.
5. **Given** Stop and then Continue while songs are under way, **When** the person reads the page, **Then** it doesn't claim that the run
   has ended.
6. **Given** a Stop whose mark was refused, **When** the studio is killed and started again, **Then** nothing is sent.

### Edge Cases

- A mark whose presence can't be examined counts as present: the batch is held, as today.
- Stop is pressed while no song is in flight (paused or waiting for Release): the batch is stopped at once and says so; Release is
  off until the person presses Resume.
- Stop and Pause are both asked: Stop wins, in the state and in the code, also when a Pause or a usage limit had already ended the round.
- The run folder itself is gone (an unplugged drive): the mark is named with its path, and the Stop holds when the folder is back.
- A wait for a usage reset ends on the same marks and requests as the start of a song, a mark that can't be examined included.
- The mark was written although the disk reported a late error: the mark counts as set.
- The person presses Stop twice: the second press changes nothing and says the same.
- The studio ends after a Stop whose mark could not be written: nothing is sent at the next start either, because a batch never goes
  on by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Stop and Pause in both factory windows MUST hold the running batch from the moment they are pressed, whether or not the
  mark in the run folder could be written.
- **FR-002**: The batch MUST look at Stop and Pause directly before it starts each song, after every other check of that song,
  the usage reading included. Both MUST be looked at once more after the check of Claude Code, right before Claude Code starts.
- **FR-003**: Each window MUST say at once that Stop or Pause was asked, how many songs already started it waits for, and that these can still cost; the number follows the songs as they end. When the mark could not
  be written it MUST also name the mark's full path and the reason, and say that another program would not see the request.
- **FR-004**: The final message of the batch MUST keep the reason of FR-003.
- **FR-005**: Removing a mark MUST report a failure. Resume (batch window), Continue (Run page) and the `factory resume` command
  MUST name the mark that stays and MUST NOT say that the batch goes on.
- **FR-006**: The destruction of either window during a run MUST stop the run by FR-001 and wait only for songs already started.
- **FR-007**: A mark whose presence can't be examined MUST still count as present.
- **FR-008**: Stop, Pause and Continue on the Run page MUST act on the folder of the running batch while one runs.
- **FR-009**: While a resumed batch runs, the Pause button MUST read and act as Pause.
- **FR-010**: Nothing in this feature MUST send a song again, change a plan, a consent or a record of a song.
- **FR-011**: A Stop or Pause asked in a factory window MUST hold every later start from either factory window for the same folder, Start
  and Rerun included, as long as the studio runs, until the person presses Resume or Continue, which end both.
- **FR-012**: A batch held only by the request in the window MUST end with `factory.stop_asked` or `factory.pause_asked`; a batch held by
  a mark keeps `factory.stop_file` and `factory.pause_file`.
- **FR-013**: A song held at the last look of FR-002 MUST be recorded as refused with `factory.run_stopping` (MG-4562) and the words that nothing was
  sent; the batch ends with the code of FR-012. It MUST NOT cause a usage reading, and MUST be made only by a rerun that the person asks for. The
  batch window MUST say how many songs were held this way and where the rerun is, and that way MUST work for its batch: the
  Run page reads the usage before every send of a batch that the batch window planned, as that window does.

### Key Entities

- **Stop or pause request**: asked by the person in a window; belongs to the run folder and lives as long as the studio, until the person
  resumes.
- **Mark**: the STOP or PAUSE file in the run folder; also seen by other programs and after a restart.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a blocked mark, 0 further songs are sent after Stop or Pause in either window.
- **SC-002**: The answer to a press is on screen before the song in flight ends, in every case.
- **SC-003**: 100% of the failed marks (write or removal) are named with their full path.
- **SC-004**: The end of either window during a run starts 0 further songs.

## Assumptions

- "At most the one song in flight" in the assignment means the songs already started; the batch makes up to 8 at once.
- A song counts as started when its attempt is recorded, so the number in the window can include a song that the last look still
  holds. Stop never ends a song whose Claude Code has started, because that song may already be paid for.
- A Pause between the record and the start of Claude Code lets this song go, so that a Pause leaves no song that needs a rerun.
- The questions of the Run page and the batch window on closing, and a hidden, still running batch, belong to MG-4850, User Story 4, which
  joins together with this feature.
- The other question boxes of the studio belong to MG-4864.
- The command line's own batch, in another program, sees only the marks, as today.
- Wording is a default for the owner to change.
