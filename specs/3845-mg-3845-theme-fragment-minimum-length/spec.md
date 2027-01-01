# Feature Specification: Theme fragment search needs a longer minimum fragment

**Feature Branch**: `feat/g-theme-findings`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3845: the two-note minimum for a theme fragment gives about 15 fragment hits in unrelated music (every MG-3046 distractor). Raise the minimum under a new report version so the MG-680 output stays readable for old reports. AC-1: the new report version finds no fragment hits in the six distractors and still finds the planted fragments; the old version's output is unchanged; the change is named in the report."

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Why 3/4 of the theme? → A: In the MG-3046 song the near-miss distractor starts with the theme's first three notes
  (C E G), so a fixed minimum of 3 still matches it; 3/4 of a five-note theme is 4 notes, which no distractor holds, and
  it scales with longer themes (8 notes: 6). At least 3 keeps a short theme's fragment from being a single interval.
- Q: Where is the version chosen? → A: An explicit report version argument of the theme search (default 1); the report
  records its version and the minimum it used. The MG-680 detector is unchanged and only receives the larger minimum.
- Q: How is "the old version's output is unchanged" proven? → A: The version 1 code path is left textually unchanged (the diff adds a
  separate version 2 path); the new check makes the version 1 report of the copied MG-3046 song, finds the 15 fragment
  hits MG-3046 recorded, and compares its JSON hash with a constant written into the check; the MG-1480 and MG-3046
  checks still pass unchanged.
- Q: Does the larger minimum also apply to inverted fragments? → A: Yes: the direct and the inverted search use the same
  minimum, so `inverted_fragmented` hits follow the same rule.

### Session 2026-12-31

Research's outside read of 2026-12-25 (group YHH) and ruling 374; its sentences are taken over.

- Q: What is a fragment of a three-note theme? → A: none in version 2: two notes are a single interval, which turns up in any line.
- Q: Which version 1 minimum does the change text name? → A: the one version 1 uses for the same caller, not a fixed 2.
- Q: Who calls the report? → A: no command or tool yet. MG-3970 brings both, with version 2, and carries the six gaps of the converge
  of 2026-12-24.

## What already exists

- The theme search (MG-1480, report `midigenesis.theme_search_report.v1`) runs the MG-680 development detector over
  every track and voice, directly and inverted. A fragment is a run of at least 2 and fewer than all theme notes.
- MG-3046 added a returns view (whole-theme hits) and six look-alike distractors; its first run showed 15 fragment hits,
  among them a hit in every distractor, because two notes of a five-note theme turn up almost anywhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fragments that mean something (Priority: P1)

A musician or an AI role reads the theme report of a song. In the new report version a fragment hit is a run of enough
theme notes to be heard as the theme: unrelated look-alike lines no longer show up as fragments, and a real fragment
(most of the theme, transposed or inverted) is still found.

**Why this priority**: a fragment list that names every distractor is noise; the motif report is used to judge
development.

**Independent Test**: `core.mg3845_theme_fragment_minimum` runs the new report version on the MG-3046 song (the three
returns and six distractors) plus planted real fragments.

**Acceptance Scenarios**:

1. **Given** the MG-3046 song, **When** the new report version runs, **Then** no hit of any kind (fragment or return)
   starts inside any of the six distractor spans.
2. **Given** the same song with a planted direct fragment and a planted inverted fragment of the theme (each the
   minimum length), **When** the new version runs, **Then** both are found as fragment hits at their place.
3. **Given** the three MG-3046 returns, **When** the new version runs, **Then** each is still found as before.
4. **Given** the three-note theme C E G and the unrelated line D F A G B A C B, **When** the new version runs, **Then** it has no fragment
   hit, `min_fragment_notes` is 3 and the change says that a theme of 3 notes has no fragments; version 1 has at least one fragment hit in the
   same song (core.mg3845_theme_fragment_minimum).
5. **Given** a caller's minimum as long as the theme or longer, **When** the new version runs, **Then** the minimum is the theme's notes minus
   1: 4 for a theme of 5 notes and a caller's 5, and 7 for a theme of 8 notes and a caller's 20 (core.mg3845_theme_fragment_minimum).

---

### User Story 2 - Old reports stay as they are (Priority: P1)

A maintainer or an older tool reads a version 1 report. The version 1 report and the MG-680 development report are
byte-identical to before.

**Independent Test**: the same check makes the version 1 report of the MG-3046 song and compares it with the v1
reference (15 fragment hits, fixed JSON hash); the MG-680 options are unchanged.

**Acceptance Scenarios**:

1. **Given** the MG-3046 song, **When** the version 1 report is made, **Then** it is the same JSON as before, with its
   fragment hits.
2. **Given** a version 2 report, **When** it is read, **Then** its schema is `midigenesis.theme_search_report.v2` and it
   names the change: the minimum fragment length used, version 1's value for the same caller (2 by default) and the MG id.

---

### User Story 3 - A planted bad run is caught (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a version 2 report with a planted fragment hit inside a distractor span, **When** the check's oracle runs,
   **Then** it rejects the report naming the distractor.
2. **Given** a version 2 report with a planted fragment removed, **When** the oracle runs, **Then** it rejects it naming
   the missing fragment.

### Edge Cases

- A theme of 2 or 3 notes has no fragments in version 2 (FR-001). A theme of 4 or more: the minimum is never more than the theme
  length minus 1.
- A caller asking for a larger minimum than the rule: the larger value wins, up to the theme's notes minus 1 (FR-001).
- Version 1 remains the default for existing callers; version 2 is chosen explicitly.
- A report version other than 1 or 2 is refused with the error `development.bad_version`; nothing is searched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A version 2 theme report MUST count a fragment only when it holds at least
  max(3, ceil(3/4 of the theme's notes), the caller's own minimum) theme notes, capped at the theme's notes minus 1. The cap wins: a caller's
  minimum as long as the theme or longer counts as the theme's notes minus 1. A theme of three notes or fewer has no fragments in version 2: the minimum equals the theme's length, and the
  report says so.
- **FR-002**: The version 2 report MUST carry the schema `midigenesis.theme_search_report.v2` and name the change (the
  minimum used, version 1's minimum for the same caller, MG-3845).
- **FR-003**: The version 1 report and the MG-680 development report MUST stay byte-identical, and version 1 MUST stay
  the default.
- **FR-004**: The check MUST show 0 hits in the six distractor spans in version 2, every planted fragment and every
  MG-3046 return found, and reject two planted bad runs.

### Key Entities

- **Fragment**: a run of consecutive theme notes, fewer than all, found in a voice (MG-680).
- **Report version**: 1 (MG-1480, minimum 2 notes) or 2 (this feature).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Version 2 has 0 hits in 6 of 6 distractor spans (version 1: a fragment hit in each).
- **SC-002**: 2 of 2 planted fragments and 3 of 3 returns found in version 2.
- **SC-003**: The version 1 report of the MG-3046 song is unchanged (same JSON); 2 of 2 planted bad runs rejected.
- **SC-004**: `core.mg3845_theme_fragment_minimum` and the MG-1480/MG-3046 checks pass.

## Assumptions

- The MG-3046 fixture (five-note theme, six distractors) is copied into the new check; the gated MG-3046 check is not
  changed.
- No CLI or MCP command emits the theme report today, so only the library and its JSON change. MG-3970 (after this one) gives a person
  and an AI role the way in.
