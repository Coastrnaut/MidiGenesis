# Feature Specification: ENERGY drives the arrangement, with a report-only contrast readout

**Feature Branch**: `feat/mg-3756-3761-mgl-arrange`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3756 (owner decision 306, Music suggestion batch 4, MS-26; predecessor MG-3714). Music's
song-writing test drive of build-proto-f720663c14, finding S1 (WRITING-FINDINGS.md in MidiGenesis-tmp).

## Background

In an MGL plan, a section's ENERGY today only scales note velocities (and hands a pattern energy to drum engines that
have one). A verse at ENERGY 0.5 and a chorus at ENERGY 0.85 give the bass and the keys exactly the same onsets; only
the loudness moves. Writers cannot "make the chorus bigger" by stating energy, and no tool shows how much two sections
actually differ.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Does every existing plan change? → A: no. The new behaviour is switched on per plan with the statement
  `ARRANGE ENERGY`. Without it every plan compiles byte-identically to today, so historical fixture hashes stay.
- Q: The ledger says "ENERGY 2 and 8"; which scale? → A: MGL ENERGY is 0..1, so the planted sections use 0.2 and 0.8.
- Q: Which roles are "support roles" that rest at low energy? → A: pad, strings, arpeggio, winds, brass and
  percussion. Drums, bass, piano, guitar, chords, lead and other keep playing unless the track sets its own threshold.
- Q: Can a track choose its own entry energy? → A: yes, `PARAM energy_entry = x` (0..1). It is a track parameter,
  never handed to the engine (as `density_mode`), and it applies only with `ARRANGE ENERGY`.
- Q: Which section pairs does the readout list? → A: each pair of neighbouring sections in song order (first with
  second, second with third, ...). A plan with one section lists no pair and says so.
- Q: In which order do the three energy steps act, and what is a strong beat outside 4/4? → A: rest first (a resting
  cell gets nothing else), then thinning, then doubling, all before the section's velocity factor; a strong beat is beat 1
  of a bar, and also beat 3 in 4/4.
- Q: Does the readout feed any score? → A: no. It is printed for a person; no CHART term, metric or gate reads it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A higher-energy section is arranged bigger (Priority: P1)

A writer states a quiet verse and a loud chorus with the same harmony and engines and adds `ARRANGE ENERGY`. The
chorus has more notes per beat, more playing roles and a wider register than the verse, not only louder notes.

**Independent Test**: compile a planted plan with VERSE ENERGY 0.2 and CHORUS ENERGY 0.8 (same harmony; a bass, a
keys and a pad ENGINE track) and count onsets, playing tracks and pitch span per section.

**Acceptance Scenarios**:

1. **Given** the planted plan with `ARRANGE ENERGY`, **When** it is compiled, **Then** the keys and bass tracks have
   fewer onsets per beat in VERSE than in CHORUS, and the pad track plays in CHORUS and has no note in VERSE.
2. **Given** the same plan, **When** compiled, **Then** the keys track's pitch span in CHORUS is wider than in VERSE.
3. **Given** the same plan without `ARRANGE ENERGY`, **When** compiled, **Then** the result is byte-identical to
   the compile of today's build (onsets equal between the sections; only velocities differ).
4. **Given** a track with `PARAM energy_entry = 0.9` and `ARRANGE ENERGY`, **When** compiled, **Then** the track has no
   note in either section (both are below 0.9).

### User Story 2 - The writer reads the contrast between sections (Priority: P1)

A writer runs `midigenesis mgl contrast PLAN` and sees, for each pair of neighbouring sections, per track how many
onsets per beat, the mean velocity, the pitch range and whether it plays, plus the number of playing roles and a flag
when the stated energies differ but the music hardly does.

**Independent Test**: run the command on the planted plan and read one line block per section pair.

**Acceptance Scenarios**:

1. **Given** a planted plan with three sections, **When** `mgl contrast` runs, **Then** it lists exactly two pairs
   (1-2 and 2-3), each with every track's measures for both sections and the active role counts.
2. **Given** the planted plan without `ARRANGE ENERGY` (energies 0.2 and 0.8), **When** `mgl contrast` runs, **Then**
   the pair carries `contrast_below_intent`, since only velocity changed.
3. **Given** the same plan with `ARRANGE ENERGY`, **When** `mgl contrast` runs, **Then** the pair does not carry the
   flag.
4. **Given** `--json`, **When** the command runs, **Then** the same content is printed as one JSON object.

### User Story 3 - The readout stays a readout (Priority: P2)

Nobody can tune a song against the contrast readout through the CHART.

