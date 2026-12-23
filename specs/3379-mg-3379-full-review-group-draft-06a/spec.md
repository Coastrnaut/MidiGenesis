# Feature Specification: MG-3379 Metric value unknown with reason and eligible count, never zero

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-06a (owner decision 297, group R7-G097; anchor MG-667; register row R-B-0035). Its eight
acceptance criteria share one wording: "value unknown with reason and eligible count, never zero". Source asks: CX005-0003,
CX007-0042, CX015-0073, CX015-0122, CX016-0075, CX016-0144, CX016-0212 and CX016-0301.

## Background: what exists on main

- MG-667: `studio metrics` prints each registered metric's value, or null when it is unknown, and lists the unknown ids. It does
  not say why a value is unknown or how many events it was measured on.
- MG-3527 (mg.metrics.v2): four baseline metrics whose missing input used to give a fallback number are unknown now. The legacy
  number is still stored for older readers. Each unknown value carries a human explanation ("unknown: no leaps").
- MG-3519 and MG-1054: the adherence report says "cannot be estimated" for an empty or flat key, never the legacy C major. The
  key estimator itself reports `defined` and a reason (`empty`, `flat_distribution`). The per-piece metric view does not show
  this.
- The originality screen reports `not_screened` when there is no reference, but its `max_overlap` field is still 0.
- The melody metrics take the lead track, or else a theme track, or else the highest track (MG-617). The view does not say
  which source was used.

So the gaps are: a stable reason code and the eligible count for each value, the tonal evidence and melody source on the
per-piece view, and an overlap that is unknown, not 0, without a reference.

## Which source ask each criterion stands for

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | CX005-0003 | Undefined tonal evidence. An empty or pitch-class-flat score must not get a C-major pass. Pair an empty score with a strongly C-major one. | US2 scenarios 1 and 2 |
| AC-2 | CX007-0042 | The applicability reason beside the frozen legacy value. Fixtures: repeated notes, silence, a polyphonic crossing, an unresolved ending. | US1 scenarios 2 and 3 |
| AC-3 | CX015-0073 | At zero valid samples there is no observation, so keep unknown visible. | US1 scenario 1, FR-003 |
| AC-4 | CX015-0122 | Overlap unknown, not zero, when the optional reference is missing. | US3 scenario 1 |
| AC-5 | CX016-0075 | The same item in both readings, with missing measurements told apart from real zeroes. | US1 scenario 4 |
| AC-6 | CX016-0144 | Show lead presence, sounding notes, leap opportunities and phrase counts, so an absent lead does not read as a bad melody. | US1 scenario 5, FR-004 |
| AC-7 | CX016-0212 | Album order and diversity unavailable, with reason and denominator, instead of a worst rank. | Split MG-3379c (album views); acceptance stated in Assumptions |
| AC-8 | CX016-0301 | Show absent key evidence and defaulted inputs, and give each metric's source and definition. | US2 scenario 3, FR-005 |

The draft's four rows map as follows:
- no lead: the view shows the melody source and the phrase count. Making the metric unknown would change its meaning (see
  Assumptions);
- an empty score gives undefined key evidence: US2 scenario 1;
- no reference gives unknown overlap: US3 scenario 1;
- a real zero stays 0 and measured: US1 scenario 4.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Which evidence does the key row use? → A: notes only, the same evidence as the adherence key verdict (MG-1054), so the
  two views never disagree about one song.
- Q: Does `--detail` work with `--seeds`? → A: not in this cut. `--detail --seeds` is refused with `studio.usage.detail` (exit
  2), and per-realisation detail goes to MG-3379b.
- Q: Can `--detail` be combined with `--smf-roundtrip`? → A: yes. The detail rows describe the head, and the round-trip block is
  unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each metric value says measured or unknown, why, and on how many events (Priority: P1)

A musician, or an agent, asks for the detailed metric view of a song. Every metric shows a value or null, a status
(`measured` or `unknown`), a stable reason code when unknown, and the eligible count: how many events the measure could use.

**Why this priority**: a missing measurement shown as 0 reads as a bad result.

**Independent Test**: small fixture songs where each case is known.

**Acceptance Scenarios**:

1. **Given** an empty song, **When** the detailed view is shown, **Then** every metric that needs notes is `unknown`, with value
   null, eligible 0 and a reason code (for example `no_pitched_notes`). None shows 0.
2. **Given** a melody of repeated notes only, **When** the view is shown, **Then** `melody.leap_recovery` is `unknown` with reason
   `no_leaps` and eligible 0. The stored legacy value (1.0) is shown separately as `legacy_value`, never as the value.
3. **Given** the fixtures silence, a polyphonic crossing and an unresolved ending, **When** the view is shown, **Then** each
   unknown metric gives its reason code, and each measured one gives its eligible count.
4. **Given** a strictly stepwise melody, **When** the view is shown, **Then** `interval.leap_ratio` is 0 with status `measured`
   and a positive eligible count, while `melody.leap_recovery` is `unknown` (`no_leaps`). The two are never both 0, and never
   both unknown.
