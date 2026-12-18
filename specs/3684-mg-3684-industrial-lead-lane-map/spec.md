# Feature Specification: Per-song lead-lane map for the industrial titles (MG-3684)

**Feature Branch**: `feat/mg-3684-3685-industrial`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 221 (17 Dec, PM relay; lead allocation). Each industrial title has a pinned lead-lane entry
(lane code, source, reason); scoring with the map scores every mapped title's lead; a title without an entry is reported
unscored, never guessed; the map is fingerprinted in the resource manifest and the product and the acceptance script
read the same file.

## Background

Music's industrial lane (music-work, decision 221) cannot start edits until each of the 200 industrial titles has a
known lead lane. Today the industrial analysis has no per-title lead: without one, the melody terms are averaged over
every lane that looks like a lead (LEAD, LEAD2, SOLO, GTS), which mixes the harmony lane LEAD2 and guitar lines into the
melody score. Music proposed a table (private, read only; sha256
418f6e01cdf08c5b7f7a0ca8d35b8d6afb5ee27b842a565a6b19e7b698cbf8f5): LEAD for 196 titles, whose charts each carry a
`SOUND LEAD` line, and UNKNOWN for 009, 049, 070 and 170, whose older chart form has no such line.

Measured on the proto drop (build-proto-fc13860d5): the composite coverage is 0.60 on all 200 titles with or without a
lead lane, because the three excluded terms are harmony.chord_tone_ratio, longform.energy_arc_fit and
longform.theme_recurrence (the industrial profile calibration, MG-3683). The lead lane changes which lane the melody
terms are measured on (title 001: composite 0.468 without a lead, 0.587 with LEAD). The ledger's "lifts coverage from
0.60" clause is therefore read as **lead coverage**: before this feature no title has a pinned lead; after it, 196 of 200
titles have their melody terms scored on their pinned lead and the other 4 are reported unscored (lead decision,
reversible, reported to the lead).

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: How is `source_matches` decided: on the chart's raw bytes or on normalized text? → A: sha256 of the analyzed
  file's exact bytes as read, compared with the entry's source sha256 (which was taken the same way from O's bytes).
- Q: What happens when an acceptance contract uses lead `map` with the funk dialect? → A: `error` verdict (the map
  covers industrial titles only); funk contracts keep naming the lane.
- Q: Which title does the acceptance script look up for lead `map`? → A: the contract's `title`, which must be three
  digits; any other form is an `error` verdict.
- Q: Does the map change any other report (headroom, suggest, MIDI analyze)? → A: no; those keep taking a named lane,
  and callers resolve it from the map (MG-3688 owns automatic selection).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score a title on its pinned lead (Priority: P1)

Music scores an industrial title by naming only the title; the analysis takes the lead lane from the pinned map and
says which entry it used.

**Why this priority**: every industrial edit and ranking depends on scoring the right lead; without it the melody terms
mix the harmony lane into the lead.

**Independent Test**: analyze a synthetic industrial chart with a title that the map lists as LEAD; the report's melody
terms equal those of the same chart analyzed with the LEAD lane named directly, and the report names the map entry.

**Acceptance Scenarios**:

1. **Given** a title mapped to LEAD, **When** the chart is analyzed by title, **Then** the melody terms are measured on
   LEAD alone, the leads list holds only LEAD, and the report carries the title, the lane, the state `mapped`, the
   entry's source hash, the map hash and whether the analyzed chart is the pinned source chart.
2. **Given** the same chart analyzed with the lane named directly, **When** the two reports are compared, **Then** every
   metric and the composite are equal.
3. **Given** a mapped title whose chart has no sounding notes on the mapped lane, **When** it is analyzed by title,
   **Then** the analysis refuses with the existing lead error, as when the lane is named directly.

### User Story 2 - Unknown titles are reported unscored, never guessed (Priority: P1)

**Why this priority**: the owner's rule is that a missing lead is reported, never guessed.

**Independent Test**: analyze a chart by a title the map records as unknown (009) and by a title not in the map (999).

**Acceptance Scenarios**:

1. **Given** a title recorded as unknown, **When** the chart is analyzed by title, **Then** the report succeeds with the
   state `unknown`, no lane, an empty leads list and every melody term reported unknown (no fallback lane).
2. **Given** a title not in the map, **When** analyzed by title, **Then** the same holds with the state `absent`.
3. **Given** a funk chart, **When** analyzed by title, **Then** the request is refused as a usage error (the map covers
   industrial titles only).
4. **Given** both a title and a lane, **When** analyzed, **Then** the request is refused as a usage error.

### User Story 3 - Acceptance reads the same map (Priority: P2)

**Why this priority**: the acceptance script and the product must never disagree on the lead.

**Independent Test**: an acceptance contract with lead `map` resolves the lane from the same pinned file, checks the
file's manifest hash, and refuses unknown or absent titles.

**Acceptance Scenarios**:

1. **Given** an industrial contract with lead `map` for a mapped title, **When** accepted, **Then** the lead is the
   mapped lane and the verdict records the map entry and map hash.
2. **Given** lead `map` for an unknown or absent title, **When** accepted, **Then** the verdict is `error` with the
   reason that the title's lead is unmapped (unscored), and nothing is scored with a guessed lane.
3. **Given** a map file whose bytes no longer match the manifest hash, **When** lead `map` is used, **Then** the verdict
   is `error` (stale map).

### Edge Cases

- Title text other than three digits (for example `1` or `0001`) is a usage error; titles are the three-digit ids
  001..200.
- A map row with an empty lane, an unknown state word, a malformed hash, a duplicate title or the wrong column header is
  refused when the map is read (the build refuses a bad map before it is embedded).
- LEAD2 is never chosen as a lead by the map; it stays a harmony lane.
- The analyzed chart may be a later step, not the pinned O chart: the entry still applies, and the report says
  `source_matches: false` rather than refusing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one pinned industrial lead-lane map with exactly one row per industrial title
  001..200: title, lane code (or `unknown`), the sha256 of the title's original chart text the entry was derived from,
  and a short reason.
- **FR-002**: The map MUST record LEAD for the 196 titles whose original chart names a `SOUND LEAD` line and `unknown`
  for 009, 049, 070 and 170; no lane is derived for the unknown titles.
- **FR-003**: The map MUST be listed in the resource manifest with its sha256, and the product MUST carry the same bytes
  (built in), refusing a build whose map bytes do not match the manifest.
- **FR-004**: The chart analysis MUST accept a title instead of a lane (industrial dialect only, never together with a
  lane) and use the map entry's lane alone for the melody terms.
- **FR-005**: The analysis report MUST carry a `lead_map` section: title, lane (null when not mapped), state
  (`mapped`, `unknown` or `absent`), source sha256 (null when absent), map sha256 and source_matches (whether the
  analyzed chart's sha256 equals the entry's).
- **FR-006**: For an unknown or absent title the analysis MUST report the melody terms unknown and the leads list empty;
  it MUST NOT fall back to any other lane.
- **FR-007**: Reports without a title MUST stay byte for byte as before.
- **FR-008**: The acceptance script MUST accept the contract lead `map` for industrial contracts, read the same map
  file, check its bytes against the manifest sha256, and use the entry's lane; an unknown or absent title or a stale map
  gives an `error` verdict naming the reason.
- **FR-009**: The map reader MUST refuse malformed maps (header, columns, title format, duplicate titles, empty lane,
  hash format) with one error code.
- **FR-010**: Only derived lane codes, reasons and hashes are committed; no chart text from Music's private folders.

### Key Entities

- **Lead-lane entry**: title (three digits), lane code or `unknown`, source sha256 (the original chart's text), reason.
- **Lead-lane map**: the 200 entries, its manifest id and sha256.
- **lead_map report section**: the entry used by one analysis, with its state and the map hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 196 of 200 industrial titles have a pinned lead and score their melody terms on it; 4 of 200 are reported
  unscored; 0 titles get a guessed lead.
- **SC-002**: For every mapped title tested, the analysis by title gives exactly the same metrics and composite as the
  analysis with the lane named directly.
- **SC-003**: The product and the acceptance script resolve the same lane for 200 of 200 titles, from the same file
  whose hash matches the manifest.
- **SC-004**: Analyses that name no title are unchanged byte for byte (existing tests pass unchanged).

## Assumptions

- Lead decision (reversible): the coverage clause of the acceptance is read as lead coverage (see Background); the 0.60
  composite coverage is MG-3683's to change.
- The 200 original charts are those under Music's industrial built folder (private); only their sha256 values are
  committed.
- Selecting the map automatically from the contract's genre profile (without `map`) is MG-3688's work; this feature
  provides the map, the title option and the `map` contract value.
- Tests use synthetic charts and the pinned map rows' lanes and states, never Music's charts.
