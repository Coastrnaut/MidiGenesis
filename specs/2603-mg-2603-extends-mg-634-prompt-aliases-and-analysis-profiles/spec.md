# Feature Specification: Prompt fields honoured or announced (MG-2603, part 1 of 2)

**Feature Branch**: `feat/g-engines-6`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2603, rule-8 additions to the passed MG-634 (prompt aliases and analysis profiles). Acceptance AC-1:
"AC1 tempo words; AC2 cultural-scope statement; AC3 per-field honour-or-announce; AC4 hyphenated accidentals and
bare-tonic keys; AC5 weight profiles shown"; AC-2 alias page generated and detected stale; AC-3 the fallback assertion
inspects the whole prompt-to-announcement for all attributes; AC-4 derived and neutral profiles with independent
calibration examples; AC-5 a requested but unknown genre is named in the fallback notice.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: In which order are the field lines printed? → A: The existing order is kept (key, tempo, then the preset line); the new metre and length lines go between the tempo line and the preset line: key, tempo, metre, length, preset. No existing line moves.
- Q: Do tempo words change every prompt reader? → A: No. Only `generate --prompt` reads them in this part (FR-005), so the brief compiler, analysis adherence, studio and lab outputs (and the frozen evidence that used them) stay byte-identical; extending the other readers is part of the follow-up.
- Q: What does a song made without a prompt print? → A: Nothing new; the lines appear only with `--prompt`.
- Q: Which words are tempo words? → A: slow: slow, slowly, laid-back, laid back, largo, adagio; fast: fast, quick, uptempo, up-tempo, upbeat, allegro, presto; moderate: moderate, mid-tempo, midtempo, medium tempo, moderato, andante. Whole words, any case.

## Scope split (cycle-time rule 7)

The id is larger than one slot's 3 hours. This part covers the offline prompt reader on `midigenesis generate --prompt`:
AC-1 items 1, 3 and 4 (tempo words, per-field honour-or-announce, hyphenated accidentals and bare-tonic keys), AC-3 and
AC-5. Part 2, to be allocated by the lead as a new id, covers AC-1 items 2 and 5 (the cultural-scope statement and the
weight profiles shown to the person), AC-2 (the alias page generated from `midigenesis aliases` and a stale check) and
AC-4 (derived and neutral profiles with independent calibration examples).

## What already exists (MG-634, MG-064, MG-1408, MG-2550, MG-3743)

- Genre words pick a preset or the fallback is announced; an unknown genre word from a fixed list is named with
  suggestions (MG-3743): "\"shoegaze\" names no preset (did you mean rock?)". No CLI test checks the named genre.
- Stated keys and tempi are honoured and announced; an unstated key or tempo is announced as the preset default.
- "in B-flat minor", "in D" and "in F#" are read. A lowercase bare tonic with a joined accidental ("in e-flat", "in f#")
  is not a key: the prompt "lofi hip hop in e-flat, 2 minutes, slow" announces "key not stated".
- Tempo words are not read: "slow", "fast" and "upbeat" give "tempo not stated".
- A stated metre ("3/4") and length ("90 seconds", "2 minutes") are honoured but not announced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tempo word sets the tempo, announced (Priority: P1)

A person types "a slow lofi hip hop beat". The song uses the slow end of the lofi hip hop tempo band and the tool says so.

**Acceptance Scenarios**:

