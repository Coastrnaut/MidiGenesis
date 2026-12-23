# Feature Specification: Form returns across instruments, open prechorus endings and labelled form estimates (MG-2376)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2376-mg-2376-extends-mg-214-form-specialist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2376 (R8-103; units CX008-0065, P-E-0154, RR19-0006, research_a R-IDEA-6572), a rule-8 addition to the
passed MG-214 form specialist, started under owner decisions 311 and 323 (scheduling group R7-G061, evaluation).
AC-1: detect a theme return after an instrument (coda) change, reported in the adherence CLI output. AC-2: build a
prechorus without tonic closure (song.mid). AC-3: assert that the registry form metrics the form review reports are
labelled as estimates.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: What counts as an "instrument change": a different track, or a program change inside one track? → A: A different
  pitched track. A program change inside one track is already a same-track comparison that MG-214 handles; the new item
  compares across track pairs, so both cases are met.
- Q: Which brief routes accept `theme_return`? → A: The JSON brief (`midigenesis.brief/1` sections) only. An MGL plan
  brief has no such statement; adding one would change the MGL language and is out of scope (a later id).
- Q: Which chord replaces the tonic in the open device, in major and in minor? → A: The roman numeral `V` in both modes
  (the major dominant, the usual half cadence); with a half-cadence goal at that harmony bar so MG-152's cadence check
  holds.
- Q: What is the exact estimate label? → A: `metrics_label` = "registry estimates (MG-273 metrics), not quality or
  listening", a fixed string; a test compares it exactly.
- Q: Does the new item appear in `--findings` too? → A: No. It is an adherence item only; the findings list is
  unchanged.

## Background

MG-214 compares sections track by track: a section whose material returns on a *different* instrument (for example the
opening piano theme restated by strings in the coda) has no pitched track in common with the reference and is
classified as contrast. The MG-271 structure adherence can only see a return through a motif tag, which an imported
MIDI file never carries. MG-214 also has no way to ask for a section (typically a prechorus) that deliberately ends away
from the tonic so the next section lands. Finally the form review reports six registry metric values with no label, and
no test asserts that they are presented as estimates rather than quality.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See a theme return that moved to another instrument (Priority: P1)

A producer checks a finished song against a brief that says "the coda returns the opening theme". In the song the
theme moved from the piano to the strings in the coda. The adherence report says the theme returns, names the track
that carries it in the coda and the track it came from, and gives the similarity.

**Why this priority**: AC-1; without it a correct arrangement is reported as a missed return.

**Independent Test**: a hand-built score with sections A (piano theme), B (new material), coda (the same theme on a
string track, transposed, piano silent); `midigenesis adherence` with a brief stating `theme_return: "A"` for the coda
reports the item as met with carrier `strings` and source `piano`.

**Acceptance Scenarios**:

1. **Given** the score above, **When** adherence runs with a brief whose coda section states a theme return of A,
   **Then** the item `section.theme_return` is met, names the carrier and source tracks and reports a similarity of at
   least 0.8.
2. **Given** the same brief on a score whose coda holds unrelated material, **Then** the item is reported not met with
   the best similarity found and the best pair of tracks.
3. **Given** a brief without `theme_return`, **Then** the adherence JSON is byte-identical to the output before this
   feature.
4. **Given** a `theme_return` naming a section that does not exist or comes later, **Then** the brief is refused with a
   validation error and exit code 5.

---

### User Story 2 - Plan a prechorus that ends without tonic closure (Priority: P1)

The producer asks the form specialist for an "open" candidate on the prechorus: the prechorus must end away from the
tonic so the chorus arrives as a release. The candidate is a plan revision; its dry run is checked, and the exported
song.mid ends the prechorus on a non-tonic chord while every other section's notes stay unchanged.

**Why this priority**: AC-2; a pop form asks for this in almost every song and MG-214 cannot plan it.

**Independent Test**: an inline MGL plan whose prechorus harmony ends on `I`; the open candidate's revised plan compiles,
the last chord of the prechorus in the realised score has a root other than the key's tonic, and the notes outside the
prechorus are identical.

**Acceptance Scenarios**:

1. **Given** a plan whose prechorus harmony ends on the tonic, **When** an open candidate is asked for the prechorus,
   **Then** one confirmed candidate is returned whose prechorus ends on the dominant (half cadence) and the exported
   song.mid shows that chord in the prechorus's last bar.
2. **Given** a prechorus that already ends away from the tonic, **Then** the request is refused with
   `orch.form.bad_request` ("already open").
3. **Given** a locked prechorus section or a locked harmony bar at its end, **Then** the request is refused with
   `orch.form.locked`.
4. **Given** a harmony shared by the prechorus and other sections, **Then** only the prechorus gets the revised ending;
   the other sections' notes are identical before and after.

---

