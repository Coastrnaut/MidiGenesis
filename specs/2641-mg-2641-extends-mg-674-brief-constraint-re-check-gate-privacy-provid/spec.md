# Feature Specification: Brief re-check on the delivered notes (MG-2641, part 1)

**Feature Branch**: `feat/r7-g002-privacy`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2641 (R8-368), extends the passed MG-674 brief-constraint re-check gate. Part 1 of a split: AC-1 and AC-5.

## Clarifications

### Session 2026-12-21

- Q: Should AC-5 get a second copy of the MG-1279 command-line test under a new name, or is the existing test named as the proof? → A: Named as the proof; no duplicate program. A new backlog test name runs the same check on its own work folder so the ledger can point at it.
- Q: Which export is "the delivered file"? → A: The standard MIDI export the person receives (the version-3 file), read back with the normal importer.
- Q: Does the delivered-file check need a product change? → A: No, unless the test finds a gap; the MG-674 re-check already measures notes, and this feature proves it on the file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A brief violation in the delivered file is caught whatever the model says (Priority: P1)

A person asked for a song in C major at 96 BPM in 4/4. A revision comes back whose own header still says C major and
whose reply claims every constraint was kept, but the notes in the file the person receives have moved to another key.
The re-check measures the file the person receives, so it refuses the revision and names the key. The model's claim
earns nothing.

**Why this priority**: AC-1; the brief is the person's request, and only the delivered notes show whether it was met.

**Independent Test**: Export the before and after songs to MIDI, read both files back, and run the re-check on what was
read back; the moved-key revision is refused naming key, an unchanged revision passes, and a planted rule that trusts the
declared key fails the same assertions.

**Acceptance Scenarios**:

1. **Given** a song that meets the brief's tempo, metre and key, **When** a revision moves every note by 5 semitones but
   keeps the declared key and claims "kept", **Then** the re-check on the delivered file refuses it naming key, and
   nothing in the claim changes the verdict.
2. **Given** the same song, **When** the revision only softens velocities, **Then** the re-check on the delivered file
   accepts it.
3. **Given** a planted re-check that reads the declared key instead of the notes, **When** the same moved-key revision is
   checked, **Then** the test's assertions refuse that rule.

---

### User Story 2 - Taking the plan's value for one field is proved from the command line (Priority: P2)

A person creates a song from the command line and takes the plan's value for exactly one conflicting field with
`--accept-plan-value`. A named test runs that command, not only the core call.

**Why this priority**: AC-5; the flag existed with only a core-level test when the gap was found.

**Independent Test**: The named test runs `studio song create --accept-plan-value FIELD` against a scripted mock plan and
checks the decision is recorded and reopened, and an unknown field is refused.

**Acceptance Scenarios**:

1. **Given** a brief at 84 BPM in 4/4 and a mock plan at 140 BPM in 3/4, **When** the person runs the command with
   `--accept-plan-value tempo`, **Then** the plan's tempo is taken, the brief's metre is kept and the decision is recorded.
2. **Given** an unknown field name, **When** the command runs, **Then** it exits 2 naming the field before anything is
   saved or sent.

### Edge Cases

- Sections are not carried in a plain MIDI file; the delivered-file check covers tempo, metre and key, and fields the file
  cannot carry are not stated rather than counted as kept.
- A file that cannot be read back is refused (the check never falls back to the in-memory song).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The re-check used for AC-1 MUST measure the songs read back from their exported MIDI files.
- **FR-002**: The re-check MUST take no input from the model's statements or the song's declared key; its verdict
  depends only on the delivered notes, tempo and metre.
- **FR-003**: A revision whose delivered notes break a brief field the song met before MUST be refused, naming the field.
- **FR-004**: A planted rule that trusts the declared key MUST fail the AC-1 test.
- **FR-005**: The AC-5 proof MUST be a test that runs the command line with `--accept-plan-value`; the existing MG-1279
  check is named as that proof and registered once more as `backlog.r8_368.ac05` on its own work folder.
- **FR-006**: Mock providers only, no network; existing goldens and product behaviour stay unchanged.

### Key Entities

- **Delivered file**: the exported MIDI bytes of a song, read back for measurement.
- **Model assertion**: anything the revision states about itself (declared key, a "kept" claim); never evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 moved-key revision is refused naming key; 1 of 1 velocity-only revision is accepted.
- **SC-002**: The planted declared-key rule fails the test (1 of 1).
- **SC-003**: The AC-5 proof test passes and is named in the hand-back.
- **SC-004**: 0 existing goldens change.

## Assumptions

- AC-2, AC-3 and AC-4 are later parts of a split (answer key and preservation check for arm comparison; re-check on every
  accept and commit path; all repair strategies and an end-to-end applied-edit audit).
- The MG-674 rules (the MG-668 adherence instrument, notes-only key) are the measurement; this feature adds no new rule.
