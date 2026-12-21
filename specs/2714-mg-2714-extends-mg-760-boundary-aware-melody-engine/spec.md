# Feature Specification: Engines know where phrases and sections end, and use it

**Feature Branch**: `feat/g-engines-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2714 (extends MG-760): "AC-1: boundary-aware as default (opposite in FR-001); phrase ends to engines and
realised-melody seam check; phrase-end and general position-response check (residual after MG-760) | AC-2: Boundary
duration assertion is not pitch membership [covered RR10-0037] | AC-3: direct linkage of no-oracle dependency assertion
[covered]". Drafted tests `backlog.r8_441.ac01`, `.ac02`, `.ac03`.

## Clarifications

### Session 2026-12-20

Autonomous run: the answers are reversible defaults, not owner approvals.

- Q: Does the boundary-aware mode become the default? → A: No. The drafted condition is "After E17 supports it". The
  registered E17 run was null: estimate 0, interval [0, 0], raw p 1, and 0 of 24 songs differed on its primary measure
  (research/paper, results/E-17/result.md). Lead decision 322 (reversible): the default stays; the flip is parked until
  there is new evidence or an owner decision. MG-760's FR-001 keeps holding.
- Q: What is an engine told? → A: The first bar and length of its section, the section's place in the song, and each
  phrase end that the plan declares with `CADENCE` (start, end, kind, target notes). A phrase end that the plan does not
  declare is not told; this feature does not guess one.
- Q: What is the seam check on? → A: On the notes of the compiled song, measured by the existing seam report and by a
  second reading of the notes in the test itself.
- Q: May an engine use the seam report? → A: No. MG-760's rule that generators never call the held-out measures stays,
  with its own test.
- Q: Which engines respond? → A: Stated as found: the phrase engines respond to declared phrase ends in the default
  mode; other lead engines respond only through the boundary-aware mode. No engine is changed here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engines are told where phrases and sections end (Priority: P1)

A maintainer wants proof that the plan's section and phrase ends reach each engine, and that the melody that comes out
closes at those places.

**Why this priority**: Without the facts an engine cannot respond.

**Independent Test**: Compile a two-section plan with an engine that records what it is told, then with a real one.

**Acceptance Scenarios**:

1. **Given** two eight-bar sections over a four-bar harmony with a cadence, **When** it is compiled with a recording
   engine, **Then** the engine was told both sections (first bar, length, place) and the four phrase ends at bars 4, 8,
   12 and 16.
2. **Given** the same plan with a phrase engine, **When** the finished melody is measured, **Then** at the seam between
   the sections the last melody note is the tonic and lasts until the seam.
3. **Given** the plan without the cadence, **When** it is measured, **Then** the check is able to fail: at least one of
   the tried seeds misses.

---

### User Story 2 - The content responds to the position (Priority: P1)

A maintainer wants proof that the notes follow the declared position and are not the same whatever the place.

**Why this priority**: It is the third drafted test.

**Independent Test**: Compile the same plan and seed with phrase ends at different places and compare the notes.

**Acceptance Scenarios**:

1. **Given** the same seed with and without a declared phrase end, **When** compiled, **Then** only the last two
   notes of a phrase differ (the closing note and the note that leads to it), and the closing note is a target note held
   to the end of the phrase.
2. **Given** a phrase end each four bars and one each eight bars, **When** compiled, **Then** the long closing note is at
   bars 4 and 8 in the first and at bar 8 only in the second.
3. **Given** planted notes that ignore the declared phrase ends, **When** the same check runs, **Then** it reports them.
4. **Given** a lead engine that is not a phrase engine, **When** compiled from a plan without
   phrase ends, **Then** the boundary-aware mode closes every section and the default mode does not (default unchanged).

### Edge Cases

- No `CADENCE` in the plan: the list of phrase ends is empty; the section facts are still given.
- One section: no seam; the seam report has no boundary.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The default engine mode MUST stay `default`; no compiled output changes.
- **FR-002**: A check MUST show that an engine receives the first bar, length, index and number of sections, and every
  declared phrase end inside its section with its start, end and target notes.
- **FR-003**: A check MUST measure the finished melody at the section seam: closing note is the tonic and lasts to the
  seam, by the seam report and by an independent reading.
- **FR-004**: A check MUST show that notes change only at the declared phrase ends, that the change is a target note
  held to the end, and that moving the phrase end moves the change.
- **FR-005**: The check of FR-004 MUST report planted notes that ignore the declared phrase ends.
- **FR-006**: The parts marked covered MUST be verified against their tests and cited in `research.md`.
- **FR-007**: The null result of E17 MUST be stated, and the default flip MUST be proposed as a parked split.

### Key Entities

- **Phrase end**: a `CADENCE` point: start and end of the arrival chord, kind, target notes.
- **Seam**: the border between two sections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 sections and 4 of 4 phrase ends are told exactly.
- **SC-002**: For five seeds, 5 of 5 seams close on a tonic held to the seam with declared phrase ends.
- **SC-003**: For five seeds, 0 notes outside the cadence chords differ between the plan with and without phrase ends.
- **SC-004**: The planted engine is reported; 0 product outputs change.

## Assumptions

- The closing check shows that a rule is applied, not that the music is better. No listening was done and no claim is
  made; E17 gives no support for one.
- MG-760's folder is not changed.
