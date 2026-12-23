# Feature Specification: Every reply names the engine that played (MG-4274)

**Feature Branch**: `feat/mg-4274-engine-that-played`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4274. When an engine cannot write a part in a section, for example because the part's range is narrower than an
octave, the program lets another engine write it, or leaves the section silent, and gives a warning. Many callers read only errors. The
person then gets a success message with the name of an engine that never played, and in a search a candidate can win under that name.

Words used here: the **asked** engine is the one named by the plan, the request or the edit. The engine that **played** is the one that wrote
the notes. A **swap** is one part in one section where the two differ, or where nobody could write it and it is silent.

## Clarifications

### Session 2026-12-23

The first four answers are the careful and reversible default. The others are the ruling of the research session, passed on by the lead on
the same day; it replaces an earlier default, by which an answer without a swap had no new field at all.

- Q: Is the name of the asked engine replaced by the one that played? → A: No. Both are given. The asked engine is needed to repeat a version (FR-006).
- Q: Should a swapped version lose places in a comparison? → A: No. The order depends on the notes as before; only the names are made right (FR-011).
- Q: Which swaps does an edit report? → A: Those in the bars and parts it wrote. Older swaps were told by the call that made them (FR-004).
- Q: Does an answer without a swap carry an empty list? → A: No. The list is absent; the number of swaps says 0 (FR-010, FR-014).
- Q: How does a reader tell "no swap" from "not reported"? → A: Every answer that can report swaps gives their number, also when it is 0. Records
  and results that are pinned, frozen or read by a registered experiment do not get it; they are named one by one (FR-014, FR-015).
- Q: Does a saved song say from now on which engine played? → A: No. Its text about engines stays and means the asked engine; so its hash stays
  (FR-012). Where people read that text, the word "asked" is put right by MG-4278.
- Q: Which song does the answer to a whole-song draft describe, when the review rounds changed it? → A: The proposal, that is the version the
  person is asked to approve. A bar that a kept round wrote again counts as that round left it (FR-004).
- Q: A plan is played over a song with a locked part, and the engine that the plan asks for cannot write that part. Is this a swap? → A: No. The
  notes of a locked part stay, so no other engine wrote anything there. No entry, no warning, and the number does not count it (FR-002).
