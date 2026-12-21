# Feature Specification: MG-2965 FluidSynth additions: proofs for the approved backend and a render evidence report

**Feature Branch**: `feat/g-engines-7` (spec directory `2965-mg-2965-additions-mg-098-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2965, rule-8 additions to passed MG-098 (full review r8_covered R-IDEA-6199 and R-IDEA-6202). AC-1: user-installed
FluidSynth backend, SHA-256 per-user approval, single-threaded reproducible renders, absolute-path DLL loading. AC-2: render
evidence report with identical re-render hash; oracle: mock load + re-render SHA equality against a differing render. The
ledger name also lists: oscillator fallback with a reason; an approval without a licence is refused.

## Clarifications

### Session 2026-12-21

Autonomous run: documented, reversible defaults, not owner approvals.

- Q: Over which bytes is a render fingerprint taken? → A: The interleaved 32-bit float samples in little-endian byte order, written out value by value (the same bytes on every supported platform); the sample rate, channels and frame count are recorded beside it, not hashed into it.
- Q: Does the report compare the two renders sample by sample when the fingerprints differ? → A: No; it records both fingerprints and frame counts and says "the second render differs from the first" (FR-003). Locating the first differing sample is a later id if wanted.
- Q: Which planted differing render is used? → A: A test backend that returns the same buffer with one sample changed on its second call, and the stand-in FluidSynth table without a fresh start per synthesizer (its oscillator phase carries over from the first render).

## Background

MG-098 decided on an optional, user-installed FluidSynth backend; MG-294, MG-514, MG-1347 and MG-3522 built it. Most of
AC-1 is therefore already in the product. This feature proves each part of AC-1 and of the name with a named existing test,
and builds what is missing: a render evidence report that shows a render can be reproduced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A render can be shown to be reproducible (Priority: P1)

A musician (or a reviewer of a run) wants evidence that the sampled sound of a song does not change from one render to the
next: the same song, rendered twice with the same instruments, gives the same samples. The report names the instruments
(backend, SoundFont file name, its SHA-256 and licence) and the fingerprint of each render.

**Why this priority**: AC-2 is the only part of the item that does not exist yet.

**Independent Test**: render a song twice through the in-process stand-in of the FluidSynth library and once through a
planted backend whose second render differs.

**Acceptance Scenarios**:

1. **Given** the stand-in FluidSynth table that starts each synthesizer fresh, **When** the report is made for a song,
   **Then** both render fingerprints are equal and the report says reproducible.
2. **Given** a planted backend whose second render differs by one sample, or the stand-in table without a fresh start per synthesizer, **When** the report is made, **Then** the two
   fingerprints differ and the report says not reproducible, with the reason.
3. **Given** a backend that cannot render (unavailable), **When** the report is made, **Then** it fails with the backend's
   own error and no report is made.
4. **Given** the built-in oscillator, **When** the report is made, **Then** it is reproducible and names no SoundFont.

### User Story 2 - Every promise of AC-1 is proved by a named test (Priority: P1)

**Independent Test**: the proof table of this feature names, for each part of AC-1 and of the name, the test that proves it,
and each named test exists and passes.

**Acceptance Scenarios**:

1. **Given** the proof table, **When** it is read, **Then** each of user-installed library, SHA-256 approval, one-core
   render, absolute library path, oscillator fallback with a reason and licence-less approval refused has a test.
2. **Given** a SoundFont manifest whose approved entry has no licence (empty or "unknown"), **When** it is read, **Then** it
   is refused with soundfont.bad_entry (new test in this feature, besides the existing approval-recording test).

### Edge Cases

- A song without notes: both renders are the tail of silence; the report is reproducible.
- Renders of different lengths are not reproducible (fingerprints differ).
- The fingerprint is over the sample values exactly as rendered (32-bit floats, interleaved), so a difference of one sample
  changes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A render evidence report MUST render one song twice with one backend and the same render options, and record
  for each render the SHA-256 of its samples, the sample rate, channel count and frame count.
- **FR-002**: The report MUST record the backend name used for the song (the name recorded with renders), and the SoundFont
  file name, SHA-256 and licence when the backend plays a SoundFont (absent for the oscillator).
- **FR-003**: The report MUST say reproducible exactly when the two fingerprints are equal; otherwise it MUST say not
  reproducible with the reason "the second render differs from the first".
- **FR-004**: A render failure MUST be returned as the backend's own error; no partial report is made.
- **FR-005**: The report MUST have a JSON form with the schema id mg.render_evidence/1 and no paths or time stamps.
- **FR-006**: The report MUST be computed without Qt, network or file access (core library).
- **FR-007**: A manifest whose approved entry lacks a licence MUST be refused with soundfont.bad_entry (existing behaviour,
  proved by a new test).
- **FR-008**: The proof table (contracts/proof-table.md) MUST name a passing test for each AC-1 part and each name item.
- **FR-009**: Default songs, renders, goldens and existing outputs stay byte-identical; the report is new and opt-in.

### Key Entities

- **Render fingerprint**: SHA-256 of the samples, sample rate, channels, frames.
- **Render evidence**: backend name, optional SoundFont (name, SHA-256, licence), two fingerprints, reproducible, reason.

## Success Criteria *(mandatory)*

- **SC-001**: With the fresh stand-in library, 2 of 2 fingerprints are equal and the report says reproducible.
- **SC-002**: The planted differing render is reported not reproducible (100% of runs).
- **SC-003**: 6 of 6 AC-1 and name items map to a named passing test.
- **SC-004**: No existing golden, fixture or default output changes.

## Assumptions

- A real FluidSynth library and SoundFont are never used by the tests (stand-in table only, no download, no spend).
- Reproducibility across machines is out of scope; the report proves reproducibility on one machine and build.
- The report is a library function for the render paths and tests; a command that writes it is a later id if wanted.
- Dependency: MG-098 and MG-294 passed.
