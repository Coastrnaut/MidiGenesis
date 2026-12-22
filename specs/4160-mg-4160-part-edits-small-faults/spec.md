# Feature Specification: Part edits do what they say (fill, rest, rename)

**Feature Branch**: `fix/part-edit-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4160 (research RP-397, RP-399, RP-679, 2026-12-22; evidence
`docs/lab/research-review-audit/rp397-rp399-rp679-edits-and-diff.md` on research/paper). Acceptance: "AC-1: fill works on
those plans or names the PARAM it leaves out [planted] | AC-2: r and R are both a rest [planted] | AC-3: renaming a part
keeps its notes, or the person is told before that they change and can choose the stable mode | AC-4: no committed plan
changes its MIDI".

Faults confirmed by reading the code at fb5dd0b012 (not cured by batch P):
- `mgl fill` sets the drum part's engine to the fill engine and keeps the part's PARAMs (`src/mgl/fill.cpp:66-82`); the
  plan check then refuses a PARAM the fill engine lacks (`src/mgl/semantic.cpp:413-418`), so a fill is refused on every
  plan whose drums carry such a PARAM (4 of the 24 committed plans, e.g. `PARAM energy = 0.8` in main-04).
- `replace_motif` stores the motif as given (`src/mgl/transaction.cpp:182`); plan text writes a rest as `R`
  (`src/mgl/format.cpp:227`) but only `r` is a rest (`src/mgl/semantic.cpp:369`), so `R` is called a pitch out of range.
- Renaming a part draws its engine notes again, because the cell seeds are keyed by name; the stable mode of MG-1271
  (`CellSeedKeys::Position`, `include/midigenesis/mgl/compiler.h:58`) is reachable only from its test.

Smallest testable readings: AC-1 "works" = the fill is made with the PARAMs the fill engine knows and every PARAM left out
is named; AC-3 = the compile command offers the stable mode by choice, and a compile over an earlier song (`--base`) that
finds a renamed part warns before the person uses the new file, naming the part and the choice. Song kinds: MGL plans and
their projects (classic `.mgproj` from a compile); hand edits in a classic project are not touched.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Where is the left-out PARAM named? → A: In the fill receipt as `paramsLeftOut` and as one stderr line
  `note: [mgl.fill.params_left_out] ...` per fill; exit code 0.
- Q: Is the rename warning an error that stops the compile? → A: No: a warning (exit 0), printed before the output file is
  written; the earlier song given as `--base` is never changed, so the person decides before using the new file.
- Q: Does `R` change how plans are written? → A: No: plan text keeps writing `R` and the stored motif keeps `r`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A fill works on drums that carry their own setting (Priority: P1)

A musician asks for a drum fill before the chorus of a song whose drum part has `PARAM energy`. The fill is written, and
the command says which setting the fill did not use.

**Why this priority**: today the fill is refused on such songs at every place.

**Independent Test**: on a plan whose drums have `PARAM energy = 0.8`, `mgl fill --dry-run` exits 0 and names `energy`
as left out; the plan after the fill still has `PARAM energy = 0.8`.

**Acceptance Scenarios**:

1. **Given** drums with `PARAM energy = 0.8`, **When** a fill is asked, **Then** it succeeds and names `energy` as left out.
2. **Given** drums with no PARAM, **When** a fill is asked, **Then** the output is exactly as before (nothing named).
3. **Given** the fill is made, **When** the plan is read, **Then** the drum part's engine and PARAMs are as before.

---

### User Story 2 - A rest is a rest in both spellings (Priority: P1)

A motif replacement written with `R` (as plans write it) or `r` is accepted, and both mean a rest.

**Why this priority**: today `R` is refused as a pitch out of range.

**Independent Test**: a `replace_motif` patch with `["C4","R","E4"]` succeeds and gives the same song as `["C4","r","E4"]`.

**Acceptance Scenarios**:

1. **Given** a patch with `R`, **When** applied, **Then** it succeeds and the theme holds a rest there.
2. **Given** the same patch with `r`, **When** applied, **Then** the song is byte-identical to scenario 1.

---

### User Story 3 - Renaming a part is told, and the stable mode can be chosen (Priority: P2)

A musician renames a part in the plan and compiles over the earlier song. The command warns that the part's engine notes
will be drawn again and names the stable mode; compiled with the stable mode, renaming keeps the notes.

**Why this priority**: today the notes change without a word, and the stable mode cannot be chosen.

**Independent Test**: compile a plan, rename DRUMS to BEATS, compile with `--base`: a warning names DRUMS, BEATS and
`--seed-keys position`; compiling both plans with `--seed-keys position` gives MIDI with the same notes.

**Acceptance Scenarios**:

1. **Given** a renamed part and `--base`, **When** compiled, **Then** a warning names the old and new name and the option.
2. **Given** both plans compiled with `--seed-keys position`, **When** the MIDI is compared, **Then** the notes are equal.
3. **Given** no rename, **When** compiled with `--base`, **Then** no such warning.

### Edge Cases

- Several PARAMs left out: each is named once, in name order. The track-wide parameters (density mode, energy entry) are
  kept, as every engine takes them.
- A fill whose engine knows every PARAM: nothing is named, output unchanged.
- `--seed-keys` with another value: usage error, nothing written.
- A part removed and another added at the same place (not a rename by name only) is still reported as renamed when the
  new name is absent from the earlier song and the place is the same; the warning says "renamed or replaced".
- No provider, no network; nothing stored changes until the person writes the outputs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A fill MUST be made with only the PARAMs the fill engine knows plus the track-wide parameters, and MUST name
  every PARAM it left out (receipt and a note line); afterwards the part's engine and PARAMs MUST be as before.
- **FR-002**: A fill on a part whose PARAMs the fill engine all knows MUST give the same output as before.
- **FR-003**: In a motif replacement, `R` and `r` MUST both be a rest (command line patch and the MCP motif tool).
- **FR-004**: The compile command MUST offer `--seed-keys name|position`; the default MUST be `name`.
- **FR-005**: A compile with `--base` MUST warn for every part whose place in the plan holds another name than in the
  earlier song while the new name is absent from it, naming both names and `--seed-keys position`.
- **FR-006**: Every committed plan MUST compile to the same MIDI as before without the new option.

### Key Entities

- **Fill receipt**: gains `paramsLeftOut` (list of names, present only when not empty).
- **Seed-key mode**: `name` (default) or `position` (MG-1271).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The fill on the planted plan succeeds and names `energy`; on the plan without PARAM its output is unchanged.
- **SC-002**: `R` and `r` patches give byte-identical projects.
- **SC-003**: The rename warning appears exactly once for the renamed part and not without a rename; position-keyed
  compiles of the two plans give the same MIDI apart from the part's name (same-length names in the test).
- **SC-004**: The 24 committed main plans compile to the same bytes with `--seed-keys name` as with no option.

## Assumptions

- The stable mode is not stored with a song; the warning tells the person to use it from the first compile on.
- The window's plan editor has no rename action today; the command line is the user's way tested here.
- Hand-edit region locks in a classic `.mgproj` are untouched (MG-3928).
