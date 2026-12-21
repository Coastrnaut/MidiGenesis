# Feature Specification: Originality screen with approved references and measured error rates (MG-3807)

**Feature Branch**: `feat/g-originality-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3807, the rest of MG-2633 (AC-3, AC-5 and AC-6 there), on top of MG-669. "Error rates come from planted
synthetic pairs only."

## Clarifications

### Session 2026-12-21

Autonomous run: each question was answered with the recommended default, recorded as a reversible agent decision.

- Q: Is an unapproved reference skipped or is the run refused? → A: The run is refused, as before. A skipped reference
  would leave a "clear" that looks complete.
- Q: What counts as a copy in the planted pairs? → A: The song was built from a passage of the reference with at least 8
  notes and 8 beats, at any transposition, in any voice or track, with any rhythm, with at most a quarter of the notes
  changed or added. Anything else is no copy, also a shared figure below that size.
- Q: Which decision of the detector is measured? → A: The outcome of the whole report (hit or clear) at the default
  threshold, once per mode, one reference per pair.
- Q: Are the rates measured during each run? → A: No. The counts are published with the detector version and a test
  measures them again; a screen stays quick.
- Q: How many pairs? → A: 20 of each kind: 8 kinds with a copy (160 pairs) and 5 kinds without (100 pairs).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only approved references, each with its version (Priority: P1)

A person screens a song against references. Every reference that takes part is their own work or approved for this use.
The report names each reference, its version and who approved it, so that a later reader knows exactly what the song was
compared with.

**Why this priority**: a result against an unknown or unapproved text can be neither repeated nor used.

**Independent Test**: a list with one unapproved reference is refused before anything is compared; with approved
references the report names the reference and its version for each of them.

**Acceptance Scenarios**:

1. **Given** a list with an unapproved reference among approved ones, **When** the screen is started in any mode,
   **Then** it is refused, names the reference and gives no result.
2. **Given** approved references with a stated version, **When** the screen has run, **Then** the report gives the name,
   the version, the approval and who approved for each.
3. **Given** a reference without a stated version, **When** the screen has run, **Then** the report gives a version made
   from its notes, and two different texts of one name have different versions.

### User Story 2 - False hits and misses are counted apart (Priority: P1)

A person wants to know how far to trust "hit" and "clear". The screen was measured on made-up pairs of which it is known
whether one was copied from the other. The report gives the false hits among the pairs without a copy and the misses
among the pairs with a copy, the threshold used and the rule that says what counts as a copy.

**Why this priority**: one number of errors hides whether the screen cries wolf or stays silent.

**Independent Test**: measuring the made-up pairs again gives exactly the published counts, for every mode.

**Acceptance Scenarios**:

1. **Given** the published rates of a mode, **When** the made-up pairs are screened again, **Then** the false hits, the
   misses and both denominators are the same.
2. **Given** a report, **When** its rates are read, **Then** they say that they come from planted synthetic pairs and are
   not rates for real music.

### User Story 3 - The rates stand beside the hits (Priority: P1)

A person who reads the answer of the command, of the tool or of the exported file sees beside the hits which detector
version ran and how often it erred when measured.

**Why this priority**: a hit count alone looks more certain than it is.

**Independent Test**: each of the three product outputs has the detector name, its version and its rates.

**Acceptance Scenarios**:

1. **Given** a screen in any mode, **When** its output is read, **Then** the detector version and its error rates are in
   the same report as the hits.
2. **Given** a threshold of the caller's own, **When** the output is read, **Then** it says that the rates were measured
   at another threshold.

### Edge Cases

- No references: the rates are still given; the outcome stays "not screened".
- A background list (used for weighting only): the same approval rule as before.
- A detector change without a new measurement: the test of the rates fails.
- A stated version that is empty, or not one line of at most 128 characters: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The screen MUST refuse to run when any reference is neither the person's own work nor approved. It MUST do
  so before anything is compared, name the reference and give no partial result.
- **FR-002**: The report MUST give for every reference its name, its version, how it was approved and who approved it. A
  person who approved MUST be shown as "not named" when the list does not say.
- **FR-003**: The reference list of the command MUST be able to state the version and the approver of each reference; both are optional.
  Without a stated version the report MUST use one made from the notes of the reference, and say so.
- **FR-004**: The report MUST give the false hits with the number of pairs without a copy, and the misses with the number
  of pairs with a copy, never as one sum.
- **FR-005**: The report MUST give the threshold at which the rates were measured, whether the present run used it, and
  the rule that decides what counts as a copy.
- **FR-006**: The report MUST say that the rates come from planted synthetic pairs and are not rates for real music.
- **FR-007**: The rates MUST be given for the mode that ran, with the detector name and version, in the command, in the
  tool and in the exported file.
- **FR-008**: The published counts MUST equal a new measurement on the same pairs; a difference MUST fail a test.
- **FR-009**: The pairs MUST be synthetic, made for this measurement, and the same on every run. They MUST include kinds
  of copies that the screen is known to miss. Copies: exact, transposed, changed notes, other rhythm, inner voice, spread
  over two tracks, one short passage in a long song, added notes. No copies: unrelated, same scale, same rhythm, a shared
  passage below the minimum, a shared common figure. There MUST be 20 of each kind.
- **FR-010**: Hits, overlaps and outcomes MUST NOT change.

### Key Entities

- **Reference record**: name, version, where the version comes from, approval, approver.
- **Planted pair**: a song and a reference with the known answer "copy" or "no copy" and a kind.
- **Error rates**: per mode: false hits of pairs without a copy, misses of pairs with a copy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 comparisons take place in a run whose list has an unapproved reference.
- **SC-002**: 100% of the references in a report have a version.
- **SC-003**: A new measurement gives the published counts for all three modes, with 0 differences.
- **SC-004**: All three product outputs carry the detector version and the rates.
- **SC-005**: Hits, overlaps and outcomes of the existing tests are unchanged.

## Assumptions

- The approval rule is the one of MG-669: "original" or "approved:" with a note. The product cannot check an approval; it
  records what the person states.
- The number of pairs is small and made up; the rates describe the detector on these kinds of pairs only.
- The window of the studio is MG-3808.