- Q: May routes differ in what they tell? → A: No. A command and a tool give the same content, and several songs give a list for each song (FR-016).
- Q: "Results without a swap stay the same": does the new number break this? → A: No, it is the one exception, named wherever the sentence stands:
  "apart from `engine_swap_count`" (ruling of the research session, 2026-12-23; FR-010, SC-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tool call says which engine played (Priority: P1)

An AI assistant works on a song through the musical tools. It gives the bass to a walking-bass engine in a range of seven semitones. The
answer says success, and the assistant tells its person that the bass walks. It does not: another engine wrote a fixed pattern.

**Why this priority**: every AI assistant works through these answers, and has no other way to notice.

**Independent Test**: make a song with such a part through the tool calls and read the answers.

**Acceptance Scenarios**:

1. **Given** a plan whose bass asks for a walking bass in a range of seven semitones, **When** it is opened, made into a song or compiled
   through a tool, **Then** the answer lists one swap for each section, with the part, the section and its bars, the asked engine, the
   engine that played and the reason.
2. **Given** an open song, **When** an edit gives a part an engine that cannot write it and writes a section again, **Then** the answer of the
   preview, of the applied edit and of the stored candidate lists that section's swap, and no swap of a part or section it did not write.
3. **Given** a range of one single pitch, so that no engine can write the part, **When** the plan is compiled, **Then** the swap says that the
   section is silent and names no engine as the one that played.
4. **Given** a part whose engine can write it, **When** the same calls are made, **Then** the answers are byte for byte the ones of before,
   apart from `engine_swap_count`, which is 0.
5. **Given** one song with a swap in one of its two sections and one song without a swap, **When** both are made and saved, **Then** the answer
   for the first names exactly that section and both engines, the answer for the second says 0, and both saved songs have the hash they had
   before this feature.
6. **Given** a preset whose piano engine needs four bars and a form with a last section of two bars, **When** an assistant asks for a whole
   song as a draft (`song.compose_draft`), **Then** the answer names that section of the piano with both engines; **and when** the form has
   sections of eight bars, it says 0. This happens with today's presets (research.md, decision 8); both drafts have the content they had before.

---

### User Story 2 - The best of several versions wins under its true name (Priority: P1)

A person lets the program make several versions, by best of n or by a search over engines, and keeps the best one. They want to know
which engine made it.

**Why this priority**: the result of a comparison is a statement about engines; with a hidden swap it is a wrong statement.

**Independent Test**: run a comparison in which one of the engines cannot write the part, and read the record of each version.

**Acceptance Scenarios**:

1. **Given** a best of n over a plan with a part that is swapped, **When** it ends, **Then** each version's record lists its swaps, and the
   result lists the swaps of the winner.
2. **Given** a search between two engines of which one cannot write the part, **When** a version with that engine is listed or kept, **Then**
   the entry of that part names the engine that played beside the asked one.
3. **Given** an evolution over a request with a swapped part, **When** the best song is given, **Then** its swaps come with it: those of the
   sections it took from each parent, and none for a section that was written again since by the named engine.
4. **Given** the same comparisons without a swap, **When** they run, **Then** the order of the versions is the one of before, and
   everything is byte for byte the same apart from `engine_swap_count`, which is 0 for each version of best of n and of the search.

---

### User Story 3 - The song generator's own report is right (Priority: P2)

A program that makes a song from a request reads the generator's report to see which engine made each track.

**Why this priority**: other parts of the program build on this report; a person sees it only through them.

**Independent Test**: make a song from a request that asks for a bass engine that needs five bars, with sections of four and two bars.

**Acceptance Scenarios**:

1. **Given** that request, **When** the song is made, **Then** the report's engine for the bass is the one that played.
2. **Given** a track in which the asked engine played some sections and another one played others, **When** the song is made, **Then** the
   report names both, in the order in which they first play.
3. **Given** a request without a swap, **When** the song is made, **Then** the report and the song are byte for byte the ones of before.

### Edge Cases

- A part is swapped in some sections only: only these are listed.
- A locked part keeps its notes: it is not listed, whatever its engine could do. When only single notes of a part are locked, the rest of the part
  is written, so its swaps are listed.
- The same section is written twice in one edit: the last writing counts, so a swap that was repaired is not listed.
- An edit is refused: it changed nothing, so no swap is listed.
- Two sections have the same name: the bars tell them apart.
- An edit writes only a few bars of a section: the swap names the bars that were written.
- The benchmark arms that already turn the replacement off stay as they are; there an engine that cannot write its part is an error.
- A search meets the same swap in many versions: each version lists its own.
- A song has more than 200 swaps: a tool lists the first 200, and the number says how many there are. Commands and records list all.
- Nobody looked for swaps, because an edit was refused or a version was not made: no number is given. An autonomous run that did another kind
  of work than best of n gives the list when there is a swap, but never the number, because a registered experiment (E29) records that answer
  (MG-4262); there an absent list means none. The number 0 is a statement and is never given without a look.
- The status of a best of n that ran before this feature: its record has no number, and none is invented.
- A search lists many versions with many swapped sections, more than 200 swaps together: each version then names each engine that played
  once, with the number of its swaps, so that the answer does not grow beyond its limit. A kept version still lists all of its own.
- The same edit is previewed and then applied: both list the same swaps.
- A review round of a whole-song draft writes a few bars of a swapped section again. When the same engine stands in again for the same reason,
  there is still one entry for the section.
- A part of a whole-song draft was not written, or was written by a language model: no engine played there, so it is not in the list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One shared list MUST be made from the warnings of the plan compiler and of the song generator. Every place of this feature uses
  it, and the remaining callers (MG-4278) and the album and auto messages (MG-4262) can use it without changing it.
- **FR-002**: An entry MUST name the part, the section, its first and last bar (counted from 1), the asked engine, the engine that played, the
  reason, and one plain sentence that says all this. When nobody could write the section, the entry says it is silent and names no player.
  A locked part MUST have no entry and no place in the number, because its notes stay.
- **FR-003**: These tools MUST give the list, as `engine_swaps`, in their answer: opening a project from a plan, making, revising and
  committing a song, creating a candidate, previewing and applying an edit, applying an engine, applying a rhythm, compiling a plan (in a
  session and as text), making a whole song as a draft, and the search.
- **FR-004**: An answer to an edit MUST list only swaps in the bars and parts that this edit wrote. An answer that makes or compiles a whole
  song lists all swaps of that song. Committing a song repeats the list of the proposal it commits. The answer to a whole-song draft
  lists the swaps of the version it proposes, after the review rounds that were kept.
- **FR-005**: Best of n MUST write each version's swaps in that version's record, and the winner's swaps in the result.
- **FR-006**: The search MUST name, for each part of each accepted version, the engine that played when it is not the asked one, and MUST give
  the swaps of every version it keeps. The asked engine stays in the entry, because it is needed to repeat the version.
- **FR-007**: The batch and the evolution MUST keep the swaps with each song: from both parents of a crossing by section, and without those of a
  section that a change wrote again with the named engine. The stored result of a campaign gives the swaps of its best song.
- **FR-008**: The offline benchmark and the lab arm MUST give the swaps of each song they make in that song's result.
- **FR-009**: The song generator's report MUST name, for each track, the engine or engines that played.
- **FR-010**: Without a swap, every answer, record, report, song and file MUST be byte for byte the one of before, apart from
  `engine_swap_count` (FR-014): the list is absent.
- **FR-011**: Notes, scores and the order of versions MUST NOT change, with or without a swap.
- **FR-012**: A stored record or song MUST NOT be rewritten. What a new song stores about the asked engines stays as it is (see Assumptions).
- **FR-013**: The musical core MUST stay free of the user interface and of the network.
- **FR-014**: The tools of FR-003, for each version in the search, and best of n, for each version and for the winner, MUST give the number of swaps as
  `engine_swap_count`, also when it is 0, and only where the swaps were looked for.
- **FR-015**: These results MUST NOT get the number, because they are pinned, frozen or read by a registered experiment: the cells of the offline
  benchmark, the record of a campaign, the record of a staged campaign, and the result of the lab arm. There an absent list means "none". The same holds for the other kinds of `studio auto run`, for
  `studio auto album` and for `studio album add-track` (MG-4262, FR-009).
- **FR-016**: The same song MUST have the same swaps and the same number on every route. An answer about several songs gives them for each song.
- **FR-017**: The public page about engine limits (docs/guides/engines.md) MUST say where the list and the number are and what 0 means.

### Key Entities

- **Swap**: part, section, first and last bar, asked engine, engine that played (none when silent), reason code, sentence.
- **Version**: one candidate of a comparison, with its own list of swaps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every place in FR-003 and FR-005 to FR-009, a test makes a swap in the way a person would and finds the engine that played in
  the answer; each such test fails without this feature.
- **SC-002**: With no swap, all answers compared in the tests are equal byte for byte to those of the program before this feature, once
  `engine_swap_count` is taken out. No pinned hash of a song, a record or a report changes. Only the list of tool descriptions changes, because it now describes
  the new fields.
- **SC-003**: In a comparison where every version is swapped, 100% of the versions listed name the engine that played.
- **SC-004**: The notes of a swapped song are the same before and after this feature, and so is the hash of the saved song.
- **SC-005**: Every answer of FR-014 to a successful call says how many swaps there are; no answer says 0 when nobody looked.

## Assumptions

- A saved song keeps the names of the engines that were asked for (ruling of the research session, 2026-12-23). Changing this text would change
  the hash of saved songs with a swap.
- A swap is not an error. The program goes on, as today.
- Reopening an already saved song does not find old swaps again: they were told when the song was made.
- Not in this feature: the callers of MG-4278, among them the command `midigenesis_ws compose`, which makes the same draft as the tool; and
  the messages of MG-4262.
