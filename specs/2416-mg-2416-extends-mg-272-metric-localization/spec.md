# Feature Specification: MG-2416 Extends MG-272 Metric localization (change localization)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2416-mg-2416-extends-mg-272-metric-localization`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2416: Extends passed MG-272 Metric localization. Acceptance: AC-1 compare single note fix vs bar reroll in the A/B player; AC-2 mark motif search limit and matched range in motif details; AC-3 show where hook figure matches in motif details; AC-4 link metric change to important passage in metric details; AC-5 navigate curve difference region in analysis screen; AC-6 keep finding stable outside changed bars in critique findings. Tests backlog.r8_143.ac01..ac06, each with a planted fault reverting to MG-272 passed behaviour."

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead, owner decisions 311 and 323): documented reversible defaults, not owner approvals.

- Q: How are bars of the two versions aligned when their meter maps differ? → A: Each version's bars come from its own meter map; when the meter maps differ, every bar from the first differing meter event onward counts as changed (no realignment is attempted).
- Q: When exactly is a finding "stable"? → A: A flagged slice of the same kind and index exists in both versions, it lies wholly outside the changed bars, and its value and deviation agree within 1e-9 and its note identities are equal; otherwise "changed" if it exists in both, "new" if only after, "gone" if only before.
- Q: How are changed passages ordered when changes tie? → A: By absolute change descending, then bar index ascending; unknown bars are listed after ranked bars and never ranked.
- Q: Which route prints the reports for the checks? → A: The existing test tool route (metric tool, new `localize-change` sub-command, and an opt-in limits flag on the motif search report); `motif-search <project> <track> <bar> <bars> [--limits]` prints the motif report, with the limits only when asked; no new public CLI command, MCP tool or schema literal in this feature, so the interface index is unchanged. A public CLI or MCP route, if wanted, goes with the studio split.
- Q: Is the motif limit block on by default? → A: No. It is emitted only when the new opt-in option is set; the default motif search report stays byte-identical to MG-687.

## User Scenarios & Testing *(mandatory)*

MG-272 tells a producer where one metric value comes from in one version of a song. This feature answers the
next question: when a song changes (one note fixed, or a whole bar rerolled), where did each metric change, which
passage carries the change, and which findings stayed put. It also makes the motif search say how far it looked and
where a hook figure matched.

### User Story 1 - Compare a single-note fix with a bar reroll (Priority: P1)

A producer has two candidate repairs of the same bar: one changes a single note, the other rerolls the whole bar.
They want one report per candidate against the original that lists the changed bars, the changed notes, and for a
chosen metric the per-bar change, so the A/B comparison shows that the fix touched one note in one bar and the
reroll touched every note of that bar.

**Why this priority**: AC-1; the A/B player and every later story read this change report.

**Independent Test**: a planted 8-bar piece, a copy with one note of bar 5 moved, and a copy with every note of bar 5
replaced. The fix's report names bar 5 and exactly one changed note; the reroll's report names bar 5 and every note
of bar 5; neither names any other bar.

**Acceptance Scenarios**:

1. **Given** the original and the single-note fix, **When** the change is localized, **Then** the changed bars are exactly {5} and the changed-note count is 1.
2. **Given** the original and the bar reroll, **When** the change is localized, **Then** the changed bars are exactly {5} and the changed-note count equals the note count of bar 5 in both versions.
3. **Given** two identical versions, **Then** no bar is changed and every per-bar metric change is 0.

---

### User Story 2 - Link a metric change to the passage that carries it (Priority: P1)

A reviewer sees a song-level metric move between two versions and wants the metric details to name the bar slice
with the largest change, its before and after values, and the notes of that passage.

**Why this priority**: AC-4; a song-level delta is not actionable without a location.

**Independent Test**: the planted pair where only bar 5 gains a dissonant cluster; for the dissonance-rate metric
the top-ranked changed passage is bar 5 and its notes include every planted note.

**Acceptance Scenarios**:

1. **Given** the planted pair, **When** the change of the dissonance rate is localized, **Then** the first listed passage is bar 5 with before value, after value and signed change, and its note identities include all planted notes.
2. **Given** a metric that is unknown in a bar in either version, **Then** that bar is listed as unknown with the reason and never ranked.

---

### User Story 3 - Navigate the region where two curves differ (Priority: P2)

A user comparing two versions wants the bar ranges where the per-bar metric curves differ by at least the threshold,
merged into contiguous regions in bar order, so an analysis view can step from one region to the next.

**Why this priority**: AC-5; the analysis screen needs region boundaries, not one value per bar.

**Independent Test**: a pair whose curves differ in bars 2-3 and bar 7; the report lists two regions, bars 2-3 then
bar 7, each with its largest absolute change.

**Acceptance Scenarios**:

1. **Given** the pair above, **Then** the regions are [2,4) and [7,8) in that order.
2. **Given** identical curves, **Then** the region list is empty.

---

### User Story 4 - Findings stay stable outside the changed bars (Priority: P2)

A critic re-reads a song after an edit. Localized findings (MG-272 flagged slices) that lie entirely outside the
changed bars must be reported as unchanged, with the same slice, value and note identities, so the critique
findings list does not shuffle findings the edit never touched.

**Why this priority**: AC-6; a finding that moves for no reason makes the critique untrustworthy.

**Independent Test**: the single-note fix in bar 5 on a piece with a flagged outlier in bar 2; the bar-2 finding is
reported as stable with identical value and note identities; only findings overlapping bar 5 may change.

**Acceptance Scenarios**:

