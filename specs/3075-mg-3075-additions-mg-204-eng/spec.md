# Feature Specification: MG-3075 static-harmony finding and commentary limit asserted (additions to MG-204)

**Feature Branch**: `feat/r7-g056-evaluation` (spec folder `3075-mg-3075-additions-mg-204-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3075, additions to passed MG-204 (music theorist role). AC-1: the static-harmony
finding is not asserted by any test [research_a R-IDEA-6586]. AC-2: the 600-character commentary limit is not asserted;
a long commentary is never planted [research_a R-IDEA-6587]. Tests only, no behaviour change; mock providers only."

## Clarifications

### Session 2026-12-21

- Q: Should the commentary limit count characters or bytes when a commentary holds non-ASCII text? → A: Keep the
  passed behaviour (bytes of the UTF-8 text); this feature adds tests only, so the planted commentaries are ASCII and
  a change to count characters would be a new id.
- Q: Should the planted 9-bar hold be a new fixture file or text inside the test? → A: Text inside the test (MGL), so
  no fixture file or fixture hash changes.
- Q: Should the test also prove the static-harmony finding stays out of the warning count? → A: Yes: the warning
  count at limit 1 equals the warning count at the default limit (acceptance scenario 1.4).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A held chord is reported, and only past the limit (Priority: P1)

A musician asks the music theorist to review a song's harmony. When one chord is held for more bars than the review's
static-harmony limit, the review names that chord, where the hold starts and ends and how many bars it lasts, as an
information note (not a warning), so the musician can decide whether the drone is intended. A hold that is exactly at
the limit is not reported.

**Why this priority**: AC-1. The finding exists in the passed MG-204 review but no test proves it, so a regression
that drops or mis-counts it would pass unseen.

**Independent Test**: Review the MG-204 theorist fixture with different static-harmony limits, and a planted song
holding one chord for 9 bars under the default limit, and compare the findings.

**Acceptance Scenarios**:

1. **Given** the theorist fixture (its closing progression holds IV for two bars at bars 9-10 and again at 13-14),
   **When** it is reviewed with a static-harmony limit of 1 bar, **Then** exactly two `theory.static_harmony` findings
   appear, at bars 9 and 13, each on chord C, each an information note that is not counted as a warning, and each
   explanation states "held for 2 bars" and the bar range ("bars 9-10", "bars 13-14").
2. **Given** the same fixture, **When** it is reviewed with a limit of 2 bars or with the default limit of 8 bars,
   **Then** no `theory.static_harmony` finding appears (a hold equal to the limit is not reported).
3. **Given** a planted song that holds one chord for 9 bars, **When** it is reviewed with the default limit, **Then**
   one `theory.static_harmony` finding appears at bar 1 stating "held for 9 bars" and "bars 1-9"; the same song with
   the hold cut to 8 bars gives none.
4. **Given** the review's warning count, **When** static-harmony findings are added by a lower limit, **Then** the
   warning count is the same as at the default limit.

---

### User Story 2 - An over-long commentary is refused (Priority: P2)

When the optional provider commentary is enabled, the review keeps a commentary of at most 600 characters and refuses
a longer one, falling back to the offline review with a stated reason, so the person never receives an unbounded text.

**Why this priority**: AC-2. The limit exists in the passed review but no test plants a long commentary.

**Independent Test**: Run the review with a scripted mock provider answering a 600-character and a 601-character
commentary.

**Acceptance Scenarios**:

1. **Given** a scripted mock provider answering a commentary of exactly 600 characters (plain ASCII, so 600 bytes),
   **When** the review runs, **Then** that commentary is kept unchanged and the provenance is the mock source.
2. **Given** a scripted mock provider answering a commentary of 601 characters, **When** the review runs, **Then** the
   commentary is empty, the provenance falls back to offline with the reason "invalid commentary", and the findings
   are identical to the review without a provider.

### Edge Cases

- A hold equal to the limit is not reported; only a hold longer than the limit is (strict "more than").
- A hold that crosses a section boundary is counted as one hold of the same chord symbol.
- The commentary limit counts bytes of the answer text; the planted texts are ASCII, so bytes and characters agree.
- A refused commentary never changes the symbolic findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST assert the static-harmony finding on the MG-204 theorist fixture at limits 1, 2 and the
  default 8: the code, bars, chord, information severity, explanation (span and bar range) and that the warning count
  does not change.
- **FR-002**: A test MUST assert the static-harmony finding on a planted 9-bar hold under the default limit and its
  absence on an 8-bar hold.
- **FR-003**: A test MUST plant a 600-character commentary (kept) and a 601-character commentary (refused, offline
  fallback with reason "invalid commentary", findings unchanged) through a scripted mock provider.
- **FR-004**: No product behaviour, metric, CHART input, golden, fixture or fixture hash changes; the work adds test
  cases to the existing theorist test (`test_orch_theorist`) only, so no CTest name is added.
- **FR-005**: No live model or provider is contacted; only the scripted mock provider is used.

### Key Entities

- **Static-harmony finding**: `theory.static_harmony`, information severity, linked to the first bar and chord of a
  hold longer than the review's static-harmony limit.
- **Commentary**: optional text from a provider over the symbolic findings, at most 600 characters.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `test_orch_theorist` passes with the new cases (static harmony on the fixture, the planted hold and the
  commentary limit).
- **SC-002**: Planted fault 1: with the static-harmony check removed, the new static-harmony cases fail.
- **SC-003**: Planted fault 2: with the 600-character limit removed, the 601-character case fails.
- **SC-004**: Every existing `test_orch_theorist` case still passes and no golden or fixture file changes.

## Assumptions

- The default static-harmony limit stays 8 bars and the commentary limit stays 600 (MG-204 behaviour as passed).
- The planted hold is written inline in the test as MGL text; no new fixture file is added.
- Planted faults are checked by a temporary local edit that is reverted and never committed.
