# Feature Specification: Imported motif, constraint conflict, audition pair, MGL fold diagnostic and melody relation

**Feature Branch**: `round8/mg-1059-1071-regen` (group G16; spec folder
`specs/1071-mg-1071-imported-motif-audition-mgl-fold`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1071 (Round 8, handle F16-b, group G16, wave 3). Plan entry "MG-1071 — F16-b" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F16 and §6 R8F16-AC04 (imported motif), AC05
(constraint conflict, shared execution with R8F15-AC05; distinct assertion "typed refusal without truncation or
unlock", negative "cancel leaves workspace intact") and AC06 (audition, a manual/human task where applicable). Scope
text: "imported motif, constraint conflict, audition; opt-in MGL fold diagnostic; `relation` field on melody.vary".
Files: `src/mgl/directives.cpp` (THEME development), the melody MCP tools source (moved by MG-1030 to
`src/mcp/tools/melody_tools.cpp`). Predecessor MG-1070 (figure from notes, answer, rhythm relations, landing finding,
relation report), whose contracts are fixed for this feature; MG-1060 provides the import provenance and
study-eligibility check.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where is the MGL fold diagnostic switched on? → A: Only as an MGL compile option in the core (off by default).
  No CLI flag or MCP argument is added in this feature (the CLI option table is another group's shared file); a
  follow-up may expose it.
- Q: How does the melody tool match output notes to input notes for `relation`? → A: By onset tick. Same onset and same
  duration, pitch and velocity = kept; same onset with any field different = changed; output onsets absent from the
  input = added; input onsets absent from the output = removed; several notes at one onset are matched in pitch order.
  `contour_kept` compares the direction (up, down, same) between consecutive onsets present in both.
- Q: When is a landing degree "incompatible" with locked harmony? → A: When the chord sounding at the landing note's
  onset is locked and the landing degree's pitch class is not one of that chord's pitch classes; if that chord is
  unlocked, there is no refusal and only the advisory landing finding is reported.
- Q: How is an imported hook protected when the person has not locked it? → A: Its note ids are added to the protected
  set of that one operation's post-check (a change to any of them refuses with `regen.lock_violation`); no lock is
  written to the song.
- Q: Where are the audition pair files written? → A: Into a caller-given folder: the two MIDI files in `<out>/listen/`
  and the answer key and order seed in `<out>/key/` (outside the listening folder); tests use a folder under the build
  tree; program 0 and the source velocities are fixed for both files.

## User Scenarios & Testing *(mandatory)*

The users are a person who imports their own multi-voice MIDI sketch and develops one phrase of it; the AI roles and
agents using the melody tool; MGL authors who use THEME DEVELOPMENT; and a listener (the owner or a volunteer) who
compares repetition with variation.

### User Story 1 - Pick one phrase from an imported multi-voice file and build around it (Priority: P1)

The person imports an owned synthetic MIDI file with two voices on one track and a bass track, selects the upper
voice's bars 1-4 as the motif, and asks for accompaniment (bass and drums) and an answer phrase (R8F16-AC04).

**Why this priority**: developing the person's own idea is the main use of motif identity.

**Independent Test**: import, select, generate, export; compare the selected hook with the oracle reading of the
imported file and the project diff before/after.

**Acceptance Scenarios**:

1. **Given** the imported file and a selection naming the track, bars 1-4 and the upper voice (pitch range or "highest
   note per onset"), **When** accompaniment and an answer are generated, **Then** every selected hook note is
   unchanged, the new bass and drums notes lie in the generated scope and on the song's time map, and the answer
   relation report holds for every pair.
2. **Given** a selection that names a track and range where two voices start together and no voice is chosen
   (negative), **When** the motif is built, **Then** it is refused with `motif.selection_ambiguous` listing the voices
   (pitch ranges and note counts) so the person can choose; nothing is generated.
3. **Given** the imported source (negative), **When** any result is checked for study eligibility or written to a
   report, **Then** it is study-ineligible (MG-1060), and reports give counts, positions and note ids only, never a
   copy of the source notes outside the person's own project.

---

### User Story 2 - A conflict with locked harmony is refused, never truncated or unlocked (Priority: P1)

The person asks for an answer whose hard register or landing degree cannot fit the locked adjacent chords
(R8F16-AC05, shared with R8F15-AC05).

**Independent Test**: a locked-harmony fixture; attempt the conflicting development; compare the workspace head
revision hash before and after; cancel a pending development and compare again.

**Acceptance Scenarios**:

1. **Given** locked chords in the target bars and a requested landing degree that is not a tone of the locked chord at
   the landing, with the landing marked hard, **When** the development is asked, **Then** it is refused with
   `motif.conflict` naming the locked chord and the requested degree, no note is truncated, moved or left out to make
   it fit, no lock is changed, and the head revision hash is unchanged.
2. **Given** a requested hard register that leaves the track range for some notes, **When** the development is asked
   without the octave alternative, **Then** it is refused with `motif.range` (MG-1070) and the head is unchanged.
3. **Given** a pending development proposal, **When** the person cancels it, **Then** no version is stored and the head
   revision hash equals the value before.

---

### User Story 3 - A blind repetition-versus-variation pair for a listener (Priority: P3)

The owner wants to hear whether the variation is better than plain repetition of the same hook (R8F16-AC06).

**Independent Test**: the generated pair files, the answer key outside the listening folder and the response form
fields; no rating is produced by the software.

**Acceptance Scenarios**:

1. **Given** one source hook, **When** the audition pair is made, **Then** two MIDI files of equal length and fixed
   instrument settings are written (one plain repetition, one variation), named in randomized order with a recorded
   seed, and the answer key is written outside the listening folder.
2. **Given** the response form, **When** a listener answers, **Then** the choices are A, B, tie and neither, and the
   form records that the result covers only the actual listeners.
3. **Given** no listener has answered, **When** the feature's evidence is read, **Then** AC06 is reported as `manual`
   (not executed) and no motif metric is used to declare the variation better (negative: no promotion from a metric
   alone).

---

### User Story 4 - The melody tool reports how the varied line relates to its input (Priority: P2)

An AI role calls the melody variation tool and needs to know, from the notes, what was kept.

**Acceptance Scenarios**:

1. **Given** an input line and a variation, **When** the tool returns, **Then** its output carries a `relation` object
   with the counts of notes kept identical, changed, added and removed, whether the pitch contour of the kept skeleton
   is unchanged, and whether the output stays inside the input's bar span, all computed from the notes.
2. **Given** the same call as before this feature, **When** the output is compared, **Then** every existing field is
   byte-identical; only `relation` is new.

---

### User Story 5 - MGL authors can see when a theme development folded pitches by octaves (Priority: P3)

A THEME with DEVELOPMENT (sequential or inversion) moves a pitch outside 0..127, and the compiler quietly folds it by
octaves, changing the interval relationship.

**Acceptance Scenarios**:

1. **Given** the fold diagnostic is not requested, **When** the MGL compiles, **Then** the notes and the diagnostics are
   byte-identical to before.
2. **Given** the fold diagnostic is requested, **When** a development folds one or more pitches, **Then** one warning per
   theme statement (code `mgl.compile.development_fold`) names the theme, the statement number, the development and
   the number of folded notes, with the theme's source location; the notes are unchanged.
3. **Given** the diagnostic is requested and no pitch is folded, **Then** no such warning appears.

### Edge Cases

- An imported file with one voice: no voice choice needed; "highest note per onset" equals the voice.
- A selection containing no notes: `motif.invalid` ("empty selection").
- A conflict where the landing is advisory (`open`): no refusal; the landing finding is advisory.
- A melody tool call with an empty input line: refused as invalid arguments (the tool's input needs at least one note);
  no notes and no `relation` are returned.
- Fold diagnostic on a theme whose development is `none` or unknown: no fold is possible, no warning.
- Two folds in one statement: one warning with count 2.
- Writing an audition pair into a folder whose `listen/` or `key/` already holds files: refused
  (`export.audition.exists`), nothing overwritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (imported selection)**: Building a motif from an imported song MUST take a track, a bar or tick range and a
  voice choice (pitch range, or "highest note per onset", or "lowest note per onset"); when several notes start at the
  same tick in the range and no voice choice is given, it MUST refuse with `motif.selection_ambiguous` listing each
  voice (pitch range, note count).
- **FR-002 (develop around imported hook)**: Accompaniment and answer generation around an imported hook MUST use the
  MG-1059 scope path and MG-1070 operations; the selected hook stays exact and is treated as protected during the
  operation even when the person has not locked it (its note ids join that operation's protected set; no lock is
  written).
- **FR-003 (privacy)**: Results derived from an imported source MUST stay study-ineligible (MG-1060), and
  machine-readable reports of this feature MUST carry note ids, positions and counts, not pitch lists of the source.
- **FR-004 (constraint conflict)**: A hard landing degree whose pitch class is not in the locked chord sounding at the
  landing onset, or a hard
  register the answer cannot meet without truncation, MUST be refused with a typed error (`motif.conflict` or
  `motif.range`) before any change; the operation MUST never truncate, move or omit notes, and never change locks, to
  satisfy a hard constraint. Cancelling a pending development stores nothing.
- **FR-005 (audition pair)**: The system MUST write an audition pair (plain repetition and variation of the same source)
  as two MIDI files (`<out>/listen/`) with equal length, program 0 and the source velocities, in randomized order from a recorded
  seed, with the answer key and seed in `<out>/key/` outside the listening folder and a response form with A, B, tie and neither. The
  software never produces or infers a rating; AC06 stays `manual` until a person answers.
- **FR-006 (melody relation)**: The melody variation tool output MUST gain a `relation` object computed from the notes:
  `kept`, `changed`, `added`, `removed` (by onset tick; several notes at one onset matched in pitch order), `contour_kept` (pitch direction sequence of notes at the
  input onsets unchanged), `inside_span`. Existing output fields stay byte-identical, and the tool's output schema and
  catalog entry are updated to list the field.
- **FR-007 (MGL fold diagnostic)**: The MGL compiler MUST offer an opt-in compile option (core only; no CLI or MCP switch in this feature) that reports octave folds made by THEME
  DEVELOPMENT as warnings `mgl.compile.development_fold` (theme, statement, development, folded count, source
  location). With the option off (default), compiled notes and diagnostics MUST be byte-identical; with it on, notes
  are unchanged. The code is registered in the MGL diagnostic registry.
- **FR-008 (offline core)**: Motif, conflict, pair writing and MGL logic MUST stay in the Qt-free core; the tool lives
  in the MCP library; no provider or network; files only under the build tree in tests.

- **FR-009 (independent reading)**: The imported-hook comparison MUST read the imported MIDI file only through the
  separate SMF oracle program (MG-1037, no product code) and compare it with the test's own hand-written hook notes.

### Key Entities

- **Voice choice**: pitch range, highest per onset or lowest per onset.
- **Conflict refusal**: code, locked item named, requested constraint, unchanged head hash.
- **Audition pair**: two files, order seed, answer key (outside the folder), response form.
- **Relation (melody tool)**: kept, changed, added, removed, contour_kept, inside_span.
- **Fold warning**: theme, statement, development, folded count, location.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the imported fixture, 100% of selected hook notes are unchanged versus the oracle reading of the
  imported file, 0 new notes lie outside the generated scope, the ambiguous selection is refused in 1 of 1 case and
  the result is study-ineligible.
- **SC-002**: The conflict cases are refused in 2 of 2 with 0 notes truncated and 0 locks changed, and the head hash is
  equal before and after each refusal and after the cancel (3 of 3).
- **SC-003**: The audition pair has equal length, the key is outside the listening folder, the form has the four
  choices, and AC06 is reported `manual` with no automatic rating.
- **SC-004**: The melody tool's `relation` matches a hand-computed expected object on 3 fixtures, and every existing
  melody tool fixture output is byte-identical apart from the new field.
- **SC-005**: With the fold option off, 100% of existing MGL compile fixtures are byte-identical; with it on, the
  planted fold fixture gives exactly one warning with the expected count, and a no-fold fixture gives none.

### Evidence

- `core.motif_import_standalone` (with the oracle comparison) and `core.mgl_fold_standalone` outputs, the extended
  `unit.mcp_melody` run and the rerun MGL compile and diagnostic registry tests, saved by the implement step as
  `evidence/motif-import-ctest.log` in this feature folder; the AC06 listening state is recorded there as `manual`.

## Assumptions

- The audition pair uses MIDI only (no audio render in this feature); a fixed render for listening uses the existing
  offline render path later through MG-1045's packet, which this feature does not change.
- The shared R8F15-AC05 execution (context-aware conflict) is completed in MG-1062; this feature asserts the motif side.
- For imported songs, "highest note per onset" is the default voice choice only when exactly one note starts at each
  onset; otherwise the person must choose (FR-001). Generated songs keep MG-1070's default (highest note per onset).
