# Feature Specification: Versioned cadence routes, two-mode audition and cadence closure (MG-2710)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2710-mg-2710-extends-mg-753-located-harmony-and-cadence-checkers`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2710 (R8-437), a rule-8 addition to the passed MG-753 located harmony and cadence checkers, started under
owner decisions 311 and 323 (group R7-G062, evaluation). Residual acceptance: (1) normalisation and voice-separation
versions and a route to pre-quantised notes; (2) a two-mode audition with ambiguity source and coverage; (3) a half
cadence not counted as closed (contradicted by the MG-756 rule). Partial review rows: NA-0922 (the no-key assertion does
not establish the chord-map key lookup for modulating passages) and NA-0937 (checker provenance is shown, not the routing
of three individual metrics). AC-2..AC-5 of the ledger row are already covered elsewhere and are not repeated here.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which labeller result maps to which ambiguity source? → A: Read the realised finding's span evidence, penultimate
  span first, then final: status Unknown gives `realised_unknown`; status Unlabelled with reason `low_coverage` gives
  `realised_low_coverage`; Unlabelled with any other reason (`empty`, `no_template`, `tie`) gives `realised_unlabelled`.
  `key_differs` means the realised mode's key differs from the chord-map key in effect at that phrase end.
- Q: Which key does the chord-map mode use at a phrase end? → A: The declared key in effect at that phrase end
  (`key_scope` `phrase_end`, MG-753 FR-004); the realised mode uses one song key (`key_scope` `song`). US3's test checks
  the first, and nothing in either mode changes.
- Q: How is the input kind chosen for version 2? → A: From the existing `realisation` field: `mgl_plan` is a score;
  `recorded` and `workspace` with humanize `unknown` are performed. No new input flag.
- Q: Is closure a new rule or finding? → A: No. It is a field of the audition rows only; findings, rule outcomes and the
  seam metric keep their meaning.
- Q: Where are the tests? → A: `backlog.r8_437.ac01` is a CLI script test beside the MG-2700 theory CLI tests (US1);
  `backlog.r8_437.ac02` (US2) and `backlog.r8_437.ac03` (US3) are core tests beside the MG-753 cadence checks.

## Background

MG-753 ships one cadence checker with two modes (`realised_notes`, `chord_map`). Later features added versions on top of
it: the version 2 quantisation guard (MG-885), voice separation `sep/1` (MG-890) and the theory-definitions version 2 entry
point with the `pre/1` onset normalisation for performed input (MG-877). The seam metrics (MG-756) call the checker with
the version 2 guard and `sep/1`. A person using `studio theory check` still gets only the version 1 reading: a recorded,
humanised song is reported as `diagnostic_unquantised` with no way to read it through the pre-quantised route, and the
report does not say which normalisation or voice-separation version it used. The two modes are reported side by side,
but nothing lines them up per phrase end or says why they disagree. A half cadence is an open cadence in music theory;
MG-756's seam rule counts it as a cadence at a boundary (value 1), which some readers take as "closed".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read a performed song through the versioned route (Priority: P1)

A musician checks a recorded, humanised song with `studio theory check --rules cad.type` and asks for theory definitions
version 2 with the `pre/1` normalisation and `sep/1` voice separation. The cadence family is read from the pre-quantised
notes and names every version it used.

**Why this priority**: residual item (1); without it a performed song is never more than a diagnostic.

**Independent Test**: one recorded song with onsets 10-20 ticks off the sixteenth grid: version 1 gives scope
`diagnostic_unquantised`; version 2 with `pre/1` gives `preprocessing: "pre/1"`, `off_grid_notes_after_pre1: 0`, a non-
diagnostic scope and the same subtypes as the quantised original.

**Acceptance Scenarios**:

1. **Given** no new option, **When** `studio theory check` runs, **Then** the output is byte-identical to today's.
2. **Given** `--cadence-definitions 2 --preprocessing pre/1` on a recorded song, **Then** the cadence family carries
   `definitions_version` 2, `preprocessing` `pre/1`, `quantisation_guard` `v2_onset_pre1` and the findings of the
   pre-quantised notes.
3. **Given** `--cadence-definitions 2` on a recorded song without `--preprocessing`, **Then** the cadence family is
   refused with `theory.preprocessing_missing`, naming the song, and the other families still report.
4. **Given** `--voice-separation sep/1`, **Then** each mode report carries `voice_separation` `sep/1` and
   `separated_tracks`.
5. **Given** an MGL plan input (unhumanised), **When** `--preprocessing pre/1` is given, **Then** the input is read as a
   score (no snap applied) and `preprocessing` is absent, as MG-877 defines.

### User Story 2 - Line up the two modes (Priority: P1)

A developer asks for the two-mode audition and reads, per phrase end, the realised and chord-map subtypes, whether they
agree, and when they do not, the source of the ambiguity and the labeller coverage of the two realised spans.

**Why this priority**: residual item (2).

**Independent Test**: a planted passage with three phrase ends: (a) both modes PAC (agree, source `none`); (b) the
realised final span is an open fifth (labeller `unlabelled`, reason `no_template`) while the chord map says I (source
`realised_unlabelled`); (c) no chord map at all (source `no_chord_map`).

