# Feature Specification: Cross-platform MIDI hashes (MG-1733)

**Feature Branch**: `feat/g-build-release` (group branch; spec folder `specs/1733-mg-1733-build-gate-and-release-operator-create-part-4`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1733, source CAP-0270 AC-4 (actor operator, artifact build, gate and release): "Windows, Linux and macOS builds give the same pinned MIDI hashes for the fixture set. Test backlog.cap_0270.ac04_same_midi_hashes_three_platforms [fail: One platform's hashes differ.]"

## Context

Main already checks two kinds of cross-platform output identity:

- `core.r7_note_identity` (MG-985, receipts MG-2769) pins two hashes per cell for the 20 genre dev-fixture cells
  (5 songs x 2 seeds x 2 engine arms): the scored notes and the pitch identity. These are hashes of note lists, not of a
  written MIDI file.
- `core.r7_linux_build_part1` (MG-984) pins the written Standard MIDI File (SMF) bytes of only 2 MGL compile fixtures.

No check pins the written MIDI file of the generated genre songs, which is what an operator actually exports and
compares. This feature closes that gap.

## Clarifications

### Session 2026-12-20

- Q: What happens when Linux or macOS CI computes a MIDI hash that differs from the Windows pin? → A: The check fails
  and names the cell; the cause is fixed in its own scoped feature, never by changing a Windows pin (same rule as the
  note pins, MG-985).
- Q: Should the second test name run a separate program or the same check? → A: The same check program and fixture
  folder as `core.r7_note_identity`, without writing a receipt (the receipt stays the existing test's job, so two tests
  never write the same file).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One MIDI hash per fixture cell, the same on every platform (Priority: P1)

An operator building MidiGenesis on Windows, Linux or macOS runs the cross-platform identity check and gets, for each
of the 20 genre fixture cells, the hash of the MIDI file the song writes, compared with a pin taken from the Windows
x64 Release build. Any platform whose MIDI file differs in one byte fails and names the cell.

**Why this priority**: It is the whole acceptance (AC-4).

**Independent Test**: Run `backlog.cap_0270.ac04_same_midi_hashes_three_platforms` on a build: it passes with 20 MIDI
pins matched (plus the existing 40), and fails naming the cell when a pin is wrong.

**Acceptance Scenarios**:

1. **Given** a Release build on any of the three platforms, **When** the check runs, **Then** every cell's MIDI hash
   equals its Windows pin and the check passes, reporting 60 pins matched.
2. **Given** a build whose MIDI output for one cell differs from the pin, **When** the check runs, **Then** it fails
   and the output names that cell, the kind `smf`, the computed hash and the pin.
3. **Given** the planted case (one note's velocity changed by one), **When** the check runs, **Then** the MIDI hash of
   the planted song differs from the unplanted one (a real change is caught), otherwise the check fails.

---

### User Story 2 - Receipts compare MIDI hashes between platforms (Priority: P2)

An operator comparing the receipts the CI jobs keep (MG-2769) sees the MIDI hashes compared too: two receipts that
agree on every hash report "same", and one that differs on a MIDI hash reports a `DIFF <cell> smf` line and fails.

**Why this priority**: Pins catch a drift against Windows; receipts show which platform drifted on one commit.

**Independent Test**: The receipt comparator's planted self-test accepts receipts with `smf` rows and reports a planted
`smf` difference.

**Acceptance Scenarios**:

1. **Given** two receipts with equal hashes of all three kinds, **When** they are compared, **Then** the comparison
   reports same for 60 of 60 hashes.
2. **Given** two receipts that differ only in one `smf` hash, **When** they are compared, **Then** a DIFF line names
   the cell and `smf`, and the comparison fails.

### Edge Cases

- A song that does not compile fails the check for that cell, as today (no hash is pinned for a missing cell).
- A computed MIDI hash without a pin, or a pin without a computed hash, fails the check (pin count equals hash count).
- A receipt row with an unknown kind is refused as malformed, as today; `smf` becomes a known kind.
- The existing 40 note and identity pins and the 2 MGL-fixture SMF pins are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The cross-platform note identity check MUST compute, for each of the 20 genre fixture cells, the SHA-256
  of the Standard MIDI File bytes written for that cell's compiled composition (kind `smf`).
- **FR-002**: The 20 `smf` hashes MUST be pinned from the Windows x64 MSVC Release build of this feature's revision and
  compared on every platform with no tolerance; a mismatch fails the check and names cell, kind, hash and pin.
- **FR-003**: The existing 40 `notes`/`identity` pins MUST stay unchanged; the check's pass line reports the total
  number of pins matched (60).
- **FR-004**: The planted one-note change MUST also change the `smf` hash; if it does not, the check fails.
- **FR-005**: The MG-2769 receipt MUST record the `smf` hashes, and the receipt comparator MUST accept `smf` rows and
  report a differing `smf` hash as a DIFF that fails the comparison; its planted self-test MUST cover an `smf`
  difference.
- **FR-006**: A test named `backlog.cap_0270.ac04_same_midi_hashes_three_platforms` MUST run the check and pass only on
  its OK line, with no receipt argument; it MUST be registered in every preset that registers `core.r7_note_identity` (so Windows CI and the
  macOS core job run it) and MUST be added to the Linux CI identity step.
- **FR-007**: No product source file changes; Windows product outputs stay byte-identical.

### Key Entities

- **Fixture cell**: one genre song x seed x engine arm (20 cells).
- **Pin**: the Windows x64 Release hash of one cell and kind (`notes`, `identity`, `smf`).
- **Receipt**: the per-platform list of computed hashes with platform, compiler and commit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The check passes on the Windows Release build with 60 of 60 pins matched (20 of them MIDI file hashes).
- **SC-002**: A deliberately wrong MIDI pin makes the check fail naming exactly that cell (verified once during
  implementation, then reverted).
- **SC-003**: The receipt comparator self-test passes with the planted `smf` difference reported.
- **SC-004**: The Linux CI identity step and the macOS core job run the new acceptance test (registration and step
  regex present); their green result on the merged commit is the cross-platform proof.

## Assumptions

- The MIDI file is the project's canonical SMF writer output for the compiled composition, the same writer the MGL
  fixture pins already use.
- Linux and macOS proof comes from CI on the merged commit; this agent builds Windows only.
- Running the same check under a second test name costs a few seconds; the duplication is accepted to keep the
  existing test name stable for CI regexes and history.
