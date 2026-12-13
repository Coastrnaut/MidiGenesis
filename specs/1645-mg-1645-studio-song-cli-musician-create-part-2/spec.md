# Feature Specification: A length in time, a flag for every brief field, and notes that count in the metre

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1645 AC-2 (AC-3 merged into it): `midigenesis generate` accepts metre and duration flags, writes notes grouped in the requested metre, and every
brief constraint has a flag that the parser accepts. Test `backlog.cap_0232.ac02_generate_meter_and_duration_flags` [fail: a flag is in help but not in the
parser, or notes stay grouped in 4/4 under a 6/8 time signature].

## Clarifications

### Session 2026-12-13 (after the second reader's review)

- Q: What switches the dotted beats on? → A: Only `--beats dotted`. `--meter 6/8` alone keeps the notes it gave before, because people have made songs with it.
- Q: Where may the metre come from? → A: From `--meter`, the profile or the prompt. In a metre other than 6/8, 9/8 and 12/8 the flag is refused (exit 5).
- Q: What about notes made for the song later? → A: The song remembers the counting. Bars made again, variations, pipelines and songs built from it use it too.
- Q: How are the words of `--instruments` matched? → A: Each item is exactly one known word, with or without a plural s. A prompt keeps its looser rule.

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which fields are the brief's constraints? → A: The fields of a composer brief: genre (`--preset`), mood, tempo, metre, duration, instruments,
  constraints, layers and tuning.
- Q: Can the offline engines act on all of them? → A: No. Genre, tempo, metre, duration and instruments change the song. Mood, constraints, layers and
  tuning are read by AI songs only. `generate` accepts and checks them, keeps them in the project file when `--project` is given, and says in one line each
  that they changed no note.
  Nothing is dropped silently.
- Q: How exact is the duration? → A: A song has whole bars, so it is the nearest whole number of bars. The command prints the length it made beside the length
  asked for.
- Q: What does "grouped in the metre" mean in 6/8, 9/8 and 12/8? → A: Three eighths form one beat. With `--beats dotted`, the pattern engines (drum patterns, bass
  styles, arpeggios and chord accompaniments) count these beats. Today they count every eighth as a beat and play a squeezed 4/4 pattern.
- Q: Does that change songs made without `--beats dotted`? → A: No. Every such song keeps its notes, so that stored songs stay reproducible. The new counting is
  stored in the project and used again by `reproduce`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song of a given length in a given metre (Priority: P1)

A musician needs about 90 seconds in 6/8. They type `--duration 90 --meter 6/8 --beats dotted` and get a song of that length whose drums have two beats in a bar.

**Why this priority**: a 6/8 time signature over a 4/4 pattern sounds wrong.

**Independent Test**: make the song, read the project back, and compare its length and the places of the claps with the bar.

**Acceptance Scenarios**:

1. **Given** `--preset house --meter 6/8 --beats dotted --duration 90`, **When** the song is made, **Then** its length differs from 90 seconds by at most half a bar, its metre is
   6/8, and every clap of the drum pattern falls on the second of the two beats.
2. **Given** the same song made with the old counting, **When** the same check reads it, **Then** the check rejects it.
3. **Given** `--duration 1:30`, **When** the song is made, **Then** it is the same as with `--duration 90`.
4. **Given** the project of such a song, **When** it is exported and reproduced, **Then** the result is identical.
5. **Given** the project of such a song, **When** its drum bars are made again or a variation is made, **Then** the claps of the new bars are on the second beat too.
6. **Given** `--meter 6/8` without `--beats`, **When** the song is made, **Then** it is the same file as before this feature.

### User Story 2 - Every field of a brief as a flag (Priority: P2)

A musician has a brief (mood, instruments, rules) and types it as options instead of a file.

**Why this priority**: a field without a flag is lost without notice.

**Independent Test**: give every flag once and read the answer.

**Acceptance Scenarios**:

1. **Given** every flag that the help text of `generate` names, **When** it is given, **Then** the command knows it.
2. **Given** `--instruments piano,flute`, **When** the song is made, **Then** it has a piano and a flute part.
3. **Given** `--mood calm`, **When** the song is made, **Then** one line says that the mood changed no note, and the notes are the
   same as without it.

### Edge Cases

- `--bars` and `--duration` together are refused (exit 2): both set the length.
- A duration outside 2 seconds to 20 minutes, an unknown tuning, fewer than 2 or more than 32 layers: refused (exit 5), nothing written.
- A duration too short for the number of sections: refused with the reason the length option already gives.
- An instrument the offline engines do not know: refused (exit 5) with the list of known words.
- A word that only contains a known one ("harp" and "harpsichord" contain "arp", "bassoon" contains "bass") is unknown and refused in the same way; so is
  "grand piano", which is two words.
- An empty list for `--instruments` or `--constraints`: refused (exit 2).
- `--beats` with another word than `dotted`: refused (exit 2).
- `--instruments` together with `--strategy`: the role of the strategy joins the song even when `--instruments` left it out.
- A profile that a brief does not know (a brief knows ten presets): every flag works; the stored brief has no genre, the stored request names the profile.
- Text that looks like an access key, or that asks to copy an artist, is refused by the same rules as a brief.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `generate --duration` MUST accept seconds (`90`) or minutes and seconds (`1:30`) and give the nearest whole number of bars at the song's tempo and
  metre, at least one.
- **FR-002**: The command MUST print the length made and the length asked for.
- **FR-003**: With `--beats dotted` in 6/8, 9/8 or 12/8, the drum patterns, bass styles, arpeggios and chord accompaniments MUST count groups of three eighths. Every other
  metre MUST give the same notes as before.
- **FR-004**: Without `--beats dotted`, every song MUST keep its notes, also in 6/8, 9/8 and 12/8. In any other metre the flag MUST be refused (exit 5).
- **FR-005**: The choice MUST be stored with the song's request, only when it is on, and be used when the song is made again.
- **FR-010**: The song itself MUST keep the choice, only when it is on, and every note that the program makes for it later MUST count in the same way: bars made
  again, variations, pipelines, evolved phrases, proposed chords, proposed new parts, and songs built from it.
- **FR-006**: `generate` MUST have a flag for every field of a composer brief: `--preset`, `--mood`, `--tempo`, `--meter`, `--duration`, `--instruments`,
  `--constraints` (separated by `;`), `--layers`, `--tuning`. A brief field that is added later MUST NOT reach a release without its flag.
- **FR-007**: `--instruments` MUST choose the parts by whole words: the named parts, with the drums, bass, lead and pad of the profile. The command MUST print the chosen
  parts and those that the profile keeps. An unknown word MUST be refused (exit 5) with the list of known words.
- **FR-008**: For mood, constraints, layers and tuning the command MUST print one line each that says the value changed no note, and keep it in the project file when
  one is written. The values
  MUST be checked by the rules of a brief.
- **FR-009**: A refusal MUST write no file. Nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

- **SC-001**: The length is within half a bar of the length asked for.
- **SC-002**: In 6/8 every clap of the house pattern is on the second beat; the old pattern fails the same measurement.
- **SC-003**: No flag in the help text is unknown to the command, and no brief field is without a flag.

## Assumptions

- Melody and texture engines outside the four pattern families keep their own counting. Most put their strong notes on the first and fourth eighth of a 6/8 bar
  already; 9/8 and 12/8 are not looked after there. That is a follow-up.
- A song written as an MGL plan and compiled again does not carry the mark; the plan has its own engine choices.
- Whether 6/8 profiles and prompts should use the new counting by default is a separate decision, because it changes stored songs.
