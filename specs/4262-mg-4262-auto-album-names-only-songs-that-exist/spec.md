# Feature Specification: The automatic album names only songs that exist (MG-4262)

**Feature Branch**: `fix/mg-4262-4264-album-truth`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4262. `studio auto album` reports success for a song that was never made. When the text of one song does not compile,
the run ends with the outcome "satisfied", the album is saved with that song in it, and no message says that it is missing. In the same way a
part that is silent because no engine can write it is not mentioned when a song is added to an album or made automatically.

Words used here: a **song text** is the plan of one song, written in the program's music language (MGL). A text **compiles** when the program
can turn it into notes. A song is **made** when it was stored as a song of its own. A **compiler warning** is a message about a text that compiles,
but not as it was written, for example "no engine can write this part; it is silent".

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Is the whole run refused for one text with a mistake, or only that track left out? → A: The whole run, because the person can correct the text
  in a minute and nothing is lost (FR-002).
- Q: Which outcome does a run have that would be "satisfied" but misses a song? → A: A new one, `tracks_missing`. An outcome that names another
  reason for stopping stays (FR-006).
- Q: Does a run with a missing song fail as a command? → A: No. It ended, and the other songs are stored; as with every outcome other than
  "satisfied" the command succeeds and the outcome and a warning tell what happened (FR-006).
- Q: Does the reply leave the missing song out of its list of songs? → A: No, its place stays and is empty, because the lists of the reply are read
  by position (FR-005).
- Q: Are the warnings those of the text or those of the final song? → A: Those of the final song. A repair can remove a warning or bring a new one
  (FR-008).
- Q: Which places show an album run besides the reply of its command? → A: Two: the album loop panel of the app, which makes such a run itself, and
  `studio auto album-status`, which shows a stored one. Both tell the same as the command (FR-008).
- Q: Does the panel show the word `tracks_missing`? → A: No. A person reads words there, and the names of the tracks (FR-008).
- Q: Can a person bring about a missing song with `studio auto album`? → A: No. Every first run of a track uses a text that was compiled before with
  the same number for chance and the same settings, and a later repair that fails leaves the earlier song. The rule guards against a fault that is not
  known today, so it is tested on the run itself, on its stored record and on the places that show it (FR-006).
- Q: A repair writes some bars again; which warnings change? → A: Those that depend on the notes: a cadence that is not realised, a voicing without
  effect, notes between two degrees of a tuning. They are those of the repaired song. The others are about the text, which a repair leaves as it
  was (FR-008).
