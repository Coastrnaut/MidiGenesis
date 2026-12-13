# Feature Specification: Every command that writes a song checks all locks before saving

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-13

**Status**: Draft

**Input**: A second reader found commands that change notes inside locked sections and that never look at region locks. The rule itself exists and the workspace uses it; some commands write songs without it. Lead, 2026-12-13: one shared check before any file or candidate is written, with a refusal that names track, bars and lock.

## The commands today

Read from the code at 43fe249cd.

| Command | Track | Note | Section | Region lock | This feature |
|---|---|---|---|---|---|
| `beat-feel` | refuses | keeps | keeps notes that start in it; not notes that sound into it or are moved into it | ignores | keeps all and says how many |
| `pipeline --project --out` | refuses | keeps | ignores | ignores | refuses |
| `mgl compile --base` | keeps | keeps | keeps its name and length, not its notes | ignores, and drops the lock | refuses |
| `mgl patch` | refuses | keeps | refuses for a region; `adjust_track` ignores it | ignores | refuses |
| MCP `candidate.create`, every `*.apply` tool, `evolve.search` | refuses | keeps | as `mgl patch` | ignores | refuses |
| MCP `mgl.compile_candidate`, `evolve.refine` | keeps or refuses | same | refuses | refuses | same refusal; the text names bars, and the key counts too |
| `shape` | ignores | ignores | ignores | ignores | listed only, done on the Mac |
| `restyle` | refuses | not read | refuses | ignores | listed only, done on the Mac |
| `harmonize` | not changed | not changed | keeps chords; its new track may sound in it | as section | listed only, done on the Mac |
| workspace and studio commands, MCP song tools | refuses | refuses | refuses | refuses | unchanged |

Not checked, on purpose: commands that make a new song (`generate`, `batch`, `campaign`, `recipes`, `preview`, `additive-compare`, `reproduce`, `song-from-source`), commands that write an unchanged song (`render`, `export`, `midi-export`, `lanes`, imports and conversions), and the lab commands that make damaged or control copies for experiments.

## Clarifications

### Session 2026-12-13

Questions 1 and 2 were answered by the lead; the others with documented, reversible defaults.

- Q: Does a command keep locked material or refuse? → A: If it can keep it and still do its job, it keeps it and says how much; otherwise it refuses and writes nothing. `beat-feel` keeps; the others refuse.
- Q: What happens to a change of a whole track that has a locked section in it? → A: It is refused. Half a track is never changed without a word.
- Q: Which exit code and which diagnostic code does a refusal have? → A: Exit code 5 (not valid), as a locked track has in these commands today, and the code `locks.refused`.
- Q: Does a lock removed by the change count? → A: Yes, for every kind. A command is no way to unlock something; a person unlocks in the studio or the workspace.
- Q: Do tempo, metre and key count? (asked by the lead after the first version) → A: Yes, in the bars of a locked section or region lock. One of the five commands, `mgl compile --base`, can give the song another key, so the shared check compares all three for all of them (see "Tempo, metre and key").
- Q: Does a pedal, controller, bend or program change just before locked bars count? (lead, after the second read) → A: Yes, by the same rule as the tempo: compared is the value in force when the locked bars begin, per track and controller. It still sounds in them.
- Q: What is in force when nothing was set? → A: The General MIDI start value where one is agreed (volume 100, pan 64, expression 127, modulation, pedals, bend and pressure 0) and the track's own instrument. So "set it back" works also when the song had no value. For any other controller, setting it at all counts as a change.
- Q: And on a track that is silent in the locked bars? → A: It does not count, since nothing of it is heard there.
- Q: What does `beat-feel` do when the region locks cannot be read? → A: It cannot know what to keep, so the shared check refuses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked part is never changed by a command (Priority: P1)

A musician locked the chorus of a song and works on with the commands.

**Why this priority**: a lock is a promise. Today a command can break it without a word.

**Independent Test**: one song with one lock of each kind; run each command so that it would touch the lock.

**Acceptance Scenarios**:

1. **Given** a song with a locked section, **When** `mgl patch` transposes a track that plays in it, **Then** the command refuses, names the track, the bars and the section, and neither the plan file nor the song file is written.
2. **Given** a song with a region lock, **When** `pipeline --project --out` writes notes there, **Then** it refuses, names the lock with its reason, and writes nothing.
3. **Given** a song with a locked section, **When** `pipeline` would add a new track that sounds in it, **Then** it refuses.
4. **Given** a song with a locked section, **When** `mgl compile --base` would write other notes there, **Then** it refuses and says what to do: unlock it, or leave it out of the change.
5. **Given** an assistant that asks an MCP tool to change a track with a locked section in it, **When** the tool runs, **Then** it refuses and stores no candidate.

### User Story 2 - A feel around the locked part (Priority: P1)

The musician gives one track a later beat and wants the locked bars to stay as they are.

**Why this priority**: `beat-feel` can do its work outside the locked bars, so a refusal would take away more than needed.

