# Feature Specification: MG-2778 macOS deployment target in the macos-base preset (extends MG-983)

**Feature Branch**: `feat/r7-g113-build` (folder `specs/2778-mg-2778-extends-mg-983-linux-configure-build-and-test-presets-gcc-an`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2778, rule-8 addition to the passed MG-983 (source R8-505, units NA-0449 and NA-0508). AC-1 and AC-2: CMAKE_OSX_DEPLOYMENT_TARGET in the macos-base preset {source docs/lab/macos.md:243}; tests backlog.r8_505.ac01 and backlog.r8_505.ac02, each failing on a planted copy where the MG-983 behaviour is back in its passed state (no deployment target)."

## Context

MG-983 (pass) added the Linux configure, build and test presets. The macOS presets came later and the Mac's
proposal MAC-PKG-001 (docs/lab/macos.md:243) asked for a fixed minimum macOS version in `macos-base`, because without it
the minimum version of every binary is whatever SDK built it. The preset file already carries the value: commit
585ee0a555 set 14.4 and a later change raised it to 26.0, since libc++'s floating-point `std::from_chars` needs macOS
26.0; the `macos-base` description says so. Nothing checks it, so a later edit could drop or clear it unseen. The
residual of this feature is that proof: two named checks that fail when the value is gone, cleared or misplaced.

## Clarifications

### Session 2026-12-22

- Q: How does the check decide which presets are macOS presets, given that only `macos-base` carries the Darwin condition and its children inherit it? → A: A configure preset is a macOS preset when it has its own Darwin condition or its `inherits` chain reaches a preset that does (today `macos-base`, `macos-appleclang`, `macos-appleclang-core`); every other configure preset is Windows, Linux or gate.
- Q: Where do the planted copies come from? → A: Each test writes them at run time into its own scratch folder under the build tree, by editing the parsed repository file with string(JSON) SET/REMOVE; no planted file is committed, so the planted copies follow the real file.
- Q: Which preset must hold the value, a child or the base? → A: Only `macos-base`; a child that sets it (even to the same value) is refused, so there is one place to change it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The macOS base preset keeps a fixed minimum macOS version (Priority: P1)

A maintainer who edits `CMakePresets.json` learns at once, from a named failing test, if the macOS base preset no longer
states the minimum macOS version its binaries need.

**Why this priority**: It is AC-1, the reason the id exists.

**Independent Test**: Run `backlog.r8_505.ac01` on the repository file (pass) and on planted copies (each fails).

**Acceptance Scenarios**:

1. **Given** the repository `CMakePresets.json`, **When** `backlog.r8_505.ac01` runs, **Then** it passes and prints the
   deployment target it found (26.0).
2. **Given** a planted copy with `CMAKE_OSX_DEPLOYMENT_TARGET` removed from `macos-base` (the MG-983 passed state),
   **When** the check reads it, **Then** it refuses it with a message naming the preset and the missing key.
3. **Given** a planted copy whose value is not a dotted version (for example `latest`) or whose major version is below
   26, **When** the check reads it, **Then** it refuses it.
4. **Given** a planted copy whose `macos-base` description no longer names the value, **When** the check reads it,
   **Then** it refuses it (the reason for the value must stay written beside it).

---

### User Story 2 - Every macOS preset gets the target, no other platform does (Priority: P1)

The same maintainer learns from a second named test if a macOS preset stops inheriting the base, overrides or clears the
deployment target, or if a Windows or Linux preset starts setting it.

**Why this priority**: It is AC-2; it keeps the value effective on every macOS build and keeps Windows and Linux
configurations unchanged.

**Independent Test**: Run `backlog.r8_505.ac02` on the repository file (pass) and on planted copies (each fails).

**Acceptance Scenarios**:

1. **Given** the repository file, **When** `backlog.r8_505.ac02` runs, **Then** it passes and names the macOS presets it
   checked (at least `macos-appleclang` and `macos-appleclang-core`).
2. **Given** a planted copy where a Darwin-only preset sets `CMAKE_OSX_DEPLOYMENT_TARGET` to an empty value or another
   value, **When** the check runs, **Then** it refuses it.
3. **Given** a planted copy where a Darwin-only preset no longer inherits `macos-base` (directly or through a preset that
   does), **When** the check runs, **Then** it refuses it.
4. **Given** a planted copy where a Windows or Linux configure preset sets `CMAKE_OSX_DEPLOYMENT_TARGET`, **When** the
   check runs, **Then** it refuses it.

### Edge Cases

- A Darwin preset that inherits through another macOS preset (a chain) counts as inheriting `macos-base`.
- `inherits` given as a single string or as a list are both read.
- A preset with no `condition` that inherits `macos-base` is treated as a macOS preset.
- A planted copy that adds a new preset with its own Darwin condition but no `macos-base` in its chain is refused.
- A planted copy that is not valid JSON is refused with a parse message, never passed.
- The check never configures, builds or downloads anything; it only reads the file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `backlog.r8_505.ac01` MUST pass only when the hidden configure preset `macos-base` sets
  `CMAKE_OSX_DEPLOYMENT_TARGET` to a dotted version `MAJOR.MINOR` (optional `.PATCH`) with MAJOR >= 26, and its
  description contains that same value.
- **FR-002**: `backlog.r8_505.ac02` MUST pass only when every macOS preset (its own condition on `${hostSystemName}`
  equal to `Darwin`, or an `inherits` chain reaching such a preset) reaches `macos-base` through its `inherits` chain
  and every macOS preset other than `macos-base` sets no `CMAKE_OSX_DEPLOYMENT_TARGET` of its own (not even the same value), and when no other configure preset (Windows, Linux, gate) sets
  `CMAKE_OSX_DEPLOYMENT_TARGET`.
- **FR-003**: Each check MUST refuse every one of its planted copies, written to a scratch folder at test time from the
  repository file (no committed planted file), and MUST fail the test if any planted copy is accepted.
- **FR-004**: Each check MUST print one line naming what it found on success and the preset and reason on refusal, in
  the exact forms of contracts/deployment-target-check.md (`backlog.r8_505.acNN: OK (...)`, `FAIL acNN: <preset>: <reason>`).
- **FR-005**: The change MUST NOT alter `CMakePresets.json`, product code, CI workflows or any Windows or Linux build
  output; it adds only the two tests and their registration.
- **FR-006**: The tests MUST be build-independent (they read only the source tree) and MUST start with
  `cmake_minimum_required(VERSION 3.25)` (governance.cmake_script_policy).

### Key Entities

- **Configure preset**: an entry of `configurePresets` in `CMakePresets.json` with `name`, optional `hidden`,
  `inherits`, `condition`, `description` and `cacheVariables`.
- **Planted copy**: a modified copy of `CMakePresets.json` written in the test's scratch folder to show one fault.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both tests pass on the repository file at this feature's revision.
- **SC-002**: 100% of planted copies are refused: 4 for AC-1 (key removed, non-version value, major below 26,
  description without the value) and 4 for AC-2 (a child clears it, a child repeats the same value, a new Darwin preset
  outside the `macos-base` chain, a Windows preset setting it), as listed in data-model.md.
- **SC-003**: The diff of `CMakePresets.json` and of every file outside the new tests, their registration and this
  folder is empty.

## Assumptions

- Owner start: decisions 311 and 323 started group R7-G113; the lead binds the id in the ledger.
- AC-1 and AC-2 of the ledger have the same wording; this spec gives AC-1 the value and AC-2 the reach of the value,
  so the two tests check different things (lead default, reversible).
- 26 as the minimum major follows the preset's own description (libc++ `std::from_chars` for floating point); a later
  owner decision to lower it changes the test in a new id.
- The tests run in the Release product suite on every platform (they need no macOS host).