**Acceptance Scenarios**:

1. **Given** `--audition`, **Then** the cadence family has a `cadence_audition` object (schema
   `mg.theory.cadence_audition/1`) with one row per phrase end of either mode, sorted by tick.
2. **Given** a disagreement, **Then** `ambiguity_source` is exactly one of `realised_unlabelled`, `realised_low_coverage`,
   `realised_unknown`, `key_differs`, `no_chord_map`, `not_applicable` or `classification` (both spans labelled, same key,
   different subtype), checked in that order; agreement gives `none`.
3. **Given** any row, **Then** `coverage` holds the penultimate and final realised span coverage (6 decimals, null when
   the realised mode has no finding there) and `coverage_floor` the floor used.
4. **Given** no `--audition`, **Then** no `cadence_audition` field is present.

### User Story 3 - Closure in the audition, and key lookup in modulating passages (Priority: P2)

A reader of the audition sees whether each cadence closes: PAC, IAC and PC are `closed`, HC and DC are `open`, `none`
has `closure` `none`. A passage that modulates from C major to G major reads each phrase end's chord-map cadence in the
key in effect at that phrase end.

**Why this priority**: residual item (3) as report-only wording, and review row NA-0922.

**Independent Test**: a phrase ending on V in C major gives HC with `closure` `open` in both modes; a passage with a key
change to G major before its second phrase end gives that phrase end PAC in G (D -> G), not a non-cadence in C.

**Acceptance Scenarios**:

1. **Given** an HC phrase end, **Then** its audition row has `closure` `open`; the `seam.cadence_at_boundary` value of
   the same song is unchanged.
2. **Given** the modulating passage, **Then** the chord-map report's finding at the second phrase end has subtype PAC
   and its evidence key G major; the realised mode, which uses one song key (MG-753), is reported as it is today.

### Edge Cases

- A phrase end found by only one mode gives a row with the other mode's subtype null and source `not_applicable` (the
  other mode's not-applicable reason is copied).
- `--audition` on `--notes` input: the cadence family stays not applicable (`notes_input`), so there is no audition.
- Percussion tracks are never snapped or separated (MG-877, MG-890).
- Options that are not used by the selected rules (no `cad.type`) are refused with `studio.usage.cadence_options`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio theory check` MUST accept `--cadence-definitions 1|2` (default 1), `--preprocessing pre/1` and
  `--voice-separation none|sep/1` (default none); version 2 runs the MG-877 entry point with the song's realisation as
  input kind (recorded input = performed, MGL plan = score). `--preprocessing` needs `--cadence-definitions 2`
  (else `studio.usage.cadence_options`); `--voice-separation sep/1` works with either version (it is an MG-890 option of
  the version 1 checker).
- **FR-002**: Version 2 cadence families MUST name `definitions_version`, `definitions_sha256`, `quantisation_guard`,
  `preprocessing` (when applied) and `voice_separation` (when not none); version 1 output without new options MUST stay
  byte-identical.
- **FR-003**: `--audition` MUST add `cadence_audition` (`mg.theory.cadence_audition/1`) as in US2 and US3, computed from
  the two mode reports only (no new reading of the notes).
- **FR-004**: Each audition row MUST carry `tick`, `bar`, `beat`, `realised`, `chord_map`, `agree`, `ambiguity_source`,
  `coverage` {penultimate, final}, `closure` {realised, chord_map} with `closed` for PAC, IAC and PC, `open` for HC and DC,
  `none` for none and null when the mode has no finding.
- **FR-005**: A test MUST assert the chord-map mode's per-phrase-end key lookup on a modulating passage (NA-0922).
- **FR-006**: No metric value, registry row, seam rule, frozen checker code path or CHART input changes; the seam metrics'
  calls to the checker are untouched. Changing MG-756's count of HC at a boundary, or what `seam.cadence_at_boundary`
  means, **needs a research or owner ruling** and is not planned here. The routing of "three individual metrics"
  (NA-0937) does not name the three metrics; it **needs a research ruling** to name them and is not planned here.
- **FR-007**: Offline, deterministic, Qt-free core; no provider call.

### Key Entities

- **Audition row**: tick, bar, beat, realised subtype, chord-map subtype, agree, ambiguity source, coverage, closure.
- **Versioned cadence family**: the MG-753 result plus the version fields of FR-002.

## Success Criteria *(mandatory)*

- **SC-001**: The performed-song fixture moves from `diagnostic_unquantised` to a non-diagnostic scope under version 2
  with `pre/1`, with the same subtypes as its quantised original.
- **SC-002**: The three planted audition cases give the three expected ambiguity sources; HC gives `open`.
- **SC-003**: Every existing cadence, seam and theory CLI golden is unchanged.

## Assumptions

- "Normalisation" is the `pre/1` onset snap of theory definitions version 2 (MG-877); "voice separation" is `sep/1`.
- "Audition" means lining the two modes up for a person to read; it involves no audio.
- Closure is reported wording only; it is no metric.