- Q: Do the panel and `studio auto album-status` give the number of swaps? → A: No, for the reason of the run itself: experiments record that answer
  (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song text with a mistake stops the album at the start (Priority: P1)

A person prepares an album of several songs and starts the automatic run. One text has a mistake. They want to hear about it at once, before
minutes of work, and they do not want an album with a hole in it.

**Why this priority**: today the reply says success. The person finds the missing song only when they open the album.

**Independent Test**: start the real command, offline, with two song texts of which one has a wrong chord, and read the reply and the workspace.

**Acceptance Scenarios**:

1. **Given** an album brief whose second text has a wrong chord, **When** the run is started, **Then** it is refused with an error that names the
   second track, the line of the mistake and the compiler's own message, and says that nothing was written.
2. **Given** the same brief, **When** the run was refused, **Then** the workspace is byte for byte the one of before.
3. **Given** a brief with mistakes in two texts, **When** the run is started, **Then** the error names both tracks.
4. **Given** the same brief in the app, **When** the album run is started there, **Then** it is refused with the same message.

---

### User Story 2 - A song that failed later is not in the album (Priority: P1)

A text compiled at the start, but the run of that track produced no song. The person wants to keep the other songs and to know which one is
missing.

**Why this priority**: a reply that names a song which does not exist is a false statement about finished work.

**Independent Test**: start an album run in which one track produces nothing, and read the result and the saved album.

**Acceptance Scenarios**:

1. **Given** an album run of two tracks in which the second produces nothing, **When** it ends, **Then** the outcome is `tracks_missing`, a
   message names the second track and the reason, and the result gives no song for it.
2. **Given** the same run, **When** the saved album is read, **Then** the first song is in it as before and the second track has no song.

---

### User Story 3 - A silent part is mentioned (Priority: P2)

A person adds a song text to an album, or lets the program make a song or an album from texts. One part has a range so narrow that no engine
can write it, so it is silent; or another engine wrote it. They want to read that in the reply.

**Why this priority**: the song exists, but it is not the one that was written down.

**Independent Test**: run the four commands with a text whose bass has a range of one pitch and read the replies.

**Acceptance Scenarios**:

1. **Given** a song text whose bass no engine can write, **When** it is added to an album with either of the two album commands, **Then** the
   reply carries the compiler's warning with the part's name.
2. **Given** the same text, **When** an automatic song run or an automatic album run uses it, **Then** the reply carries the warning, and for an
   album also the track's name.
3. **Given** a text in which one engine is replaced by another, **When** the same commands are used, **Then** the reply names the asked engine and
   the one that played.
4. **Given** texts that compile without a warning, **When** the same commands are used, **Then** the replies and the songs are byte for byte the
   ones of before, apart from the number of swaps, 0, where a reply gives it (FR-009).
5. **Given** an album whose second song has a silent or a replaced bass, **When** it is made in the album loop panel of the app, **Then** the panel
   names the track, the part, the asked engine and what became of it, and `studio auto album-status` gives the same for that run.
6. **Given** an album of good songs, **When** it is made in the panel, **Then** the panel shows no list of warnings and its closing sentence is the
   one of before.

### Edge Cases

- A text that is no music language at all, or names no part: refused like a text with a mistake. An empty text: the album brief itself is refused before the texts are compiled, with the name of the first such track; the command ends with the exit code for a file that can't be read (4, `studio.parse.album_brief`), and nothing is written.
- Every text has a mistake: all are named.
- No track of an album produced a song: the outcome is `tracks_missing`, every track is named, and the album has no songs.
- The run stopped for another reason (time, budget, a cancel) and a track is also missing: the reason of the stop stays as the outcome, and the
  missing track is named.
- The brief named an existing song for a track that then produced nothing: the album does not point to that old song.
- A repair during the run removed the part that gave the warning: the warning is not given, because the final song does not have it.
- A repair of some bars brings a new warning, for example a section that no longer ends on its goal: the new warning is given.
- A dry run with a text that has a mistake: refused in the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The automatic album MUST compile every song text before it starts the first track.
- **FR-002**: If one or more texts do not compile, the run MUST be refused. The error names every such track, with the line, the code and the
  message of the compiler, and says that nothing was written. The command fails with the exit code for input that is not valid.
  A text that names no part has no line; its code is `orch.auto.loop.no_part`.
- **FR-003**: A refused run MUST NOT write to the workspace, to the run record or to any other file, and MUST NOT contact a provider.
- **FR-004**: The check MUST hold for the command and for the album run in the app.
- **FR-005**: A track that produced no song MUST NOT have a song in the saved album or in the reply. Its place in the reply's list of songs stays,
  empty, so that the other places keep their numbers.
- **FR-006**: If a track produced no song, the outcome MUST NOT be "satisfied"; where it would have been, it is
  `tracks_missing`, and any other outcome stays. The command still succeeds. The reply names the track and the reason, as data and as a warning.
- **FR-007**: The songs of the other tracks MUST stay in the album.
- **FR-008**: The two commands that add a song to an album, the automatic song run and the automatic album run MUST pass on the compiler's
  warnings about the final song: after a repair of some bars, the warnings that depend on the notes are those of the repaired song. The album loop
  panel of the app MUST show the same warnings and name each missing track after its run, in a list that a screen reader reads under a name of its
  own, and in words instead of `tracks_missing`; `studio auto album-status` MUST give both as data for a stored run. When the panel cannot read the
  record of its run, it MUST say that something may be missing from the list.
- **FR-009**: When an engine was replaced, these four replies MUST also carry the shared list of swaps of MG-4274. This feature MUST NOT make a
  second list. A reply that looked for swaps MUST also give their number, `engine_swap_count`, also when it is 0, because without it "no swap" and
  "nobody looked" look the same. Left out are the replies that a registered experiment records: `studio album add-track` (E31, E32),
  `studio auto album` (E31, E32) and `studio auto run` with every arm except best of n (E29). `studio auto album-status` and the album loop panel
  show a run of `studio auto album`, so they give no number either.
- **FR-010**: Without a mistake, a missing song and a warning, every reply, song and file MUST be byte for byte the one of before, apart from the
  number of FR-009: the other new fields are absent.
- **FR-011**: The command page (`docs/cli/README.md`) MUST name the refusal, the new outcome and the new fields, and the generated command
  catalog MUST list them.

### Key Entities

- **Missing track**: number, id and title of the track, reason code, sentence.
- **Compiler warning**: code, line, sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested album runs, every song named in the reply and in the saved album exists.
- **SC-002**: A text with a mistake is reported before any song is made, and the workspace has the same bytes before and after.
- **SC-003**: Each of the four commands and the album loop panel report the silent part of the test text; the tests of the four commands fail on the
  program of before. Amended 2026-12-31 (ruling 591): the panel's test can't be shown red on it, because it uses a text function that came with
  this feature. Its fault is shown by the plants of T016 (panel-silent, panel-raw-word).
- **SC-004**: With good texts, the replies and songs compared in the tests are equal to those of before, apart from times, random identifiers
  and the number of FR-009.

## Assumptions

- Compiling every text costs well under a second for each song, which is small beside the run itself.
- A warning is not an error: the run goes on and succeeds, as today.
- Not in this feature: the other places that hide a replaced engine (MG-4274, MG-4278), and messages of other commands (MG-4264).