**Independent Test**: a track with notes before, in and after a locked section and a region lock.

**Acceptance Scenarios**:

1. **Given** a note that starts before a locked section and sounds into it, **When** the feel is applied, **Then** the note stays.
2. **Given** a note outside the locked bars that would move into them, **When** the feel is applied, **Then** it stays where it was, and the command says how many notes stayed for this reason.
3. **Given** a region lock on another track only, **When** the feel is applied, **Then** this track changes as if there were no lock.

### User Story 3 - Songs without locks are as before (Priority: P1)

**Why this priority**: most songs have no locks; nothing may change for them.

**Independent Test**: ten songs, each command, old and new program, files compared byte by byte.

**Acceptance Scenarios**:

1. **Given** a song without locks, **When** any of the commands writes it, **Then** the file is byte for byte the one from before.
2. **Given** a song with locks, **When** it is imported, converted or exported unchanged, **Then** nothing is refused.

### Edge Cases

- The stored region locks cannot be read: any change is refused, and the text says why.
- The change would drop or alter a lock itself: refused.
- Several locks are touched: the text names up to eight and then says how many more.
- The same plan is compiled again over a base with a locked section: it passes, since nothing in the locked bars differs.
- A dry run of `mgl patch` gives the same refusal as the real run.
- `pipeline` without `--out` writes nothing, so it only prints its result as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any file or candidate is written, `beat-feel`, `pipeline`, `mgl compile --base`, `mgl patch` and every MCP tool that stores a candidate MUST compare the result with the song they started from, under one shared rule for locked tracks, notes, chords, sections and region locks.
- **FR-002**: A refusal MUST name each touched lock, its bars (counted from 1) and, where notes or controller events differ, the tracks; MUST say what to do (unlock it, or leave it out of the change); and MUST write no file and store no candidate. The commands MUST then end with exit code 5 and the code `locks.refused`.
- **FR-003**: `beat-feel` MUST keep every note that sounds in a locked section, or in a region lock that covers the notes of that track, exactly as it is; MUST NOT move another note into such bars; and MUST print how many notes stayed outside for that reason when there are any.
- **FR-004**: `pipeline --project --out` MUST refuse when a layer would change locked material, also when it adds a new track that sounds in locked bars.
- **FR-005**: `mgl patch` MUST check before it writes the plan file or the song file, and its dry run MUST report the same refusal with the same exit code. The MCP tool `edit.preview` MUST say the same as `edit.apply`.
- **FR-006**: A change of a whole track that holds locked bars (`adjust_track`) MUST be refused; it MUST NOT change only part of the track.
- **FR-007**: `mgl compile --base` MUST carry the region locks of the base song into the new song, and the shared check MUST refuse a result that lost or altered a region lock. A plan that gives locked bars the same notes as before MUST pass, so that the advice to leave a section out of the change is true.
- **FR-008**: Controller events, pitch bends, program changes and chords in locked bars MUST be protected like notes. Tempo, metre and key MUST stay in locked bars as they are heard there: what is in force at the start of the bars and every change inside them. A change that lies before the locked bars and still holds in them MUST be refused; one that is taken back before them, or that starts behind them, MUST pass. The same MUST hold for every controller value, pitch bend, pressure and program change on a track that sounds in the locked bars; the refusal MUST then say to set the value back before them. A controller that the locked bars set themselves on their first beat MUST NOT be compared before them. `mgl compile --base` MUST say instead that compiling keeps only the controllers of a `PATCH` in the plan, and to unlock the material or change the song with a patch.
- **FR-011**: When several sections have one name, only the locked one MUST be protected, and a refusal MUST give the bars of each locked one that would change.
- **FR-009**: A song without locks MUST come out byte for byte as before, from every command of FR-001; a command that writes an unchanged song MUST never refuse because of a lock.
- **FR-010**: The user guide MUST say that a song made with `song-from-source` does not carry over the locks of its source.

### Key Entities

- **Lock**: a locked track, note, chord or section, or a region lock (bars, tracks, what it protects, reason).
- **Refusal**: the touched locks with tracks, bars and reason, and what to do.

## Limits

What the existing rule does not compare; this feature writes it down and does not change it:

- Tempo, metre and key for a locked track or a single locked note. Only locked bars (section, region lock) protect them. A locked track would otherwise freeze the tempo of the whole song.
- Settings of a whole track that only has locked bars in it, not a lock of its own: instrument, channel, volume, pan, mute. (A program change event that still holds in the locked bars does count.) `mgl patch` can therefore still give such a track another instrument. A locked track keeps them all.
- A plan compiled over a base (`mgl compile --base`) keeps the numbers of equal notes in locked bars only when the plan itself writes them. A plan whose `PATCH` writes notes into bars of a region lock gives them new numbers, so it is refused even when the notes are equal. This errs on the safe side.

