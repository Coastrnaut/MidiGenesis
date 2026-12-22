# Feature Specification: Motif report finds returns and refuses distractors (MG-3046)

**Feature Branch**: `feat/g-engines-6`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3046, capability evaluation-metrics / motif report; three asks (CX015-0476, CX016-0029, CX016-0175)
with one oracle: "transposed, inverted and rhythm-altered returns found; distractors not matched"; a planted run where it
does not hold must be rejected.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Where do the distractors sit? → A: In the same song, on two tracks of their own (keys and guitar), each in its own two bars, never overlapping a real return or the source.
- Q: Which rhythm alteration is the real rhythm-altered return? → A: The theme's pitches in order with other durations (dotted quarter, eighth, half, quarter, quarter), as in MG-1480's bass return.
- Q: How far is the transposed return moved? → A: Up a fifth (+7 semitones), in the lead after the source.
- Q: The first run showed 15 fragment hits (two-note pieces of the theme, type fragmented or inverted_fragmented) in the
  returns and in every distractor. Are fragments returns? → A: No. A return restates the whole theme (transposed, inverted,
  re-rhythmed, varied, augmented, diminished, reharmonised, exact); a fragment is development and stays in the report as
  such. The report gets a named returns view (its whole-theme hits, source excluded); the report and the detector are
  unchanged, and the oracle reads the returns view. The many two-note fragments are reported to the lead as a follow-up
  (a larger minimum fragment would change MG-680 output and needs its own id).
- Q: What counts as a hit "inside a distractor span"? → A: Any hit whose start tick lies in [distractor start, distractor end).

## What already exists (MG-1480, MG-680, MG-687)

- The theme search (`midigenesis.theme_search_report.v1`) finds a theme in every track and voice, directly (the MG-680
  types: exact, transposed, re_rhythmed, varied, fragmented, augmented, diminished, reharmonised) or inverted.
- `core.theme_search.transforms_and_roles` shows one transposed, one inverted and one re-rhythmed return and one
  unrelated pad line that is not matched.
- No check places look-alike distractors beside the real returns, and no check proves that the oracle itself rejects a
  run where a return is missed or a distractor is matched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Real returns are found among look-alikes (Priority: P1)

A composer asks the motif report where the opening theme comes back. The report lists the transposed, the inverted and the
rhythm-altered returns and none of the passages that only resemble the theme.

**Why this priority**: a report that also lists look-alikes would tell the composer the theme returns where it does not.

**Independent Test**: one planted song holds the theme, three real returns and six distractors on separate tracks and bars;
the report is compared with the expected return list.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the theme is searched, **Then** the report has a direct `transposed` hit at the
   transposed return, an `inverted` family hit at the inverted return and a direct rhythm-altered hit (`re_rhythmed`,
   `varied` or `augmented`/`diminished`) at the rhythm-altered return, each in its own track.
2. **Given** the same song, **When** the theme is searched, **Then** no return starts inside any distractor's span: same rhythm
   with another contour, same contour with other intervals, the retrograde, the theme's pitches shuffled, a one-interval
   near miss (the third interval changed by a semitone and the fourth by a tone) and a two-note fragment.
3. **Given** the report, **When** it is produced twice, **Then** both are byte-identical.

### User Story 2 - The oracle rejects planted failures (Priority: P1)

**Why this priority**: the ask requires that a run where the claim fails is rejected.

**Acceptance Scenarios**:

1. **Given** the planted song with the inverted return removed, **When** the oracle runs, **Then** it reports the missing
   inverted return.
2. **Given** the planted song with the retrograde distractor replaced by a real transposed copy, **When** the oracle runs,
   **Then** it reports a hit inside a distractor span.
3. **Given** the planted song with the rhythm-altered return replaced by its pitches in another order, **When** the oracle
   runs, **Then** it reports the missing rhythm-altered return.

### Edge Cases

- A distractor that the detector reads as a fragment of two notes: the theme search keeps MG-680's minimum, so a two-note
  passage is never a hit; the check records that.
- A hit in the theme's own source passage is the source, not a return.
- Hits of the inverted family that duplicate a direct hit are dropped by the theme search (MG-1480 FR-003) and not counted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One planted song, written in the check, holds the five-note theme, three real returns (transposed by a stated
  number of semitones, inverted, rhythm-altered with the same pitches) and the six distractors of US1-AS2, each in its own
  bars, in tracks of named roles.
- **FR-002**: The report offers its returns: every whole-theme hit (any type but fragmented or inverted_fragmented), the
  source excluded. An oracle compares those returns with the expected returns (track, start bar, family, allowed types) and the
  distractor spans, and lists every missing return and every return inside a distractor span.
- **FR-003**: The oracle passes on the real song and fails on each of the three planted runs of User Story 2.
- **FR-004**: The check runs as CTest `core.theme_search.returns_and_distractors`, Qt-free, offline; the theme search hits
  and the report JSON are unchanged (no golden or report change); the returns view is an addition.
- **FR-005**: If the theme search matches a distractor, the check fails and the finding is reported; no detector threshold
  is tuned to make the check pass.

### Key Entities

- **Expected return**: track, start tick, family (direct or inverted), allowed types.
- **Distractor**: name, track, span (start, end), what makes it a look-alike.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 real returns are found with an allowed type.
- **SC-002**: 0 of 6 distractors are matched by a return.
- **SC-003**: 3 of 3 planted runs are rejected.
- **SC-004**: No existing report, golden or test output changes.

## Assumptions

- "Motif report" is the theme search report of MG-1480, the report that names direct and inverted returns per track.
- The theme is original (C E G F D), no songs or artists.