1. **Given** the original and the fix, **Then** every flagged bar slice outside the changed bars has status "stable" and equal value, deviation and note identities in both versions.
2. **Given** a flagged slice that overlaps a changed bar, **Then** its status is "changed", "new" or "gone", never "stable".

---

### User Story 5 - Motif search limit, matched range and hook match location (Priority: P2)

A user opens the motif details of a search and wants to see the search limit that applied (the voice ranks searched,
the onset tolerance, and whether any limit cut the search short) and, for each match, the bar and tick range it
covers and the track and voice it was found in, including where a hook figure matched.

**Why this priority**: AC-2 and AC-3; the motif report today lists hits but not the limit or the matched range in
bars.

**Independent Test**: a song with a hook figure restated in bars 3 and 9 in an inner voice; the search report lists
both matches with bar ranges [3,4) and [9,10), the voice label, and the limit fields; a song with more voices than
the rank limit is reported with the limit marked as reached.

**Acceptance Scenarios**:

1. **Given** the hook song, **When** the motif search runs, **Then** each hit carries its start and end bar, its tick range, track and voice, and the report carries the voice-rank limit, the onset tolerance and a limit-reached flag.
2. **Given** a track with more distinct simultaneous pitches than the voice-rank limit, **Then** the limit-reached flag is true and the number of skipped ranks is reported.
3. **Given** a stored motif report written before this feature, **Then** it is read unchanged; the new fields are absent and readers take the old route.

### Edge Cases

- Versions with different track counts: tracks are matched by stable track id; an added or removed track counts every bar it has notes in as changed.
- Versions with different lengths: bars past the end of the shorter version count as changed when the longer one has notes there.
- Notes are matched by stable note identity first, then by (track, onset, pitch, duration); a note whose identity is kept but whose pitch, onset, duration or velocity changed counts as changed.
- Empty compositions: no bars, no regions, no findings; the report is valid.
- Audio preview descriptors are refused as in MG-272.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Given two versions of a composition, the system MUST report the changed bars and changed notes (added, removed, modified) per bar, deterministic for the same inputs (AC-1).
- **FR-002**: For a chosen registered symbolic metric, the system MUST report per bar the before value, after value and signed change, recomputed on MG-272 bar slices with the unchanged registry computation, and rank changed passages by absolute change (AC-4).
- **FR-003**: The system MUST merge bars whose absolute change is at or above the threshold (default 0.15, the MG-272 default) into contiguous difference regions in bar order (AC-5).
- **FR-004**: The system MUST classify each MG-272 flagged slice of either version as stable, changed, new or gone; a slice wholly outside the changed bars with equal value and note identities is stable (AC-6).
- **FR-005**: When asked for (a new opt-in option; the default report stays byte-identical), the motif search report MUST carry the voice-rank limit, the onset tolerance and a limit-reached flag with the number of skipped ranks (AC-2). Each hit already carries its bar range and tick range (MG-680 fields); AC-3 is a test addition that asserts those ranges for a hook figure restated in an inner voice.
- **FR-006**: Inputs are never modified; song-level metric values, metric definitions, the metric registry, stored scores and the CHART are unchanged; no metric registry row is added.
- **FR-007**: Stored motif reports and stored projects replay unchanged; a missing new field means the old route.
- **FR-008**: The studio surfaces named in the acceptance (A/B player, motif details, metric details, analysis screen, critique findings) display these reports; that display work is a split for the studio window slot (see Notes), and this feature delivers the reports and the test tool route that prints them (Clarifications).
- **FR-009**: Errors: unregistered metric id `localization.unknown_metric`, audio family `localization.unsupported_family`, threshold <= 0 `localization.bad_options` (MG-272 codes reused).

### Key Entities

- **Change report**: the changed bars, per-bar changed notes and, for one metric, per-bar before/after/change, ranked passages, difference regions and finding statuses.
- **Finding status**: one MG-272 flagged slice with its status (stable, changed, new, gone).
- **Motif search limits**: voice-rank limit, onset tolerance, limit-reached flag, skipped-rank count; per hit a bar and tick range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fix/reroll pair, changed bars are exactly {5} for both and changed-note counts are 1 and all notes of bar 5 (backlog.r8_143.ac01).
- **SC-002**: The hook song's report lists both hook matches with the right bar ranges and the limit fields; the over-limit track reports limit reached (backlog.r8_143.ac02, ac03).
- **SC-003**: The planted dissonance pair ranks bar 5 first with 100% of the planted notes (backlog.r8_143.ac04).
- **SC-004**: The two-region pair yields exactly two regions in order (backlog.r8_143.ac05).
- **SC-005**: 100% of flagged slices outside the changed bars are stable with identical values (backlog.r8_143.ac06).
- **SC-006**: Each of the six checks fails when its planted fault (the MG-272 / MG-687 passed behaviour: no change report, no limit fields, no ranking, no regions, no stability status) is in place.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.
- **SC-007**: Song-level registry values, MG-272 localization output and stored motif reports are byte-identical before and after this feature.

- **SC-008**: A change report on a 200-bar synthetic fixture finishes in under 1 second on the Windows machine of record.

## Assumptions

- Reuses MG-272 bar slices and MG-687 motif search; the change report is a new read-only analysis on top of them.
- Offline, deterministic, Qt-free for the analysis; no provider calls; no spend.
- The CHART does not read localization or motif search output, so no research ruling is needed.

## Notes

- **Split (studio window slot)**: the display in the A/B audition panel, motif lane details, metric details, analysis screen and critique findings panel (src/gui) is split MG-4728 (reserved, studio window slot). This feature's checks run against the reports the panels will read.