- A note that ended before the locked bars and only rings into them through a held pedal counts as silent there, so its controllers are not compared.
- Controller values are compared per track. Two tracks that share one MIDI channel change each other's values, and this is not seen.

## Finding for another number: compiling drops controllers

`mgl compile PLAN --base SONG` writes the song anew from the plan and keeps only what is locked. The controllers, bends and program changes of every track that is not locked itself are gone, also when nothing in the song is locked, and the command does not say so. Read in the code and seen by hand on 2026-12-13 with a song that had one volume event. Not changed here.

## Tempo, metre and key

Read from the code on 2026-12-13: can the command give an existing song another tempo, metre or key?

| Command | Tempo, metre | Key |
|---|---|---|
| `beat-feel` | no: it writes notes of one track | no |
| `pipeline --project` | no: it writes notes of its output tracks and reads the rest | no |
| `mgl patch`, MCP edit and `*.apply` tools, `evolve.search` | no: a plan with another tempo or metre map is refused (`mgl.tx.timeline_mismatch`), and no operation writes them | no: no operation writes the key |
| `evolve.refine` | no: it changes notes and chords only | no |
| `mgl compile --base`, `mgl.compile_candidate` on a session song | no: another map is refused (`mgl.compile.timeline_mismatch`) | **yes**: the new song has the keys of the plan |

So the shared check compares all three. Tried by hand: before this, a plan that differed only in its `KEY` was compiled over a song with a locked section without a word.

The workspace service has the same gap, noted here and not changed: its own rule does not look at tempo, metre or key. A key change on the harmony lane, a section edit that moves a tempo change, or a proposed song with another key passes although locked bars stand in another key or tempo afterwards. `mgl.compile_candidate` on a workspace song goes that way too. It needs a feature of its own, since undo, merge and replay use the same rule.

## Sections with one name

A MIDI file may name two parts "Chorus", and a song may too. The lock rule no longer looks a section up by its name. Other places still do; they are listed here and not changed.

With locks (for MG-3561, the song workspace):

- `src/workspace/service.cpp`, `withLockMarksOf`: copies the lock of the last section of that name, so unlocking one of two can be refused as a change of content.
- `src/workspace/service.cpp`, the unlocked keys of a lock change: "section:Chorus" stays in the list while the other Chorus is locked, so one of two locked ones cannot be unlocked alone.
- `src/orchestration/state.cpp`, lock edit by name: locks or unlocks the last one.
- `src/cli/studio/studio_edit.cpp`, `--kind section --section LABEL`: locks the first one only, and says its bars.
- `src/gui/composer_workbench.cpp`, the plan outline: shows "locked" on both.

Without locks:

- The first one is taken: `src/mcp/tools/evaluation_tools.cpp` (a section to evaluate), `src/export/production_midi.cpp` (a clip by section), `src/generators/melody.cpp` (theme in a section), `src/orchestration/specialists/specialist_util.cpp`.
- The last one is taken: `src/mcp/tools/evolution_tools.cpp` (a guarded section of `evolve.refine`; the other one is then not guarded), `src/arrange/timeline_compare.cpp` (the list of changed sections).
- All of that name, which is right: `src/arrange/part_proposals.cpp`, `src/orchestration/dependency_invalidation.cpp`, `src/evolution/crossover_catalog.cpp`.

## Success Criteria *(mandatory)*

- **SC-001**: For each command of FR-001 and each kind of lock (track, note, section, region), one planted change is refused or kept, with no file or candidate left behind.
- **SC-002**: Ten songs without locks give the same bytes from the program before and after this feature, for each command that writes files.
- **SC-003**: A person reads from the refusal alone which bars of which track are locked and what to do.

## Tests whose expectation changes

One, in this feature's own test. `locks_before_saving_check`, "a controller event before it may be added": a controller, bend or program change one tick before a locked section was expected to pass. Now it is expected to be refused, because the value still holds in the locked bars and is heard there (lead's decision after the second read).

A locked section was compared with the first section of the same name. No test expected that. With two sections called "Chorus" and the second locked, an unchanged song was refused; now any equal section counts. The workspace uses the same function and gains from it; its tests (`section_lock_notes_check`, `region_locks_check`, `test_orch_state`, `lock_by_track_id_check`) use one name per section, so their expectations hold. A case with two names was added to `section_lock_notes_check`.

No other found. Read on 2026-12-13: all tests that name "locked" in the MCP, pipeline, plan and command tests, and all that use `adjust_track`. Those that lock a track, a chord or a section are refused by the older, narrower check first, with the same code as before. If the one full test run shows another, it is named here with its old and new expectation in an amendment.

## Not tried by hand

The MCP tools. Their program opens plan files only, and a plan file cannot hold a locked section or a region lock, so neither can be planted from outside. The cases in `test_mcp_edit` and `test_mcp_evolution` plant them inside the session; they are written and compiled, not run.

## Assumptions

- The check compares two songs in memory; it takes no noticeable time next to writing the file.
- The Mac's three commands call the same check with one line each, in their own feature.
