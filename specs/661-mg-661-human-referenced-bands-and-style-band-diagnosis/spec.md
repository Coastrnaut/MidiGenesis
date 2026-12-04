# Feature Specification: Human-referenced bands and style-band diagnosis

**Feature Branch**: `feat/mg-661-style-bands`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-661 (R6-049) Human-referenced bands and style-band diagnosis. Why: theme T12 (Selection and metric honesty); informs paper reasons C15-R1, C16-R2, C16-R4, C13-R2, C15-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: references are explicit and matched (C15-R1, C16-R4). Acceptance scenarios: Every band cites a pre-listed source and its measure; a band from a source outside the frozen list or with an unmapped measure is refused; genre specialist no longer treats ranges as hard. Failure that must be detectable: A band without citation or with a mismatched measure is used."

## Clarifications

### Session 2026-12-04

- Q: Are downloads or new literature searches used? → A: None; only numbers already quoted in the verified
  docs/lab/paper/lit records are used.
- Q: How are source measures matched to registry metrics? → A: By the frozen mapping table only; no judgement call
  during implementation; unmapped sources stay `literature-only, not transcribed`.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only cited, measure-matched human reference bands exist (Priority: P1)

A person or agent asks how a song's metric values compare with human reference statistics. MidiGenesis only offers a
human-referenced band when the band cites one source of the frozen, pre-listed reference set (the verified literature
links of the paper's claims C13, C15 and C16 whose numbers are already quoted there) together with the source's own
measure name, and when that measure is mapped to the registry metric through the frozen mapping table with a matching
definition. Every other quoted source is listed as `literature-only, not transcribed`, never as a band.

**Why this priority**: a band that cites nothing, or that compares a metric with a number measured in a different way,
is a fabricated reference and misleads every later selection or critique (theme T12, paper reasons C15-R1 and C13-R2).

**Independent Test**: `core.r6_style_bands` loads the frozen band file and a set of planted band files and checks that
every accepted band carries its source key, quote, locator and measure, and that each planted defect is refused with
its diagnostic code.

**Acceptance Scenarios**:

1. **Given** the frozen band file, **When** the band set is loaded, **Then** every band names a source key from the
   pre-listed reference set, the source's measure name, the quoted numbers and the page, section or table, and maps to
   a registry metric whose definition the mapping table marks as matching.
2. **Given** a band whose source key is not in the frozen reference list, **When** the band set is loaded, **Then** the
   band is refused with `style_band.source_not_listed` and is not available for lookup or diagnosis.
3. **Given** a band whose measure name has no row in the frozen mapping table, **When** the band set is loaded,
   **Then** the band is refused with `style_band.unmapped_measure`.
4. **Given** a band whose mapping row marks the definition as not matching the registry metric (for example a
   duration-weighted metric against a note-count source measure), **When** the band set is loaded, **Then** the band
   is refused with `style_band.measure_mismatch`.
5. **Given** a band without a citation (empty source key, quote or locator), **When** the band set is loaded, **Then**
   the band is refused with `style_band.missing_citation`.
6. **Given** a band whose numbers are not the numbers quoted in its source entry, **When** the governance check runs,
   **Then** `governance.r6_style_band_sources` fails and names the band.
7. **Given** a band with low greater than high or a bound outside the metric's normalized 0..1 scale, **When** the
   band set is loaded, **Then** the band is refused with `style_band.bad_range`.
8. **Given** two bands for the same style and metric, **When** the band set is loaded, **Then** the second is refused
   with `style_band.duplicate` and the first stays available.
9. **Given** a band file that is not valid JSON or has the wrong schema, **When** it is loaded, **Then** loading fails
   with `style_band.bad_file` and no band of that file is available.

---

### User Story 2 - Diagnose a song against the bands (Priority: P2)

A person or agent asks for a style-band diagnosis of a song for a style. For each accepted band of that style the
diagnosis reports the metric value, the band, whether the value is below, within or above it, the relative distance
outside the band and the source citation; metrics that are unknown stay unknown; the result states that the bands are
soft references, not quality, and that loop-versus-form discrimination is unvalidated.

**Why this priority**: the bands are only useful when a song can be compared with them honestly; the soft and
unvalidated labels keep the diagnosis from being read as a quality verdict (paper reasons C16-R4, C15-R3).

**Independent Test**: `core.r6_style_bands` diagnoses planted metric values against a planted band set and checks
status, distance, citation, unknown handling and the two labels.

**Acceptance Scenarios**:

1. **Given** a band [low, high] for a metric and style and a song whose value lies inside, **When** the song is
   diagnosed for that style, **Then** the entry reports `within`, distance 0 and the band's citation.
2. **Given** the same band and a value outside it, **When** diagnosed, **Then** the entry reports `below` or `above`
   with the relative distance outside the band and is advisory, never a rejection.
3. **Given** a metric value that is unknown, **When** diagnosed, **Then** the entry reports `unknown` and no distance.
4. **Given** a style with no accepted band, **When** diagnosed, **Then** the diagnosis has no entries and says so; no
   fallback number is invented.
5. **Given** any diagnosis, **When** it is reported, **Then** it carries the labels "soft reference, not quality" and
   "loop-vs-form discrimination: unvalidated".

---

### User Story 3 - The genre specialist treats every range as soft (Priority: P2)

A person or agent asks the genre specialist to review a song against a genre profile. Style metric ranges (and any
human-referenced band of the profile's style) are reported with their relative distance outside the range and a soft
penalty, like the tempo and harmonic-rhythm ranges already are; a value outside a range is a note or a warning, never
a rejection, and no range target is scored as a full miss just because it lies slightly outside.

**Why this priority**: genre ranges overlap and vary by culture and corpus (paper reason C16-R4); a hard range would
punish legitimate songs.

**Independent Test**: `core.r6_genre_soft_ranges` reviews planted songs whose style-metric values lie inside, just
outside and far outside their ranges and checks deviation, penalty, severity and the soft flag of every range target.

**Acceptance Scenarios**:

1. **Given** a song whose style-metric value lies slightly outside the style range, **When** the genre specialist
   reviews it, **Then** the metric target reports a relative deviation above 0, a penalty below 1 and an info finding
   marked as a soft target.
2. **Given** a value far outside the range, **When** reviewed, **Then** the penalty grows with the distance (capped
   at 1) and the finding stays advisory; the review never fails or refuses the song because of a range.
3. **Given** a value inside the range, **When** reviewed, **Then** deviation and penalty are 0 and the target is met.
4. **Given** every range target of the review (tempo, harmonic rhythm, style metrics, human-referenced bands), **When**
   the review JSON is produced, **Then** each is flagged soft; only categorical targets (meter, key mode, roles,
   engines) are not.
5. **Given** a human-referenced band for the profile's metric style, **When** reviewed, **Then** a band target appears
   with the band's citation as its source and soft treatment; with no band, no band target appears.

### Edge Cases

- A band with low greater than high, or a value outside the metric's normalized scale, is refused
  (`style_band.bad_range`).
- Two bands for the same style and metric: the second is refused (`style_band.duplicate`).
- The frozen reference set yields no matching measure for a metric: the metric has no band, and the frozen file lists
  every quoted source with its status (`band` or `literature-only, not transcribed`) and, for mapped measures, the
  reason a mapping does not match.
- A malformed band file: loading reports `style_band.bad_file` and yields no bands; the built-in band set is never
  partially loaded.
- A range bound of 0 or below: the distance is the absolute distance (the existing soft-range rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The frozen band file MUST list the pre-listed reference set: every verified link of claims C13, C15 and
  C16 whose finding quotes numbers (its finding text contains at least one digit), each with its link key, quote, locator (page, section or table) and status (`band`
  or `literature-only, not transcribed`); no other source, search, download or reading is used.
- **FR-002**: The frozen band file MUST hold a mapping table from source measure names to registry metric ids, each
  row stating whether the definitions match and, if not, why; the table is frozen in the feature's first commit.
- **FR-003**: A band MUST be accepted only when its source key is in the frozen reference list, its measure name has a
  mapping row, that row marks the definition as matching, its citation (source key, quote, locator) is complete, its
  range is valid and it is the only band for its style and metric; otherwise it MUST be refused with exactly one of
  `style_band.missing_citation`, `style_band.source_not_listed`, `style_band.unmapped_measure`,
  `style_band.measure_mismatch`, `style_band.bad_range`, `style_band.duplicate` (checked in that order; the first
  failing check names the refusal); a file that is not valid JSON or has the wrong schema MUST fail as a whole with
  `style_band.bad_file`.
- **FR-004**: The built-in band set MUST equal the accepted bands of the frozen band file, and the governance check
  `governance.r6_style_band_sources` MUST verify every band's numbers against the numbers quoted in its source entry
  of the paper's literature records and every listed source against those records.
- **FR-005**: The style-band diagnosis MUST report, per accepted band of the requested style, metric id, value, band,
  status (`below`, `within`, `above`, `unknown`), relative distance outside the band, soft penalty and citation, plus
  the labels "soft reference, not quality" and "loop-vs-form discrimination: unvalidated".
- **FR-006**: The genre specialist MUST treat every range target (tempo, harmonic rhythm, style metrics,
  human-referenced bands) as soft: relative deviation, penalty `min(1, deviation / 0.25)`, an info finding up to 10%
  outside and a warning beyond only for non-advisory targets, never a rejection; its review JSON MUST flag each target
  as soft or not.
- **FR-007**: The genre specialist MUST add a band target for each accepted human-referenced band of its metric style,
  sourced by the band's citation, and none when no band exists.
- **FR-008**: The feature MUST stay offline (zero outbound connections, 0 USD) and the analysis and orchestration code
  MUST stay Qt-free; only published statistics already quoted in the lit records are stored (no corpus, score or
  recording is copied) and no credentials or personal data enter the files or the evidence.
- **FR-010**: Band refusals and diagnosis statuses MUST be reported as diagnostic codes and values in results; the
  feature adds no new process exit code.
- **FR-009**: The deliverable `docs/lab/engineering/rounds/round6/style-bands.md` MUST describe the reference set, the
  mapping table, the resulting bands and refusals, and the soft and unvalidated labels.

### Key Entities

- **Reference source**: a pre-listed literature link (key, claim reason, quote, locator, status).
- **Measure mapping row**: source measure name, source key, registry metric id or none, match yes/no, reason.
- **Style band**: style, metric id, low, high (in the metric's normalized 0..1 scale; quoted percentages divided by
  100), source key, measure name, quote, locator.
- **Band refusal**: the refused band and its diagnostic code.
- **Style-band diagnosis entry**: metric id, value, band, status, distance, penalty, citation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of accepted bands (frozen and planted band files) carry a source key from the frozen list, a measure name with a matching mapping
  row, a quote and a locator (checked by `core.r6_style_bands` and `governance.r6_style_band_sources`).
- **SC-002**: 6 of 6 planted defective bands (unlisted source, unmapped measure, mismatched definition, missing
  citation, bad range, duplicate) are refused with their code and a malformed file fails with `style_band.bad_file`;
  0 are used in a diagnosis.
- **SC-003**: 100% of the band numbers equal the numbers quoted in their source entry; every quoted source of the
  reference set appears in the frozen file with a status.
- **SC-004**: In `core.r6_genre_soft_ranges` every range target outside its range has deviation > 0 and penalty
  `min(1, deviation / 0.25)`, and 0 reviews are refused because of a range.
- **SC-005**: The three named tests `core.r6_style_bands`, `core.r6_genre_soft_ranges` and
  `governance.r6_style_band_sources` pass and existing suites stay green.
- **SC-006**: Evidence under `.autonomy/evidence/MG-661/` records each named-test command, exit code, log sha256 and
  revision.

## Assumptions

- The pre-listed reference set is the verified links in the paper literature records for C13, C15 and C16; their
  quoted numbers are used as written, labelled by corpus or style; no new search, download or reading.
- Matching is decided only by the frozen mapping table (same numerator, denominator and note population as the
  registry formula); differences such as duration weighting versus note counts, all tracks versus melody, or exact
  versus similarity-based repetition are mismatches.
- It is acceptable for the honest result to contain few or no production bands; the refusals and the
  `literature-only, not transcribed` list are then the result, and the band machinery is exercised with planted test
  band files.
- Existing soft-range constants (10% note band, 25% full penalty) are reused unchanged.
- No new CLI command or MCP tool is added; the diagnosis is reachable through the core analysis and the genre
  specialist review that the CLI and MCP already expose.
