# Feature Specification: Plans and songs that are valid but empty are named, not counted as successes

**Feature Branch**: `feat/b1000-plan-honesty` (ledger id MG-1982)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1982: MGL plan and diagnostics (system: present), AC-1 to AC-7 of the ledger entry."

## Background

A plan can be correct MGL and still give a song with no notes: a plan with sections and chords but no track, or a plan
whose tracks play nothing. The program accepted two such plans from a local model with the result "ok". Nobody was told,
and each was counted like a real song. This feature names such results. It also answers six smaller questions an author
has about a plan: does a tuned drum clash with the bass, what became of each wish in the brief, what did a repair throw
away, what happened to the theme each time it is played, and which numbers in the plan can be changed without hearing a
difference.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Is a flagged plan refused? → A: No. It stays accepted and stored, with its flags. Nothing is thrown away.
- Q: Is the model asked again for a flagged plan? → A: No. The number of requests and the repair rule stay as they are.
  The flag is in the stored result, in the song context that every AI role is given, and in the AI tool answers.
- Q: Which flags count apart from successes? → A: Three: the song has no notes, a declared section has no notes, and every
  pitched track repeats one pitch class. They follow from the construction alone and need no taste. The drum and bass
  flag is a hint and does not change any count.
- Q: When has a section no notes? → A: When no note sounds in its bars. A note held over from the section before counts.
- Q: One pitch class: what about tracks with one note? → A: Every pitched track with notes must hold only one pitch class,
  and at least one track must repeat it. Drums are not looked at. Tracks may differ from each other.
- Q: Are a section's missing notes named when the song has none at all? → A: No. The one flag for the song says it.
- Q: Does a section that was left silent on purpose get the flag? → A: Yes. The program cannot know the purpose, and says
  only what is there.
- Q: Which drums are pitched? → A: Drum or percussion tracks that are not on the General MIDI drum channel, because there
  the note number is a sound, not a pitch.
- Q: What is a harmonic overlap? → A: The drum sounds together with a bass note and lies 0, 12, 19, 24, 28, 31, 34 or 36
  semitones from it: the unison and harmonics 2 to 8.
- Q: When is the length of the brief kept? → A: When the sections of the plan, at the tempo and metre of the brief, last within
  10 percent of the wished seconds. Bars cannot hit a number of seconds exactly.
- Q: How is a wish in free text checked? → A: It is not. It is listed as "not checked". Claiming more would be false.
- Q: Are the reports of old records changed? → A: No. New fields are written only when there is something to say, so
  records without flags keep their bytes, and records without the fields still read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An empty song is named (Priority: P1)

Somebody asks a model for a song. The plan is valid, but the song has no notes. The studio, the command line and the AI
tools say so with the reason, and a benchmark counts the result apart from its successes.

**Why this priority**: it happened twice, unseen.

**Independent Test**: CTest `mgl.flagged_without_notes`.

**Acceptance Scenarios**:

1. **Given** a plan with sections and chords and no track, **When** it is checked or compiled, **Then** it is accepted with
   the flag "no notes" and the reason "the plan has no track".
2. **Given** a plan with tracks that all stay silent, **When** it is checked or compiled, **Then** it is accepted with the
   same flag and the number of tracks in the reason.
3. **Given** a plan with one section in which nothing plays, **When** it is compiled, **Then** that section is named.
4. **Given** a plan in which every pitched track repeats one pitch class, **When** it is compiled, **Then** it is flagged.
5. **Given** an ordinary plan, **When** it is compiled, **Then** there is no flag.
6. **Given** a benchmark whose model returns a plan without notes, **When** the report is written, **Then** the cell is kept,
   carries the flag, and is counted as "flagged" and not as "ok".
7. **Given** a model's plan without notes in a song session, **When** the plan is stored and read again, **Then** the flag and
   its reason are stored with it and are part of the note the user sees.

---

### User Story 2 - A tuned drum on the bass note is named (Priority: P2)

**Why this priority**: an audible clash that is easy to find.

**Independent Test**: CTest `mgl.pitched_drum_bass_clash`.

**Acceptance Scenarios**:

1. **Given** a tom track tuned to the bass note or an octave above, sounding together with it, **When** the song is compiled,
   **Then** the overlap is flagged with bar, track and interval.
2. **Given** a tom a fourth away, or an ordinary drum kit, **When** the song is compiled, **Then** there is no such flag.

---

### User Story 3 - What became of each wish (Priority: P2)

**Why this priority**: a dropped wish is otherwise found only by listening.

**Independent Test**: CTest `ai.subtranslation_fidelity`.

**Acceptance Scenarios**:

1. **Given** a brief with key, tempo, metre, length, instruments, sections and a free text wish, **When** a model's plan is
   accepted, **Then** each is listed with the brief's value, the plan's value and the result.
2. **Given** a plan without one of the instruments, **When** it is accepted, **Then** that instrument is listed as "dropped".

---

### User Story 4 - What a repair threw away (Priority: P2)

**Why this priority**: a repair that deletes the difficult part looks like a success.

**Independent Test**: CTest `ai.repair_dropped_material`.

