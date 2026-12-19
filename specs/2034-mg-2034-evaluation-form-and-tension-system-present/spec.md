# Feature Specification: Section evaluation details shown in full (MG-2034)

**Feature Branch**: `feat/g018-evaluation`
**Created**: 2026-12-19
**Status**: Draft
**Input**: Ledger MG-2034 (evaluation: form and tension, system: present; source CAP-0452). AC-1 segmentation source and
contributions shown; AC-2 excluded and tied sections listed; AC-3 repeatability contract per artifact; AC-4 a value next
to its threshold is never rounded onto it.

## Clarifications

### Session 2026-12-19

- Q: Which artifact kinds carry a contract? → A: A fixed list by file kind: `.mid` (song MIDI) is `canonical_notes`; `.json` (reports, manifests), `.mgl` (plans), `.csv` and `.txt` (indexes, logs of record) are `byte_identical`; any other kind is reported as having no contract, never compared silently.
- Q: When are two section shares "tied" at the minimum? → A: When their shares are exactly equal as computed (same strong and chord-tone counts ratio); no tolerance, matching the metric's strict comparison.
- Q: Which decimals count as "normal" for the threshold printer? → A: The caller passes them (two in the planted cases); extra decimals are added one at a time up to 6.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Section contrast shows how it was measured (Priority: P1)

A person reading `song.section_contrast` sees one number. They cannot tell whether it came from the declared sections or
from 8-bar blocks used because the song declares fewer than two sections, or which pair of segments drove it.

**Independent Test**: `backlog.cap_0452.ac01_show_declared_fallback_segmentation`.

**Acceptance Scenarios**:

1. **Given** a song with three declared sections, **When** the section contrast report is made, **Then** it says the
   segmentation source is `declared`, lists the sections, and gives each consecutive pair's density, register and parts
   contributions and their pair contrast; the mean of the pair contrasts equals the `song.section_contrast` value.
2. **Given** a 24-bar song without sections, **When** the report is made, **Then** the source is `fallback_8_bar_blocks`
   with three blocks, and the mean again equals the metric value.
3. **Given** a song too short for blocks, **When** the report is made, **Then** the source is `none` with the metric's
   unknown reason and no pairs.

---

### User Story 2 - Section chord fit lists excluded and tied sections (Priority: P2)

`song.melody_fit_section_min` names one weakest section; sections with too few strong-beat melody notes are left out
silently, and when two sections tie at the minimum only the first is named.

**Independent Test**: `backlog.cap_0452.ac02_show_excluded_section_tied_candidate`.

**Acceptance Scenarios**:

1. **Given** a song with a section holding fewer than four strong-beat melody notes, **When** the section fit report is
   made, **Then** that section is listed as excluded with its count and the reason.
2. **Given** two sections with the same lowest share, **When** the report is made, **Then** both are listed as tied at
   the minimum, and the minimum equals the metric value.

---

### User Story 3 - Each artifact says how it repeats (Priority: P3)

Reproduction checks compare every output byte for byte, so a MIDI file whose notes are equal but whose bytes differ
(for example in event order at one tick) is reported as not repeatable.

**Independent Test**: `backlog.cap_0452.ac03_show_repeatability_contract_artifact`.

**Acceptance Scenarios**:

1. **Given** the list of artifact kinds, **When** it is read, **Then** each kind declares `byte_identical` or
   `canonical_notes`.
2. **Given** two MIDI files with the same notes in a different byte order, **When** they are compared under the MIDI
   contract, **Then** they are repeatable; compared byte for byte they would differ.
3. **Given** two MIDI files whose notes differ, **When** compared, **Then** they are not repeatable and the first
   difference is named.
4. **Given** two JSON reports that differ in one byte, **When** compared under `byte_identical`, **Then** they are not
   repeatable.

---

### User Story 4 - A value near its threshold is printed beside it (Priority: P4)

A value of 0.0496 against a 0.05 lower threshold prints as 0.05 at two decimals and reads as passing.

**Independent Test**: `backlog.cap_0452.ac04_show_threshold_beside_near_threshold`.

**Acceptance Scenarios**:

1. **Given** value 0.0496 and threshold 0.05 at two decimals, **When** printed, **Then** the text shows enough decimals
   to tell them apart (0.0496) beside the threshold and says the value is below it.
2. **Given** value 0.0731 and threshold 0.05, **When** printed, **Then** two decimals are kept (0.07) with the
   threshold beside it.
3. **Given** a value exactly equal to the threshold, **When** printed, **Then** it is printed at the normal decimals and
   said to be at the threshold.

### Edge Cases

- A segment without onsets is skipped (as the metric does) and listed as skipped in the contrast report.
- Without a chord map the fit report gives the metric's unknown reason and no sections.
- The threshold printer never uses more than 6 decimals; values that only differ beyond that are printed at 6 decimals.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The section contrast report MUST state the segmentation source (`declared`, `fallback_8_bar_blocks` or
  `none`), list the segments with their bars, and list each measured consecutive pair with its density, register (null
  when either side has no pitched onset) and parts contributions and the pair contrast.
- **FR-002**: The mean of the pair contrasts MUST equal the `song.section_contrast` value (within 1e-12) whenever that
  metric is known.
- **FR-003**: The section fit report MUST list every declared section with its strong-beat melody notes and chord-tone
  notes, mark the sections with fewer than four strong-beat melody notes as excluded, and list every qualifying section
  whose share equals the minimum as tied; the minimum MUST equal `song.melody_fit_section_min` when known.
- **FR-004**: Every artifact kind the reproduction checks compare MUST declare one contract, `byte_identical` or
  `canonical_notes`; the list is fixed and readable (kinds in Clarifications); an unlisted kind has no contract and is
  refused by the checker.
- **FR-005**: The repeatability checker MUST compare two copies by the declared contract: bytes for `byte_identical`;
  for `canonical_notes`, the notes of both files (track, start, duration, pitch, velocity, channel) sorted the same
  way, plus tempo, meter and key events; it MUST name the first difference.
- **FR-006**: A value printed beside a threshold MUST use the normal decimals unless the rounded value equals the rounded
  threshold while the value differs from it; then it MUST use the fewest extra decimals (up to 6) that tell them apart,
  and say whether the value is below, at or above the threshold.
- **FR-007**: Metric values, metric ids, the registry and the CHART MUST NOT change; the reports are read-only.

### Key Entities

- **Section contrast report**: source, segments, pairs (from, to, density, register, parts, contrast), value, unknown reason.
- **Section fit report**: sections (label, strong, on, share, excluded), minimum, tied labels, unknown reason.
- **Artifact contract**: kind, contract, what is compared.
- **Threshold text**: value text, threshold text, relation.

## Success Criteria *(mandatory)*

- **SC-001**: For the planted declared and fallback songs the report mean equals the metric value (2 of 2).
- **SC-002**: The planted excluded section and both tied sections are listed (3 of 3).
- **SC-003**: The note-equal reordered MIDI pair passes under its contract and fails byte for byte; the note-changed pair
  fails (2 of 2 correct verdicts).
- **SC-004**: 0.0496 against 0.05 is never printed as 0.05; all three planted threshold cases print as specified.

## Assumptions

- The reports are library functions with canonical JSON; no CLI or MCP output changes in this feature.
- The fit report uses the same melody tracks, chord-at, chord-tone and strong-beat rules as the metric; the contrast
  report uses the metric's segments.
- Carried ids from the merge plan are not in scope: the plan is not yet applied in the ledger.