1. **Given** a prompt with a slow word (slow, slowly, laid-back, laid back, largo, adagio) and no stated tempo, **When** a song
   is generated, **Then** the tempo is the low end of the chosen preset's band and the line `prompt tempo: <n> BPM (tempo
   word "<word>": the low end of preset <id>, <min>-<max> BPM)` is printed.
2. **Given** a fast word (fast, quick, uptempo, up-tempo, upbeat, allegro, presto), **Then** the high end, announced the
   same way with "the high end".
3. **Given** a moderate word (moderate, mid-tempo, midtempo, medium tempo, moderato, andante), **Then** the preset default,
   announced with "the default".
4. **Given** a stated tempo ("92 bpm") and a tempo word, **Then** the stated tempo is used and announced as before, and the
   line `notice: tempo word "<word>" not used: the stated tempo wins` follows.
5. **Given** several tempo words, **Then** the first is used and the others are named in the tempo line.
6. **Given** `--tempo` on the command line, **Then** the flag wins as before.

### User Story 2 - Every field is honoured or announced (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a prompt stating a metre ("in 3/4", or "waltz"), **When** a song is generated, **Then** it is in that metre and
   `prompt meter: 3/4 (stated "3/4")` is printed; with no metre, `notice: meter not stated; using <n/d> (default of preset
   <id>)`.
2. **Given** a prompt stating a length ("2 minutes", "90 seconds"), **Then** the song is that long in whole bars and
   `prompt length: <s> seconds (stated "<text>"); made <bars> bars, <made> seconds` is printed; with no length, `notice:
   length not stated; using the form of preset <id> (<bars> bars)`.
3. **Given** a full prompt "upbeat pop song in D minor at 3/4, 100 seconds", **Then** one test reads every announcement
   line: key, tempo, metre, length and preset, in that order, before the `wrote` line.
4. **Given** a prompt with an unknown genre word ("a shoegaze song in E"), **Then** the fallback notice names the unknown
   genre and its suggestion (AC-5).

### User Story 3 - Hyphenated accidentals and bare tonics (Priority: P1)

**Acceptance Scenarios**:

1. **Given** "in e-flat", "in f-sharp", "in f#", "key of a-flat" (lowercase, accidental joined), **Then** the key is that
   tonic, major, and announced with the prompt's spelling.
2. **Given** "in a flat field", "in a dark mood", "in eb" or "in a #1 hit", **Then** no key is read (unchanged).
3. **Given** "in B-flat minor", "in D", "in F#", **Then** the keys are read as before (unchanged).

### Edge Cases

- A tempo word inside another word ("slowcore", "breakfast") is not a tempo word: whole words only.
- A tempo word with no preset match uses the fallback preset's band (announced as that preset).
- "very slow" / "very fast": the word "very" is not read; the plain word is used.
- The low and high ends are clamped to 40-200 BPM as every tempo is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `generate --prompt` reads the tempo words of US1 (fixed, documented lists; whole words) when the
  prompt states no tempo, and sets the tempo from the chosen preset's band (low end, high end or default), before the
  song's length in bars is computed.
- **FR-002**: The tempo line names the word, the preset and its band; a tempo word not used because a tempo is stated is
  announced; other tempo words are named.
- **FR-003**: The command prints one metre line and one length line for every prompt (stated or default), after the tempo
  line and before the preset line.
- **FR-004**: The key reader accepts a lowercase note letter with a joined accidental ('#', '♯', '♭', or "-flat"/"-sharp")
  after "in", "key" or "key of" as a bare-tonic major key; every key read before is read identically.
- **FR-005**: The tempo words apply only to `generate --prompt` in this part, and to the lab's P-text and P-hint arms,
  whose contract is to build exactly the request `generate --prompt` builds (cli.r6_studio_lab_commands checks the MIDI
  bytes are equal); every other reader of prompts (the brief compiler, analysis adherence, the studio, the other lab arms)
  is unchanged. The X1 census briefs hold no tempo word, so its pinned hashes do not change.
- **FR-006**: CTest `cli.prompt_fields.*` covers US1-US3, including the planted-negative cases of US3-AS2 and the
  whole-word edge case; `core.ai_prompt_keys` style checks are extended only by new cases.

### Key Entities

- **Tempo word**: word, kind (slow, fast, moderate), position.
- **Field announcement**: field (preset, key, tempo, meter, length), stated text or default source.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 tempo-word kinds set the tempo and are announced.
- **SC-002**: 5 of 5 fields (preset, key, tempo, metre, length) are announced for every prompt.
- **SC-003**: 4 new key spellings are read and 4 non-keys stay unread.
- **SC-004**: No existing test output, golden or evidence changes except the new announcement lines of `generate --prompt`.

## Assumptions

- The tempo band is the preset's documented tempo range (tempoMin, tempoMax, tempoDefault).
- Adding lines to `generate --prompt` output is compatible: existing CLI tests match lines, not the whole output.