5. **Given** a song with no lead track, **When** the view is shown, **Then** the melody metrics name their source (`lead`,
   `theme`, `fallback` with the track name, or `none`) and their eligible counts (melody notes, leaps, phrase comparisons).

---

### User Story 2 - Key evidence is shown as defined or not (Priority: P1)

**Why this priority**: an empty score must not read as C major.

**Acceptance Scenarios**:

1. **Given** an empty song, **When** the view is shown, **Then** the key evidence is `undefined` with reason `empty`, and no key is
   given.
2. **Given** a song whose pitch classes are all equally used, and a strongly C-major song, **When** both are shown, **Then** the
   first is `undefined` (`flat_distribution`) and the second is `defined`, C major, with its score and margin.
3. **Given** a song whose key and tempo were not stated in the file, **When** the view is shown, **Then** it lists them as
   `defaulted` inputs. Each metric row also carries the metric's registered definition and source.

---

### User Story 3 - Overlap without a reference is unknown (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an originality screen with no reference source, **When** it is reported, **Then** the outcome stays `not_screened`,
   `max_overlap` is null, and an `overlap` block gives status `unknown`, reason `no_reference` and 0 eligible sources. With a
   reference, `max_overlap` is unchanged.

### Edge Cases

- Metrics that keep no event count yet (outside the baseline 39 and the interval family) show eligible null with reason
  `not_counted`. That is never a 0 count. They get counts in split MG-3379b.
- Seed means (`--seeds`): `--detail` with `--seeds` is refused (`studio.usage.detail`, exit 2) until MG-3379b.
- The default `studio metrics` output (without the detail flag) keeps its bytes. Stored projects replay unchanged, and no metric
  value changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio metrics --detail` MUST add, for every registered metric: value (number or null), status (`measured` or
  `unknown`), reason (a stable code or null), eligible (an integer, or null with reason `not_counted`), legacy_value (only for
  the four MG-3527 metrics, when unknown), definition and source (from the registry).
- **FR-002**: Reason codes MUST be stable lowercase codes, one per existing unknown condition of the baseline and interval
  metrics (for example `no_pitched_notes`, `no_chord_map`, `no_melody_track`, `melody_too_short`, `fewer_than_two_phrases`,
  `no_pairs`, `no_leaps`, `all_on_or_off_beat`). The human explanation is kept beside the code.
- **FR-003**: A value with eligible 0 MUST be `unknown`, never 0. A value that is 0 with eligible above 0 is `measured`.
- **FR-004**: The melody metrics MUST show their source (`lead`, `theme`, `fallback` with track names, or `none`).
- **FR-005**: The detail view MUST give `key_evidence`, from notes only (`defined` with key, score and margin, or `undefined` with reason) and
  `defaulted` inputs (`key`, `tempo`, when the song does not declare them).
- **FR-006**: The originality screen MUST give `max_overlap` null and `overlap {status: unknown, reason: no_reference,
  eligible_sources: 0}` when there is no reference. With references, its output is unchanged apart from the added `overlap` block
  (`measured`, with the number of sources).
- **FR-007**: No metric value or meaning changes. CHART-read metrics keep their meaning, and no registry row is added (decision
  325). No provider call, no writes. Repeated runs are byte-identical.

### Key Entities

- **Metric detail row**: id, value, status, reason, explanation, eligible, legacy_value, definition, source, melody_source
  (melody metrics).
- **Key evidence**: status, key, score, margin, reason.
- **Overlap block**: status, reason, eligible_sources.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture set (empty, repeated notes, stepwise, silence, polyphonic crossing, unresolved ending, no lead), no
  unknown metric shows a number as its value: 0 of all rows.
- **SC-002**: The stepwise fixture shows one measured 0 and one unknown, as in US1 scenario 4.
- **SC-003**: The empty song's key evidence is `undefined`, and the C-major song's is `defined`, 2 of 2.
- **SC-004**: The screen without a reference gives a null overlap, and the default `studio metrics` bytes are unchanged on the
  existing fixtures.

## Assumptions

- Making `melody.phrase_development` unknown when there is no lead (the draft's AC-1 row) would change a metric that the CHART
  may read. Under the CHART rule, that is a new `@2` metric, and it **needs a research or owner ruling**. Until then the view shows
  the source and counts, and the value is unchanged.
- Changing `max_overlap` from 0 to null without a reference changes the screen output and `originality_screen.json` in packages
  made with `--originality-screen`. The screen's tests, the export originality test and the originality panel test may
  read the field; the plan lists them. The `studio screen` output schema in the command catalog and the MCP screen
  tool's schema each gain the `overlap` property, and the studio schema allows a null `max_overlap`. No MIDI bytes change. This is a reversible lead default, following MG-667's "unknown never zero".
- Estimate: over 3 h. Proposed splits:
  - MG-3379 (detail view for the baseline and interval families, key evidence, defaulted inputs, screen overlap);
  - MG-3379b (eligible counts for the other families);
  - MG-3379c (album order and diversity unavailable with reason and denominator, CX016-0212: an album without enough tracks or
    with unknown inputs gives `unknown` and the track count, never a worst rank);
  - MG-3379d (the studio window's metric panels show the status and reason; GUI, studio window slot).
