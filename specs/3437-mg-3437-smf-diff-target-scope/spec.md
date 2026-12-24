# Feature Specification: smf diff --target TRACK:BARS out-of-scope change count (MG-3437)

**Feature Branch**: `feat/mg-3437-3462-cli-messages`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3437 (research ask RP-335): "smf diff --target TRACK:BARS reports the number of note changes
outside the edited bars" (AC-1); "0 on a scoped edit fixture; greater than 0 on a planted out-of-scope change" (AC-2).
The cell scope is the one MG-3436 defined (specs/3436-mg-3436-plan-cell-edit-isolation/contracts/cell-scope.md).

## Clarifications

### Session 2026-12-18

- Q: Should `--target` change the `identical` and `outcome` fields? → A: No; they keep comparing the whole files, and the two counts are added beside them (autonomous default, keeps FR-005).
- Q: How is a note's track matched between the two files? → A: By the track's position in the file, as the existing note comparison does; the target track itself is found by name in each file (autonomous default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A researcher checks that an edit stayed in its bars (Priority: P1)

A researcher asked a model (or a person) to change bars 5-8 of the track "Lead". They compare the song before and after
with `studio smf diff --a BEFORE.mid --b AFTER.mid --target Lead:5-8`. The result says how many notes changed outside
those bars, so a leaking edit is a number, not a guess.

**Why this priority**: the whole ledger row.

**Independent Test**: diff a fixture pair whose only change is inside the target bars (expect 0), and a pair with one
planted change in another bar (expect more than 0).

**Acceptance Scenarios**:

1. **Given** two files that differ only in notes of track "Lead" starting in bars 5-8, **When** they are compared with
   `--target Lead:5-8`, **Then** the result reports `out_of_scope_changes` 0 and `in_scope_changes` greater than 0.
2. **Given** the same pair plus one note changed in bar 2 of "Lead", **When** compared with the same target, **Then**
   `out_of_scope_changes` is greater than 0.
3. **Given** a planted change on another track inside bars 5-8, **When** compared, **Then** it counts as out of scope
   (the target is one track and its bars).

---

### User Story 2 - Bad targets are refused clearly (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a target with bad syntax, an unknown track or a track name used twice, **When** compared, **Then** the
   command refuses with the MG-3436 code (`smf.scope.syntax`, `smf.scope.unknown_track`, `smf.scope.ambiguous_track`,
   or `smf.scope.metre` for a bar that cannot be placed because of its metre)
   under the command's validation prefix and prints no counts.
2. **Given** two files with different ticks per quarter note, **When** compared with a target, **Then** the command
   refuses with a usage error naming the reason.

### Edge Cases

- A note counts by its note-on bar; a note starting in bar 8 and ending in bar 9 is in scope (MG-3436 rule).
- The target track is found in each file by its exact name; the cell is located in each file separately.
- A changed note is counted once per side: a moved note outside the target counts 2 (one lost, one added).
- Without `--target`, the output is byte-identical to today's.
- `--target` applies to every `--what` choice; the counts are always of notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio smf diff` MUST accept `--target TRACK:N` or `TRACK:N-M` with the MG-3436 cell-scope syntax.
- **FR-002**: With `--target`, the result MUST add `target` (the normalised text), `out_of_scope_changes` and
  `in_scope_changes`: the number of notes (track, onset, pitch, duration, velocity, channel) present in one file and
  not the other, outside and inside the cell.
- **FR-003**: A note is inside the cell when it is on the target track and its note-on lies in the target bars of its
  own file.
- **FR-004**: Bad targets MUST be refused with the MG-3436 codes under the `studio.validation.` prefix (for example
  `studio.validation.smf.scope.unknown_track`), or a bar that cannot be placed because of its metre (`smf.scope.metre`), and files with different ticks per quarter note with
  `studio.usage.target`; nothing else is printed.
- **FR-005**: Without `--target`, every existing field and value is unchanged.
- **FR-006**: The command catalogue and help name the new option.

### Key Entities

- **Target cell**: one track and a bar range, located per file as MG-3436 defines.
- **Note change**: a note in the multiset of one file and not the other.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The scoped-edit fixture reports `out_of_scope_changes` 0 (1 of 1 runs).
- **SC-002**: Each planted out-of-scope fixture (same track other bar; other track same bars) reports more than 0.
- **SC-003**: 3 of 3 bad-target cases are refused with their code.

## Assumptions

- The counts are new research output fields; no existing score, metric or chart number changes, so Music's numbers are
  untouched.
- Files with different ticks per quarter note are refused rather than rescaled (keeps the rule simple; researchers
  compare a song with its own edit).
