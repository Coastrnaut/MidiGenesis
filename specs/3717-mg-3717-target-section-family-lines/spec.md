# Feature Specification: target check and target score name the section where a low family is lowest

**Feature Branch**: `feat/mg-3716-3718-v4-gates`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3717. target check and target score report, for each graded family, the sections (or
8-bar blocks) where that family's terms are lowest relative to the parent, as located lines: family, section, terms,
direction; in text and JSON. AC-1: target check prints one 'family F low in section S' line per family below its
threshold with the section and terms. AC-2: the JSON has a per-section family array. Tests cli.target_section_lines."

## Background

In the v4 pilot Music saw only song-level family scores ("FAMILY LOW: hook_development ..."). A whole-song family score
does not say where to edit. Located lines let an edit go to the section that pulls the family down.

## Clarifications

### Session 2026-12-18

- Q: Which families get a located line? → A: Those whose song-level status is "scored" and whose score is below the rules
  threshold; dropped or unknown families get none.
- Q: Which song's lines does `target check` print as text? → A: V4's only (the child being judged); the JSON carries
  `low_sections` for both songs, V1's without a `v1_score`.
- Q: How is the excerpt's timing built? → A: The tempo and metre in force at the section's first bar, a single section
  covering it, the key of the song, and each chord overlapping the section clipped to it and shifted with it; notes that
  start inside the section, shifted, and cut at its end.
- Q: How are numbers and an empty term list printed? → A: Scores with three decimals; when no term in the section scores
  below 1, the line ends with `terms: none`.
- Q: How are the families of one section ordered and its terms listed in JSON? → A: The six CHART families in their fixed
  order; each lists all its graded terms in rules order with score (null when unknown) and direction.

### Session 2026-12-19

Note: research 2026-12-19 condition 2: descriptive direction words (MG-3717 merges under owner decision 309 only if the
lines describe and never instruct; CHART stays report-only until a re-lock).

- Q: Which word does each term carry in the located lines and the JSON `direction` field? → A: A descriptive state,
  never an instruction verb: "low" for a lower-side term (its value sits under the term's lower side) and "high" for an
  upper-side term (its value sits over its upper side); no "fix", "raise", "lower" or "target" verbs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A located line for each low family (Priority: P1)

Music runs `target check V1 V4`. For every CHART family whose song-level score in V4 is below the rules threshold, the
text report prints one line naming the section where that family scores lowest in V4, its bars, V4's family score
there, V1's family score in the same section, and the family's terms there that fall short, each described as low or high
(where its value sits against the term's side; a description, never an instruction).

**Why this priority**: it turns a song-level verdict into a place to edit.

**Independent Test**: a check on a fixture pair where one family is below the threshold prints exactly one
`family F low in section S` line for it, naming the section and at least one term with a direction.

**Acceptance Scenarios**:

1. **Given** a V4 whose family F scores below the threshold, **When** `target check` runs, **Then** the text report has
   exactly one line `family F low in section S "<name>" (bars a-b): <v4 score> (v1 <v1 score>); terms: <metric> low|high, ...`
   (AC-1).
2. **Given** a family at or above the threshold, **When** the check runs, **Then** no line names it.
3. **Given** `target score FILE`, **When** a family is below the threshold, **Then** the same line is printed without
   the parent score.

---

### User Story 2 - The per-section family table in JSON (Priority: P1)

Tools read the JSON report: each song carries an array with one entry per section (number, name, first bar, bars) and,
inside it, the six families with their score in that section and the terms that make it.

**Why this priority**: accept steps and agents read JSON, not text.

**Independent Test**: `target check --json` has `v4.section_families` with one entry per section and six families each,
and `v4.low_sections` with one entry per family below the threshold.

**Acceptance Scenarios**:

1. **Given** any check, **When** run with `--json`, **Then** `v1.section_families` and `v4.section_families` list every
   section of the parent's map with the six families (AC-2).
2. **Given** a family below the threshold, **When** run with `--json`, **Then** `v4.low_sections` holds one object for it
   with family, family_score, section, name, first_bar, bars, score, v1_score and terms (metric, score, direction).

### Edge Cases

- A family with no graded terms in the rules file, or whose terms are all unknown in a section, has score null there
  and is not chosen as that family's lowest section; if no section scores the family, no line is printed for it.
- Ties: the earliest section wins.
- A MIDI file without a section map uses the consecutive 8-bar blocks MG-3715 already uses.
- A section with no notes is scored like any other excerpt (its terms may be unknown).
- The graded CHART, the gates, the verdict and the exit codes are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each song in a report, the family score of a section MUST be the mean, over that family's graded terms
  that are known on the section's excerpt, of the graded term score (the same scoring as the song-level families).
- **FR-002**: The section's excerpt MUST be the song's notes whose onsets fall inside the section, moved so the section
  starts at time zero, with the song's tempo, metre and the chords sounding in the section.
- **FR-003**: `target check` MUST score both songs in the parent's section map; `target score` uses the song's own map.
- **FR-004**: For every family whose song-level score is below the rules threshold, the report MUST name the section
  with the lowest family score (earliest on ties) and list the family's terms in that section whose graded score is
  below 1, lowest first (rules order on ties), each with direction "low" (a lower-side term, value under its lower side) or "high" (an upper-side term, value
  over its upper side); these are descriptive states, never instruction verbs.
- **FR-005**: The text report MUST print one line per such family of V4 (check) or of the song (score):
  `family F low in section S "<name>" (bars a-b): <score> (v1 <score>); terms: <metric> <direction>, ...`
  (`(v1 ...)` only in `target check`; bars numbered from 1; scores with three decimals; `terms: none` when no term is
  below 1; a V1 score that is null prints as `n/a`).
- **FR-006**: The JSON report MUST add `section_families` (per song) and `low_sections` (per song) and change nothing
  else in the report.
- **FR-007**: The graded CHART, gate reasons, verdict and exit codes MUST be unchanged; the work stays in the Qt-free core.

### Key Entities

- **Section family entry**: section number (from 1), name, first bar (from 1), bars, and six families each with score
  (or null) and terms (metric, score, direction).
- **Low line**: family, song-level family score, section, name, first bar, bars, score, v1 score (check only), terms.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test fixture pair, every family below the threshold has exactly one located line, and no family at
  or above it has one (CTest `cli.target_section_lines`).
- **SC-002**: The JSON has one `section_families` entry per section of the parent's map, six families each.
- **SC-003**: The 165 v1 parents scored with the locked RnB rules keep the same CHART and graded values.
- **SC-004**: Two runs give identical bytes.

## Assumptions

- Section excerpts are short, so some terms may be unknown or noisy there; the line locates where to look and is never
  used as a score or a gate.
- The test uses the MG-3716 gate-matching fixtures with the shipped synthetic RnB rules, the threshold raised by the test
  so that families fall below it; evidence is the CTest log of `cli.target_section_lines` and the 165-parent rescore.
- The commands stay offline and read-only apart from `--out`, as in MG-3715.
- "Relative to the parent" (ledger scope) is met by printing the parent's score in the same section beside the child's;
  the lowest section is chosen by the child's score.
- Songs keep one metre within a section, as the chart and MIDI inputs do.