**Acceptance Scenarios**:

1. **Given** a refused first answer and an accepted second one, **When** the result is stored, **Then** it lists the checks that
   failed and every section, track, theme, phrase and harmony that was changed or dropped.
2. **Given** a first answer that could not even be read as MGL, **When** it was repaired, **Then** the list is made all the same.

---

### User Story 5 - What happened to the theme (Priority: P3)

**Why this priority**: it explains the song; nothing is wrong without it.

**Independent Test**: CTests `analysis.motif_operations` and `analysis.theme_recurrence_mgl`.

**Acceptance Scenarios**:

1. **Given** a theme with a development, **When** the plan is compiled, **Then** every time the theme is played is listed with
   track, section, bar and operation, for example "as written" or "inversion".
2. **Given** an MGL song whose plan plays its theme in two of two sections, **When** it is measured, **Then** the share of
   sections with the theme is 1, not 0 and not unknown.

---

### User Story 6 - Numbers that change nothing (Priority: P3)

**Why this priority**: it saves an author from turning a knob without effect.

**Independent Test**: CTest `mgl.identical_output_ranges`.

**Acceptance Scenarios**:

1. **Given** a plan with a value that lies in a range with the same notes, **When** the author asks for value ranges, **Then** the
   value is listed with the range.
2. **Given** a value whose neighbours give other notes, **When** the author asks, **Then** it is not listed.

### Edge Cases

- A plan without sections: no notes, so it is flagged with that reason.
- A song with drums only: no pitched track, so the one pitch class flag does not apply.
- Notes on a muted track count as notes; they are in the file.
- A plan that does not compile has diagnostics and no flags.
- More than 32 silent sections or 32 drum overlaps: the first 32 are listed, and the total is in the last message.
- A repair that only changes spaces or comments changes nothing and is not listed.
- A plan with many numbers: at most 40 are tried; the report says how many were left out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST flag a song with no notes, a declared section with no notes, and a song in which every pitched
  track repeats one pitch class, each with a code, the place and a reason in plain words.
- **FR-002**: A flagged plan or song MUST stay accepted, stored and exportable.
- **FR-003**: The flags MUST be shown to the user by `mgl validate`, `mgl compile`, `studio song create`, `studio song status` and
  the studio's song flow note, and to the AI by `mgl.validate`, `mgl.lint`, `mgl.compile_candidate`, `score.summary` and the song
  context of every AI role.
- **FR-004**: The comparative benchmark MUST keep a flagged cell, write its flags, count it as "flagged" apart from "ok", and
  name the number in the limitations. The paid-run client MUST write the flags of a plan and of a finished song, and its
  fullsong summary MUST count a flagged song apart from the qualified ones. Records without flags keep their bytes.
- **FR-005**: The tool descriptions and the command help MUST say that a missing flag is no proof of a good song.
- **FR-006**: A pitched drum that sounds together with a bass note at a unison, octave or harmonic of it MUST be flagged as a
  hint with bar, track and interval.
- **FR-007**: For a model's accepted plan the program MUST list each part of the brief with the brief's value, the plan's value
  and one of: kept, changed, dropped, brief used, not checked, default. Default means that nobody chose the value: a brief
  without a tempo, a metre or sections starts from the program's own (120, 4/4, intro, verse and chorus). The sentence "Brief and
  plan differ" MUST name only what the person chose, and MUST leave a changed tempo or metre to the sentence that offers the choice.
  That sentence MUST NOT call a value the brief's that nobody chose.
- **FR-008**: After a repair the stored result MUST list the failed checks and each changed, dropped or added statement.
- **FR-009**: A compile MUST list each time a theme or phrase is played with its operation.
- **FR-010**: `mgl validate --value-ranges` MUST list density, variation, energy, tension and engine values that lie in a range with
  identical notes, measured by compiling, with the range and the values tried.
- **FR-011**: Existing records without the new fields MUST still read, and records without flags MUST keep their bytes.
- **FR-013**: Names of sections and tracks in a flag MUST be at most 64 bytes, with control characters, line breaks and hidden
  direction marks escaped, because they may come from an imported file and reach the AI as data.
- **FR-012**: No additional request MUST be sent to any provider.

## Role prompts

`kRoleToolSetVersion` stays 2: it numbers the table of the roles (kinds, tools, their classes and where they are offered), and
that table did not change. The descriptions of some tools are longer and a role's context may hold `song_flags`, so the role
prompts from this merge on differ slightly from those of earlier runs with version 2.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 planted empty or single-pitch plans are flagged with the right reason, and 0 of the shipped model examples
  that have notes in every section are flagged.
- **SC-002**: In a benchmark of one good and one empty plan the counts are ok 1 and flagged 1.
- **SC-003**: 100% of the parts of a planted brief appear in the list, and the one left out of the plan is "dropped".
- **SC-004**: 100% of the statements removed by a planted repair are listed as dropped.

## Assumptions

- The flags make no claim about musical quality and do not catch all poor songs.
- The theme share measure itself was corrected earlier; here it gets a named test for MGL songs.
- All checks run on this computer. No provider is contacted.