### User Story 3 - Form metrics are labelled as estimates (Priority: P2)

Whoever reads the form review (a person, the CLI or an agent) sees the reported registry form metrics labelled as
model estimates, not as quality or listening results.

**Why this priority**: AC-3; the rule exists in MG-214's spec but no test asserts it.

**Independent Test**: the form review JSON of a fixture holds a `metrics_label` that says the values are registry
estimates, and the metric values themselves equal the metric registry's values on the same score.

**Acceptance Scenarios**:

1. **Given** any form review with at least one known metric, **Then** its JSON carries the estimate label next to the
   metrics and the values are unchanged.
2. **Given** a review with no known metric, **Then** the label is still present and the metrics object is empty.

### Edge Cases

- A return carried by several tracks: the best pair (highest similarity, then the earliest track order) is reported.
- Drum and percussion tracks are never compared (as in MG-214).
- A coda shorter than the reference: only the shared bars are compared (MG-214 rule).
- A section with no pitched note: the theme-return item is not met with "no pitched notes".
- Open candidate on the last section of the piece: refused with `orch.form.bad_request` (an open ending of the piece is
  the MG-152 open-ending constraint, not a form device).
- Open candidate on a section whose harmony ends in a non-roman absolute chord: the root is compared with the key's
  tonic pitch class; the revision writes the dominant as a roman numeral.
- Stored projects and songs replay unchanged; briefs and plans without the new fields take the old route.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The JSON brief MUST accept an optional per-section `theme_return` naming an earlier
  section; absent, the output is unchanged.
- **FR-002**: Adherence MUST report a soft item `section.theme_return` comparing the section with the named section
  over every pair of pitched tracks (source track in the reference, carrier track in the target) with the MG-214
  transposition-invariant event similarity; met when the best pair reaches 0.8.
- **FR-003**: The item MUST name the carrier track, the source track, the best similarity (4 decimals) and whether the
  return is exact (absolute pitches equal).
- **FR-004**: A `theme_return` naming an unknown, the same or a later section MUST be refused as a brief validation
  error (exit 5).
- **FR-005**: The form specialist MUST offer a fifth device, `open`, valid for a non-final section whose harmony ends on
  a chord rooted on the key's tonic.
- **FR-006**: The open candidate MUST be a plan revision that gives the target section its own copy of its harmony
  with the final bar's chord replaced by the roman numeral `V` (both modes) and a half-cadence goal at that bar; other sections keep the original
  harmony.
- **FR-007**: The open candidate MUST be confirmed only when its dry run compiles, the last chord of the target section
  in the realised score (the chord event that starts last inside the section) is not rooted on the tonic of the key in
  force at the section's last bar (MG-152 modulations included), and every note outside the target section is unchanged.
- **FR-008**: Locked sections or locked harmony bars at the target's end MUST refuse the open device with
  `orch.form.locked`; a section already ending away from the tonic, the last section, and a section without harmony
  MUST be refused with `orch.form.bad_request`.
- **FR-009**: The form review JSON MUST carry `metrics_label` with the fixed text "registry estimates (MG-273 metrics), not
  quality or listening"; metric ids and values MUST be unchanged.
- **FR-010**: The four existing devices, the MG-214 roles, scheme, findings and metric values MUST be unchanged.
- **FR-011**: No metric registry row is added, no metric value or stored score changes, and nothing the CHART reads
  changes.
- **FR-012**: Everything is offline and deterministic; tests use no provider and no spend (the MG-214 scripted mock
  only for commentary).

### Key Entities

- **Theme-return request**: section label plus the earlier section it should restate.
- **Theme-return item**: met flag, carrier track, source track, similarity, exact flag, section region.
- **Open candidate**: target section, revised plan text, dropped final chord, new final chord, confirmation.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted cross-instrument fixture the theme-return item is met; with MG-214 behaviour restored
  (per-track comparison only) the test fails.
- **SC-002**: On the prechorus fixture (with a bass track playing chord roots) the open candidate is confirmed; re-reading
  the exported song.mid, the lowest note starting in the prechorus's last bar has the dominant's pitch class (the tonic's
  before the revision); with the device removed the test fails.
- **SC-005**: The theme-return item over a 200-bar, 16-track score completes in under 1 second on the machine of record.
- **SC-003**: The form review label test fails when the label is removed and passes with unchanged metric values.
- **SC-004**: All MG-214 form tests and the existing adherence goldens pass unchanged.

## Assumptions

- The similarity threshold 0.8 and shared-bar rule are MG-214's; no new threshold is introduced.
- The adherence output and the form review are not read by the CHART (checked: no file in src/analysis chart modules
  reads either), so no research ruling is needed.
- Splitting: the three ACs are independent; estimated 1.5 h (AC-1), 1.5 h (AC-2), 0.5 h (AC-3).
