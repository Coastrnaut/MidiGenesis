# Feature Specification: The same plan gives the same song on every system

**Feature Branch**: `feat/g-build-prov` (spec folder `specs/3786-mg-3786-generator-portable-math`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3786 (split from MG-2121 AC-2, source CAP-0504). Scope: "Move generator std::sin/cos/log/pow calls to
portable_math; explicit fixture version note for any golden change". Acceptance: "AC-1: The same plan and seed give identical
generated MIDI on every supported C math library, checked against the runtime-pin goldens." Test
`backlog.cap_0504.ac02_generator_output_identical_across_libm` [fail: a generator calls the platform math library directly, so output
differs on one runtime].

**Background**: the operating system's own mathematics library may round the last digit of a sine, a logarithm, an
exponential or a power differently from another system's, or from its own earlier version. A song that depends on such a digit can
then differ although plan and seed are the same. Sine, cosine, logarithm and square root of the generators already use the program's own
portable functions (RP-179, MG-1246). Exponentials and powers were left out and are still taken from the system in the
note generators, the performance shaping, the refinement search and one MIDI writer.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: May notes on Windows change when a system function is replaced? → A: No row may change silently; a changed row goes into a new version of the table with its reason (FR-005).
- Q: Is there one table for all systems or one per system? → A: One for all; a table per system would hide the fault.
- Q: How close must the portable functions be to the true value? → A: 2.3e-16 for the exponential and 1e-14 for the power of two and the power, relative; notes are whole numbers far coarser than that.
- Q: Which source files does the rule cover? → A: Generators, specialists, plan compiler, song text reader, refinement search and MIDI files; sound, screen and measurements are left out.
- Q: Does a run on one computer prove the other systems? → A: No; the automatic runs on the three systems do, and the report says which system was run here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same song everywhere (Priority: P1)

A musician sends a plan and its seed to a colleague with another operating system. Both get the same notes.

**Why this priority**: it is the promise "same seed, same song".

**Independent Test**: run every generator with fixed inputs and seeds and compare the notes with one kept table that all supported
systems share.

**Acceptance Scenarios**:

1. **Given** the kept table of notes, **When** every generator, the performance shaping and the refinement search run on any supported
   system, **Then** every result equals its row, and there is one table, not one per system.
2. **Given** three whole songs with fixed plans and seeds, **When** they are made on any supported system, **Then** their
   MIDI files equal the kept checksums.
3. **Given** a generator that is not in the table, or a row whose generator is gone, **When** the comparison runs, **Then** it fails
   and names it.

---

### User Story 2 - The rule cannot be broken unnoticed (Priority: P1)

A developer adds a generator that takes a power from the system's library. The checks refuse it and say which line.

**Why this priority**: on one computer the difference does not show; only the rule prevents it.

**Independent Test**: plant one such call of each forbidden function.

**Acceptance Scenarios**:

1. **Given** the source files that make or write notes, **When** the check runs, **Then** it finds no use of a system function whose
   last digit may differ.
2. **Given** a planted exponential, power, hyperbolic tangent or arc tangent, **When** the check runs, **Then** it fails with file and
   line.

---

### User Story 3 - Existing songs stay as they are (Priority: P2)

A musician makes a song again that was made before this change. On Windows the notes are the same as before.

**Why this priority**: a silent change of old songs is worse than the fault that is removed.

**Independent Test**: compare the notes from before and after the change for every row of the table.

**Acceptance Scenarios**:

1. **Given** the table written by the build before the change, **When** the changed build runs, **Then** every row is equal, or the
   changed row is in a new version of the table with its reason.

### Edge Cases

- Whole-number powers (squares, cubes) are exact products and give the system's result bit for bit wherever that one was exact.
- Very large, very small and undefined inputs: overflow gives infinity, underflow gives zero or a very small number, an undefined
  input gives an undefined result, the same everywhere.
- A power of a negative number with a broken exponent is undefined, as in the system's library.
- Remainder, rounding, absolute value and square root are exact by the arithmetic standard and are allowed from the system.
- Not covered: sound rendering, screen colours, and measurements of finished music. Where a person or a search chooses between finished
  candidates by a measurement, a difference in the last digit could only matter at an exact tie; that choice is not part of making
  a plan with a seed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every exponential, power, sine, cosine, tangent, logarithm, hyperbolic or arc function used by the code that generates,
  compiles, performs, refines or writes notes MUST be the program's own portable function. Functions that the arithmetic standard makes
  exact (square root, remainder, rounding, scaling by a power of two) are free; the source check of MG-1246 still sends the generators' square
  roots through the helper.
- **FR-002**: The portable exponential, power of two and power MUST give the same bits on every supported system. Their relative error MUST
  be at most 2.3e-16 for the exponential and 1e-14 for the other two over the inputs of the kept reference values. The power of
  two of a whole number and a whole-number power whose products are exact MUST be exact.
- **FR-003**: The existing check of the source files MUST cover the functions of FR-001 in all files of the generators, the
  specialists, the plan compiler, the song text reader, the refinement search and the MIDI files, and name file, line and function.
- **FR-004**: One table MUST keep the notes' checksum of every registered generator at three seeds, of the performance shaping
  and of the refinement search, and the MIDI checksum of three whole songs. It MUST be compared on every supported system, without
  a version per system.
  A generator that refuses the fixed input has a row with its refusal, so it is not skipped unseen.
- **FR-005**: The table MUST be written first by the build before the change. A row that the change moves MUST go into a new version of the
  table with its reason; no kept song or table of another test may change without a note.
- **FR-006**: A missing, extra or repeated row MUST fail the comparison.

### Key Entities

- **Portable function**: a mathematical function made of the exact basic operations only.
- **Note table**: one row per generator (or shaping step or song) and seed, with the checksum of its notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every row of the note table is equal on the three supported systems with one table.
- **SC-002**: 0 uses of a forbidden system function remain; each planted one is found.
- **SC-003**: 0 rows changed against the build before the change, or every changed row is listed with its reason.

## Assumptions

- The three systems' automatic test runs are the evidence for the other systems; on the development computer only one system runs. The
  report says so.
- The tables per system that exist for statistics stay as they are: they are about measurements, not about notes.
- Speed: the portable functions cost some tens of nanoseconds each, which no generator notices.