**Independent Test**: a guard test reads the CHART and metric sources and finds no use of the readout.

**Acceptance Scenarios**:

1. **Given** the source tree, **When** the guard test runs, **Then** no CHART or metric source file names the
   contrast readout.

### Edge Cases

- A section without ENERGY is treated as unchanged (no thinning, no resting, no doubling).
- A track that sets DENSITY in a section gets both: the plan's DENSITY thinning, then the energy thinning.
- Drum and percussion engines keep their own energy response; drums are not thinned by this rule (percussion can rest
  as a support role).
- An octave doubling that would pass the track's register top or 127, or that would land on a pitch the track
  already plays at that onset, is left out.
- THEME (authored) cells are never thinned, rested or doubled: the writer's notes stay.
- PATCH notes and locked base notes are not touched.
- `mgl contrast` on a plan that does not compile prints the compile diagnostics and exits with the compile's exit code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL MUST accept a document statement `ARRANGE ENERGY` (once per document; ARRANGE is not a reserved word).
  It is kept in the plan's JSON form as `"arrange": "energy"`, written back by `mgl format`, and listed in the schema,
  the grammar export and the coverage matrix.
- **FR-002**: Without `ARRANGE ENERGY`, compiling MUST give byte-identical output to the build before this feature.
- **FR-003**: With `ARRANGE ENERGY`, an ENGINE cell of a non-drum, non-percussion track in a section with ENERGY e < 0.5
  MUST keep a share 0.4 + 1.2 e of its onsets (the even selection rule of DENSITY applied to distinct note starts, so a chord stays whole), after any DENSITY of the plan.
- **FR-004**: With `ARRANGE ENERGY`, an ENGINE cell of a support-role track (pad, strings, arpeggio, winds, brass,
  percussion) MUST rest (no notes) in a section with ENERGY e < 0.4. A track `PARAM energy_entry = x` (0..1) replaces
  the threshold for that track, whatever its role. `energy_entry` is never passed to the engine.
- **FR-005**: With `ARRANGE ENERGY`, an ENGINE cell of a pitched track other than bass, drums and percussion in a
  section with ENERGY e >= 0.7 MUST add, for each note that starts on a strong beat (beat 1 of a bar, and beat 3 in 4/4), a copy
  one octave higher with the same start, length and velocity, unless it passes the track's register top (or 127) or
  that pitch already starts there.
- **FR-006**: The compile MUST give one note `mgl.compile.energy_arranged` per compile with `ARRANGE ENERGY` that names
  how many cells were thinned, rested and doubled.
- **FR-007**: A core readout MUST list, for each pair of neighbouring sections in song order, per track: onsets per
  beat, mean velocity, lowest and highest pitch, and whether the track plays; per section: stated energy and the count
  of playing tracks; and the flag `contrast_below_intent` when the stated energies differ by at least 0.25 while no
  track's onsets per beat or pitch span, and not the playing-track count, differs by 10 percent or more.
- **FR-008**: `midigenesis mgl contrast PLAN [--seed N] [--json]` MUST compile the plan (seed default 1) and print the
  readout; text by default, one JSON object with `--json`. It writes no file. Exit 0 on success; a plan that does not
  compile gives the compile's diagnostics and exit code.
- **FR-009**: No CHART term, metric, gate or score MUST read the readout; a guard test MUST fail if a CHART or metric
  source file names it.
- **FR-010**: Section ENERGY MUST still scale velocities as today in both modes.

### Key Entities

- **Energy arrangement switch**: the document statement `ARRANGE ENERGY` (JSON `"arrange": "energy"`).
- **Contrast readout**: list of section pairs; each pair holds the two sections' names, stated energies, playing-track
  counts, the per-track measures for both sections and the `contrast_below_intent` flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted plan with energies 0.2 and 0.8 and `ARRANGE ENERGY`, at least 2 tracks have at least 10
  percent fewer onsets per beat in the quiet section, and the number of playing tracks differs by at least 1.
- **SC-002**: The readout of a planted three-section plan lists exactly 2 pairs.
- **SC-003**: Every MGL fixture compiled without `ARRANGE ENERGY` gives the same bytes as before (the existing compile
  and corpus pin tests stay green unchanged).
- **SC-004**: The guard test finds 0 CHART or metric source files that name the readout.

## Assumptions

- Thinning by energy reuses the even onset thinning that DENSITY uses; it is not metrically chosen.
- The flag thresholds (0.25 energy gap, 10 percent) are conventions for a readable report, not measured values.
- The readout uses the compiled score, so it shows what the compile made, including THEME cells and PATCH notes.
- Planted fixtures only; no song of Music's is committed.
