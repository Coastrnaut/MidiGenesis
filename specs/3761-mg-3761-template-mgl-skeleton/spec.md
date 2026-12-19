# Feature Specification: arrangement template writes an MGL skeleton

**Feature Branch**: `feat/mg-3756-3761-mgl-arrange`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3761 (owner decision 306, Music suggestion batch 4, MS-31; predecessor MG-3714). Music's
song-writing test drive of build-proto-f720663c14, finding S2 (WRITING-FINDINGS.md in MidiGenesis-tmp).

## Background

The arrangement template catalog holds ready song forms: sections with lengths, energies and the roles that play in
each. Only `generate --form` uses them. A writer starting an MGL song types every SECTION, TRACK and SECTIONS list by
hand.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Which command? → A: `midigenesis mgl scaffold --template ID [--key KEY] [--out FILE]`; ID is a template id or
  alias. Without `--out` the text goes to standard output.
- Q: What does the skeleton hold? → A: COMPOSITION (the template name), KEY (default C_MAJOR), TEMPO (the template's
  nominal tempo), METER (the template's metre), one SECTION per template section in order (name in capitals, its bars,
  TYPE from the template's section type, ENERGY), one `HARMONY main { I | IV | V | I }`, and one TRACK per role that
  plays anywhere in the template, with ROLE, the role's first fallback engine as ENGINE and a SECTIONS list when the
  role does not play in every section.
- Q: Templates without roles (the historical ones)? → A: "empty = all roles"; their skeleton gets drums, bass, piano
  and lead, playing in every section.
- Q: Is the text canonical? → A: yes, it is written by `mgl format`'s writer, so `mgl format --check` accepts it.
- Q: Unknown id? → A: exit 2 with the list of valid template ids.
- Q: How is `--key` written? → A: as in the KEY statement, for example `D_MINOR` or `F#_DORIAN`; it is checked by the
  same validation as the plan (an unreadable key: exit 2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start a song from a template (Priority: P1)

**Independent Test**: write the skeleton of every catalog template and validate it.

**Acceptance Scenarios**:

1. **Given** every template of the catalog, **When** its skeleton is written, **Then** `mgl validate` accepts it with
   no error.
2. **Given** `song_verse_chorus_short`, **When** the skeleton is written, **Then** its sections are INTRO, VERSE1, CHORUS1, VERSE2, CHORUS2, CHORUS3, OUTRO in the
   template order with bars [4,8,8,8,8,8,4], and the drums track does not play in the outro.

### User Story 2 - The skeleton composes (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted template's skeleton, **When** it is compiled, **Then** the song's sections are the template's
   sections in order with the same bars.
2. **Given** `mgl scaffold --template nonsense`, **When** it runs, **Then** it exits 2 and lists the template ids.

### Edge Cases

- A template label that is not a valid MGL name in capitals cannot happen (labels are `[a-z0-9_]+` and start with a
  letter); names are upper-cased.
- A role without a fallback engine (none in the catalog today) is left out of the skeleton.
- `--key` that is not a valid key: exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST turn an arrangement template into an MGL plan as described in the clarifications.
- **FR-002**: The plan MUST pass validation for every template in the catalog.
- **FR-003**: Compiling the plan MUST give the template's sections in order with the template's bars.
- **FR-004**: `midigenesis mgl scaffold --template ID [--key KEY] [--out FILE]` MUST print or write the canonical text;
  an unknown id gives exit 2 and the list of ids.

### Key Entities

- **Skeleton**: an MGL plan whose sections, energies and track sections come from one template.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 percent of the catalog templates give a skeleton that validates.
- **SC-002**: For the planted template, the compiled section list equals the template's labels and bars in order.

## Assumptions

- The skeleton is a starting point; the writer replaces the harmony and engines.
- Planted fixtures only.
