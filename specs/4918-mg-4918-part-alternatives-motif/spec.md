# Feature Specification: MG-4918 part alternatives can ask for motif continuity and a hard register

**Feature Branch**: `feat/mg-4918-part-alternatives-motif`
**Created**: 2026-12-25
**Status**: Draft
**Input**: Lead decision 2026-12-25: "--motif and the two register options, only with --context, equal event hashes as
the test". `studio part alternatives` writes several versions of chosen bars of one part; with `--context` it reads the
music around the bars (MG-1061, MG-3852). MG-1062 added two more choices to that context reading: carry on the short
figure (hook) of the bar before the bars ("motif continuity"), and keep every new note inside a hard pitch range
("register"). The region regeneration of the library offers both; the part alternatives command does not.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, a reversible default.

- Q: Does each version row gain new members that name the motif and register choices? → A: No. The request is the
  person's own; rows and the output schema stay as they are (FR-005 holds for every output member).
- Q: Is the register given as MIDI note numbers or as note names? → A: MIDI note numbers 0..127, as the library takes
  them; a note name is refused with `studio.validation.part` (exit 5), as `--context-section x` is today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Versions that carry on the hook and stay in range (Priority: P1)

A person asks for alternative versions of bars of a part with the context reading, and also asks that each version
carries on the hook of the bar before, or stays inside a pitch range they name, or both.

**Why this priority**: it is the whole feature: the choices exist in the library but the person cannot reach them here.

**Independent Test**: on a small synthetic song, ask for versions with `--context --motif --register-low L
--register-high H`; each version's notes equal the library's region regeneration with the same choices and seed (equal
event hash).

**Acceptance Scenarios**:

1. **Given** a song and a part, **When** the person asks for versions with `--context --motif`, **Then** every version
   equals the library's regeneration of the same bars with the context reading, motif continuity and the same seed
   (equal event hash), and differs from the version without `--motif` when the library's versions differ.
2. **Given** the same, **When** the person adds `--register-low L --register-high H` (MIDI note numbers 0 to 127),
   **Then** every version equals the library's regeneration with that register (equal event hash), and no new note of
   the part lies outside L..H.
3. **Given** `--motif` or a register option without `--context`, **When** the command runs, **Then** it is refused with
   the library's code `regen.context_required`, exit 5, and nothing is written.
4. **Given** a register that is not a range (low above high, or outside 0..127, or only one of the two), **When** the
   command runs, **Then** it is refused (`regen.bad_register` from the library, or `studio.validation.part` for a value
   that is not a whole number, such as a note name, as for `--context-section`), exit 5, and nothing is written.
5. **Given** a register in which the library cannot place the notes it must keep, **When** the command runs, **Then**
   the library's `regen.context_conflict` is kept, exit 5, nothing written.
6. **Given** none of the new options, **When** the command runs, **Then** its output is the same as today, byte for
   byte.

### Edge Cases

- Only `--register-low` or only `--register-high`: refused by the library with `regen.bad_register`; nothing written.
- `--motif` with `--context-section N`: both apply, as in the library.
- A version list shorter than asked for: the existing remark is kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio part alternatives` MUST accept `--motif` (yes/no) and `--register-low N`, `--register-high N`
  (whole MIDI note numbers) and pass them to the library's region regeneration of every version.
- **FR-002**: The new options MUST be accepted only with `--context`; otherwise the library's `regen.context_required`
  refusal is given (exit 5), nothing written.
- **FR-003**: The library's refusals `regen.bad_register` and `regen.context_conflict` MUST keep their codes, exit 5,
  with nothing written; a value that is not a whole number is `studio.validation.part` (exit 5), as for
  `--context-section`.
- **FR-004**: Each version MUST equal the library's regeneration with the same request and seed: equal event hash.
- **FR-005**: Without the new options every output MUST be unchanged; with them, the rows have no new members.
- **FR-006**: The command's description and parameter list MUST name the new options.
- **FR-007**: Each acceptance scenario MUST have a test and a plant (a patch outside the repository that puts today's
  behaviour back and turns the test red).

### Key Entities

- **Version**: one alternative of the bars, with its seed and event hash.
- **Register**: a low and a high MIDI note number, both included.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of the tested requests with the new options, each version's event hash equals the library's.
- **SC-002**: Requests without the new options give the same output as before in 100% of the tested cases.
- **SC-003**: Every refusal leaves the song and workspace unchanged.

## Assumptions

- The register is given as MIDI note numbers, as in the library; note names stay with the MGL REGISTER line.
- The new option descriptions are visible wording and are listed for the owner as defaults.
- Tests use synthetic songs in their own folder; no real song, no provider, offline.
- The command keeps its write side (proposals); `--dry-run` is used in the CLI test.
