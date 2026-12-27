# Feature Specification: The range check judges an instrument by its own range in every role (MG-4139)

**Feature Branch**: `fix/check-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4139 (predecessor MG-3547; research RP-604 and RP-505, 2026-12-22):
- AC-1: a cello at E1 with ROLE BASS gets an objection, a synth bass at E1 does not [planted: today's lookup].
- AC-2: when a default range is used, the result names it, also when it passes.
- AC-3: tuned songs and opened songs keep their range.
- AC-4: a value the CHART reads changes only under a new version. Research ruling: the CHART does not read this check;
  the instrument lookup used to make songs stays unchanged, the committed plans keep their MIDI, each verdict names the
  version of the check, old verdicts stay.

## Background

The range check of the hard gate (used by `midigenesis analyze`, the gate line of `mgl compile`, export and the
evaluation tools) looks up a track's instrument by role and program together. A cello (General MIDI program 43, 0-based
42) is catalogued as a strings instrument, so a cello track in the bass role finds no entry and gets the bass role's
default range, synth bass E1..G4. A cello line down to E1 therefore passes, although a cello's lowest note is C2. Fault
confirmed by reading main at ddf6e82066: the lookup matches role and program together and falls back to the role default.

## Clarifications

### Session 2026-12-22

Autonomous run: recommended, reversible defaults.

- Q: Where does a person read the range use and the check version? → A: In `midigenesis analyze` output when asked with
  `--gate-ranges`, and without asking whenever a range check fails (a list of every range-checked track with instrument,
  range and source, and the check version next to the gate verdict), and in the `gate: fail` line of `mgl compile`. The
  out-of-range reasons keep today's form (FR-006). Lead ruling 2026-12-22: the flag keeps every older analysis output,
  including the protected reference outputs, as it was; the list is written unasked on a failed range check because
  that is when a person needs to see which range was used.
- Q: Which other range users follow the new judging? → A: Only users of the hard gate's verdict (analyse, compile gate
  line, export, the evaluation and evolution tools). The playability profile, the voice checkers, the studio's range
  view, the composer, register planning and editing keep today's lookup.
- Q: Does a verdict change for a passing song? → A: Only where a track's program is catalogued in another role than its
  own; such a track is now judged by that instrument. A program unknown to the catalogue keeps the role default.
- Q: Which other places give a range verdict, and must they name the version? → A: Lead ruling 2026-12-22 (after the
  reader's review): every place that gives the verdict names the version beside it, as an added field, with nothing
  renamed or removed. The export package's `quality_report.json` gives `hardGateRangeCheckVersion` beside
  `hardGatePassed` (a package written before has no field, which means version 1); the MCP tool `evaluate.gate` gives
  `range_check_version` beside `passed`; `evolve.search` (`stored[]`) and `evolve.rank` (`ranked[]`) give
  `gate_range_check_version` beside `gate_passed`, and `evolve.refine` gives `best_gate_range_check_version` beside
  `best_gate_passed`; `midigenesis suggest` gives `hard_gate_range_check_version` beside `hard_gate` when the reference
  passes, and refuses a reference that fails the hard gate with
  `Reference hard gate failed (range check 2): ` followed by every reason with its track and note. `suggest` can now
  refuse a reference it accepted before; that is right because the refusal says which track and note to change.

### Session 2026-12-23

- Q: What word names the range source when no catalogue entry fits? → A: The source `role_default`, as FR-003 writes it, also in User Story 2 scenario 1 and SC-002 (reader acac, 2026-12-23, range-check.md CHK004).
- Q: In which order are User Story 4's scenarios numbered? → A: 1-5 in reading order, so test names can cite them (reader acac, 2026-12-23, requirements.md #9).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cello in the bass role is judged as a cello (Priority: P1)

A person analyses a song whose bass part is played by a cello (program 42) and goes down to E1. The range check objects:
E1 is below the cello's range C2..E5, and the objection names the cello and that its range comes from the program. The
same part on a synth bass (program 38) at E1 passes.

**Why this priority**: an unplayable part passes the gate today, so the person is told the song is playable when it is
not.

**Independent Test**: analyse both songs; read the gate verdict and its reasons.

**Acceptance Scenarios**:

1. **Given** a bass-role track with program 42 and a note at E1, **When** the song is analysed, **Then** the gate fails
   with a range reason naming the cello range C2..E5 from the program.
2. **Given** the same track with program 38, **When** analysed, **Then** the gate passes.
3. **Given** a bass-role track with a program catalogued for the bass role (32..39), **When** analysed, **Then** its
   range is that instrument's own, as today.

### User Story 2 - The range used is named, also when the song passes (Priority: P1)

An analysis asked for the gate ranges (`--gate-ranges`) names, for each pitched track, the range it was judged by and
where it came from: the program, the tuning of the song, or the role default. A role default is named as such even when
no note is outside it. When a range check fails, the analysis names the ranges without being asked.

**Why this priority**: a pass that silently rests on a default range says nothing about the real instrument.

**Independent Test**: analyse a passing song with a program the catalogue does not know, asking for the gate ranges; the
result names the role default.

**Acceptance Scenarios**:

1. **Given** a passing song whose lead has program 120 (not in the catalogue), **When** analysed with `--gate-ranges`,
   **Then** the result
   lists that track with the lead role's default range (synth lead C2..C7) and the source `role_default`.
2. **Given** a passing song whose tracks all have catalogued programs, **When** analysed with `--gate-ranges`, **Then**
   each track is listed with source "program".
3. **Given** a passing song, **When** analysed without `--gate-ranges`, **Then** the output is the same as before this
   change.
4. **Given** a song whose range check fails, **When** analysed without `--gate-ranges`, **Then** the ranges are listed.

### User Story 3 - Tuned and opened songs keep their range (Priority: P1)

A song with a low tuning (drop D, drop C# or drop C) keeps the tuned bass and guitar ranges, and a song read from a file
keeps the widened synth-bass range down to B0, exactly as today.

**Independent Test**: analyse a tuned song and an opened song with a synth bass; the ranges and verdicts are those of
today.

**Acceptance Scenarios**:

1. **Given** a drop-C song with a bass-role track, **When** analysed, **Then** the tuned range is used, source "tuning".
2. **Given** a song read from a MIDI file with a synth bass at B0, **When** analysed, **Then** it passes as today.

### User Story 4 - Verdicts name their version; making songs is unchanged (Priority: P1)

Each verdict of the check names the version of the check (version 2 from this change). Verdicts written before keep what
they say; nothing rewrites them. The lookup the composer uses to make notes is unchanged, so every committed plan compiles
to the same MIDI.

**Independent Test**: the analysis output with the ranges listed carries the check version; the committed plans compile to the same bytes as
before.

**Acceptance Scenarios**:

1. **Given** any analysis that lists the ranges, and any failing compile gate line, **When** read, **Then** it carries
   version 2.
2. **Given** an export package, the MCP `evaluate.gate` answer, and the `evolve.search`, `evolve.rank` and
   `evolve.refine` answers, **When** read, **Then** each gate verdict has the version 2 beside it; a package written
   before has no version field and its verdict is from version 1.
3. **Given** a reference MIDI that fails the hard gate, **When** `midigenesis suggest` reads it, **Then** it exits 5 and
   its refusal names `range check 2` and, for each reason, the track and the note.
4. **Given** each committed plan, **When** compiled, **Then** its MIDI equals the MIDI from before this change.
5. **Given** a reference MIDI that passes the hard gate, **When** `midigenesis suggest` reads it, **Then** its answer
   gives `hard_gate_range_check_version` 2 beside `hard_gate` true.

### Edge Cases

- A program catalogued in several roles (program 81 is synth lead and arp synth): the entry of the track's own role is
  used first, as today; in a third role the first catalogue entry is used.
- Drums and percussion are not range-checked, as today; role exceptions in the gate settings still apply.
- A program the catalogue does not know at all: role default, named as such (US2).
- A declared REGISTER is still shown next to the range, as today.
- A low-tuned song (for example drop C) in which another instrument plays the bass role, such as a cello (PROGRAM 42):
  the bass role takes the tuned bass range (24..67 in drop C, source `tuning`) whatever its program, as before. The
  tuning comes first (FR-002), so the cello's own range is not used there. This is a known limit, not the wanted
  behaviour: a cello cannot play below its C string (36). It is kept here because it is no worse than before and
  research agreed with this version (lead, 2026-12-22); fixing it is a later entry of its own. The check only protects
  "as before".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The range check MUST judge a track by the catalogued instrument of its program: the entry for its own role
  when there is one, otherwise the entry of that program in any role, and only then the role default.
- **FR-002**: The tuned ranges and the opened-file synth-bass range MUST apply first, unchanged.
- **FR-003**: An analysis asked with `--gate-ranges`, and every analysis whose range check fails, MUST name for every
  range-checked track the instrument, its range and its source, written `program`, `tuning` or `role_default`, whether
  the track passes or not.
- **FR-004**: Each range verdict MUST carry the check version, 2 from this change, where it is given: the analysis
  output when it lists the ranges and the compile gate line, the export package's `quality_report.json`, the MCP tools
  `evaluate.gate`, `evolve.search`, `evolve.rank` and `evolve.refine`, and `midigenesis suggest`, both its success
  answer (`hard_gate_range_check_version` beside `hard_gate`) and its refusal, which also names the track and the note
  of each reason (see Clarifications). The version is an added field; no field is renamed or removed. A package without
  the field is read as version 1; earlier verdicts are not rewritten. Two places give the verdict without the version, on
  purpose: (a) an analysis without `--gate-ranges` whose range check passes, which stays byte for byte as before
  (FR-007); (b) the hard-gate fact of the S5a critic prompt ("hard gate passed (N reasons)"), which is text sent to a
  model whose bytes are frozen by research ruling 165 (MG-1196 compares them by sha256); adding the version there would
  change the approved prompt.
- **FR-005**: The instrument lookup used to make or move notes MUST stay unchanged, so committed plans keep their MIDI.
- **FR-006**: The out-of-range reason MUST keep today's form, with the source now able to be the program of another role.
- **FR-007**: An analysis without `--gate-ranges` whose range check passes MUST be byte for byte as before this change;
  the reference outputs the tests compare against stay unchanged. Outputs written before keep what they say.

### Key Entities

- **Range use**: for one track, the instrument name, low and high note, and the source of the range.
- **Range verdict**: pass or fail with reasons, plus the version of the check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 cello-in-bass-role song at E1 is objected to; 1 of 1 synth-bass song at E1 passes.
- **SC-002**: 2 of 2 passing songs analysed with `--gate-ranges` list every pitched track with its range source (the
  uncatalogued one says the source `role_default`); 1 of 1 failing song lists them unasked; 1 of 1 passing song without the flag has no
  list.
- **SC-003**: 2 of 2 special songs (tuned, opened) keep today's range and verdict.
- **SC-004**: every listing of the ranges, every failing compile gate line, 2 of 2 export packages (one failing, one
  passing), the answers of 4 of 4 MCP tools (`evaluate.gate`, `evolve.search`, `evolve.rank`, `evolve.refine`), 1 of 1
  `suggest` success and 1 of 1 `suggest` refusal carry version 2, and each has a planted fault (the answer without the version) that is refused; the 21 committed plans of MG-4137's base table compile to the
  bytes recorded with the gated fb5dd0b012 programs.

## Assumptions

- "The check" is the hard gate's range check (analyse, compile gate line, export, the evaluation and evolution tools,
  and the reference check of `midigenesis suggest`). Other range users
  (the composer, register planning, editing moves) keep today's lookup by the ruling.
- The CHART does not read this check (research ruling), so no CHART value changes.
- Version 1 is today's check; version 2 is this one. No stored verdict is rewritten.
- The cello range is the catalogue's (C2..E5, 36..76).
