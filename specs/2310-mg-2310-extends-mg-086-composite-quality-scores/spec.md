# Feature Specification: MG-2310 lab rank warns when a genre weight profile does not match a song's GENRE

**Feature**: `2310-mg-2310-extends-mg-086-composite-quality-scores` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger AC-1 of MG-2310 (rule-8 addition to the passed MG-086, source R8-037): warn genre profile mismatch in
the rank view (`studio lab rank` output), test backlog.r8_037.ac01.

## Clarifications

### Session 2026-12-22

- Q: Where do the warning lines go relative to the existing summary lines? → A: After every existing summary line (profile
  disclosure, weights, previous-order lines), so the earlier lines keep their positions.
- Q: Is a warning given when the profile is a "previous" profile only (--previous-profile without --weight-profile)? → A: No;
  only the profile the ranking uses is compared.
- Q: Does a warning change the exit status or refuse the ranking? → A: No; exit status and ranking stay as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A mismatched profile is called out in the ranking (Priority: P1)

As a person ranking candidate songs with a genre weight profile, I want each candidate whose song records a different
GENRE to be named in the ranking's summary, so I know the profile's weights may not suit it (backlog.r8_037.ac01).

**Independent Test**: rank three candidates (GENRE jazz, GENRE techno, no GENRE) with the "techno" profile; the summary
holds one warning line for the jazz candidate and a count line; the ranking itself equals the run before this feature.

**Acceptance Scenarios**:

1. **Given** the three candidates and the "techno" profile, **When** they are ranked, **Then** the summary has the line
   `warning: <jazz id> records GENRE jazz, but the weight profile is "techno" (its weights may not fit this genre)` and
   `1 of 3 candidates record a GENRE other than the profile's`.
2. **Given** the same candidates, **When** ranked, **Then** the order, objectives and every field other than the summary
   equal the ranking without the warnings.
3. **Given** candidates that all record GENRE techno (or none), **When** ranked with "techno", **Then** no warning line
   appears.
4. **Given** any candidates ranked without a weight profile, **When** ranked, **Then** the report is unchanged (no
   summary at all, as before).

### Edge Cases

- GENRE written "Techno" vs profile "techno", or "lofi hiphop" / "Lofi-HipHop" vs profile "lofi_hiphop": no warning; case
  is ignored and spaces and hyphens count as underscores.
- A versioned profile ("industrial-v2") or a range profile ("range-techno") is compared by its genre part.
- A candidate without GENRE is never warned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a weight profile, each candidate whose song records a GENRE that differs from the profile's genre adds
  one summary line in candidate order: `warning: <id> records GENRE <g>, but the weight profile is "<p>" (its weights may
  not fit this genre)`.
- **FR-005**: The warning lines follow every existing summary line; only the profile given with --weight-profile is
  compared (a --previous-profile alone gives no warning); exit status is unchanged.
- **FR-002**: When at least one candidate is warned, a final line `<n> of <m> candidates record a GENRE other than the
  profile's` follows.
- **FR-003**: The profile's genre is its name without a leading "range-" and a trailing "-v<digits>"; both names are
  compared lowercased with spaces and hyphens as underscores.
- **FR-004**: The ranking, objectives, weight profile disclosure and every other field are unchanged; without a weight
  profile the report is byte-identical to today; no output field is added.

### Key Entities

- **Genre mismatch warning**: candidate id, recorded GENRE, profile name (one summary line).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_037.ac01 passes in the targeted run and the batch gate; the existing lab rank tests still pass.
- **SC-002**: 0 generated references, schemas or goldens change.
- **SC-003**: Planted fault caught: the warning removed (the MG-086/MG-1551 behaviour as passed) fails ac01.

## Assumptions

- The GENRE a song records is the one the MGL compiler keeps with the song (MG-1396).
- The warning is advice, never a refusal; the ranking still runs.
