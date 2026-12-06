# Feature Specification: Seam metrics (frozen before any boundary-aware engine)

**Feature Branch**: `feat/mg-745-876-theory-followons`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-756 (R6-014), preamble S1. Seam metrics (frozen before any boundary-aware engine)."

**Ledger**: MG-756 (Round 6 research id R6-014, theme T7 plan-field realisation and seams; informs paper reasons C02-R3
and C17-R3 without moving any claim reason). Kind: build. Cost: offline, 0 USD. Predecessors: MG-644 (R6-001
bootstrap), MG-646 (R6-006 metric validity cards), MG-736 (R6-177 single key-estimate module, `notes_only` mode),
MG-753 (R6-217 realised-notes cadence checker).

## Why

Experiment E17 compares today's engines with the boundary-aware engines of MG-760 (R6-200, melody) and MG-766
(R6-201, transitions). If the measures of a seam were written while those engines are tuned, the engines could be
shaped to the measures. So the seam measures are defined, implemented and frozen first, from the realised notes and the
product's realised-notes cadence checker, never from an engine-side rule. Definitions follow the boundary conventions
already cited for C02-R3: real section boundaries are marked by long notes and by cadential harmony with the tonic at
the phrase end (Dai et al. 2020 and 2022, van Kranenburg and Karsdorp 2020, as cited in the paper outline).

**Who**: people and agents using the MidiGenesis CLI and MCP tools (through the metric registry), and experiment
runners (E17, MG-785; album seams, MG-759).

## Terms

- **Section boundary**: the start tick of every section of a song except the earliest one (sections ordered by start
  tick; a boundary tick shared by two sections counts once; a boundary at tick 0 never counts). The section before a
  boundary is the section that starts last before it (ties: the first declared); the section after is the first
  declared section that starts at it.
- **Seam metric**: one of the six registry metrics of family `seam` (FR-002). Each has one value per boundary and one
  song value.
- **Seam contract**: the reader-facing definitions file `docs/lab/engineering/rounds/round6/contracts/seam-metrics.md`
  and its freeze record (sha256, record time, deviation entries).
- **Boundary-aware engine feature**: MG-760 (R6-200) and MG-766 (R6-201). An engine feature has started when its spec
  directory holds `started.json`.
- **R6-004 songs**: the 24 frozen MGL songs `tests/fixtures/r6/main/songs/main-01.mgl` .. `main-24.mgl`, compiled with
  seed 20261203.

## Clarifications

### Session 2026-12-06

- Q: Why a separate feature? → A: E17 measures engines against these metrics, so the metrics must be frozen first and
  come from the classifier, not from the engine that is built to move them.
- Q: Metric validity? → A: Recorded as `unchecked` in the R6-006 MetricCard.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every boundary of a song gets seam values (Priority: P1)

An experiment runner analyses a song and reads, for every section boundary, the pitch jump, the density step, the
harmonic continuity, the realised cadence, the closing long note and the closing tonic, plus one song value per seam
metric, from the metric registry.

**Why this priority**: E17's primary (the held-out cadence-at-boundary rate) and its secondary seam measures do not
exist without it.

**Independent Test**: `core.r6_seam_metrics` computes the seam report of hand-built songs with known values and of all
24 R6-004 songs and checks every boundary has an entry for every seam metric.

**Acceptance Scenarios**:

1. **Given** the seam contract's worked example (a hand-built two-section song in 4/4 whose melody ends section A
   on a whole-note C5 and starts section B on A5), **When** the seam report is computed, **Then** the one boundary
   reports pitch jump 9 semitones, density step 1/6, harmonic continuity 0.2, cadence PAC, closing long note 1 and
   closing tonic 1, and each song value equals the boundary value.
2. **Given** each of the 24 R6-004 songs, **When** the seam report is computed, **Then** the number of boundaries
   equals the number of section starts after the first, and each boundary has an entry for each of the six seam
   metrics: a value or an unknown entry with a reason from the frozen reason list (a missing entry fails the test).
3. **Given** a song with one section or no section, **When** the seam report is computed, **Then** it has zero
   boundaries and every seam metric's song value is unknown with reason `no_boundary` (never 0).
4. **Given** a boundary where nothing sounds in the melody before it, **When** the seam report is computed, **Then**
   that boundary's pitch jump, closing long note and closing tonic are unknown with reason `no_melody_before`, and the
   song values average only the defined boundaries.
5. **Given** the worked example, whose realised harmony gives a perfect authentic cadence at the end of section A (V
   then I in the notes_only key, soprano on the tonic), **When** the seam report is computed, **Then** the boundary's cadence entry
   is `PAC` from the realised-notes cadence checker and the song's cadence-at-boundary value is 1.
6. **Given** the same song with a declared chord map that says something different (IV then ii), **When** the seam
   report is computed, **Then** the cadence entry is unchanged (the realised mode never reads the chord map or the
   declared key).

---

### User Story 2 - Seam values are reachable where the registry is reported (Priority: P1)

A person or agent runs `midigenesis analyze --all` or `midigenesis_ws studio analyze seeds` and finds the six seam
metric ids, and with `analyze --all` also the per-boundary values, without a new command.

**Why this priority**: experiments run only through the CLI; a metric that is not in the registry output cannot be
used.

**Independent Test**: `cli.r6_seam_metrics_in_analyze` runs both commands on an R6-004 song and checks the output.

**Acceptance Scenarios**:

1. **Given** an R6-004 song file, **When** `midigenesis analyze FILE --all` runs, **Then** it exits 0, its `metrics`
   object holds the six seam ids, and its `seams` object lists one entry per boundary with the tick, bar and each
   seam metric's value or unknown reason.
2. **Given** the same song, **When** `midigenesis_ws studio analyze seeds --spec FILE --n 1 --json` runs, **Then** it
   exits 0 and its metric list holds the six seam ids.
3. **Given** `midigenesis analyze FILE` without `--all`, **When** it runs, **Then** its output is unchanged (no
   `seams` object, the 39 baseline metrics only).

---

### User Story 3 - The definitions are frozen before any boundary-aware engine starts (Priority: P1)

The lead and research can show that the seam definitions were fixed, and their hash recorded, before MG-760 or MG-766
started, and that any later change carries a deviation entry.

**Why this priority**: the frozen order is the reason this feature exists; without it E17 cannot rule out tuning to
the measure.

**Independent Test**: `governance.r6_seam_contract_frozen` checks the contract hash against its freeze record, the
record time against the start times of MG-760 and MG-766, and that no generator source refers to the seam metrics;
its self-test cases plant each failure.

**Acceptance Scenarios**:

1. **Given** the committed contract and freeze record, **When** the governance check runs, **Then** it passes and
   prints the accepted hash.
2. **Given** a contract whose hash differs from the recorded one and no deviation entry names the new hash, **When**
   the check runs (self-test), **Then** it fails.
3. **Given** a changed contract with a complete deviation entry (date, reason, old, new, e17 reference), **When** the
   check runs (self-test), **Then** it passes.
4. **Given** an engine feature whose `started.json` time is earlier than the freeze record time, **When** the check
   runs (self-test), **Then** it fails.
5. **Given** a generator source that includes the seam metric header or names a seam metric function, **When** the
   check runs (self-test), **Then** it fails.

### Edge Cases

- Two sections that start at the same tick: one boundary.
- A boundary inside a bar (a section starting off a bar line): the windows still use the bar that ends at or holds
  the tick before the boundary and the bar that holds the boundary (FR-004).
- Percussion-only material across a boundary: density step is defined (percussion counts), harmonic continuity and
  pitch jump are unknown.
- Realised cadence not applicable at a boundary (unknown chord, unlabelled span, no key): the cadence entry is unknown
  with the checker's reason; the boundary is excluded from the cadence song value.
- Songs whose cadence report scope is `diagnostic_polyphonic` or `diagnostic_unquantised`: the values are reported
  with the scope; consumers apply MG-753's consumer rule (FR-008).
- Songs with more than 256 bars: no cap; every boundary is computed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute a seam report for any composition: its boundaries (FR-003), and for each
  boundary and each seam metric a value or an unknown reason.
- **FR-002**: The metric registry MUST hold six descriptor metrics in a new family `seam`, version 1, with these ids:
  `seam.pitch_jump`, `seam.density_step`, `seam.harmonic_continuity`, `seam.cadence_at_boundary`,
  `seam.closing_long_note`, `seam.closing_tonic`. Each song value is computed from the per-boundary values by FR-005;
  the per-boundary values appear in the value's explanation text.
- **FR-003**: Boundaries MUST follow the Terms definition; a song with fewer than two distinct section start ticks has
  zero boundaries.
- **FR-004**: Per-boundary definitions (B = boundary tick, Q = ticks per quarter note, "the melody" = the registry's
  melody line, the same as the interval family):
  - pitch jump = |first melody pitch with onset in [B, end of the section after) − last melody pitch with onset in
    [start of the section before, B)|, in semitones; unknown `no_melody_before` or `no_melody_after`;
  - density step = |a − b| / max(a, b), where b and a count note onsets (all tracks, percussion included) per quarter
    note in the bar holding B − 1 and in the bar holding B; unknown `silent_both` when both are 0;
  - harmonic continuity = Jaccard similarity of the pitch-class sets of the pitched notes sounding in [B − Q, B) and in
    [B, B + Q); unknown `no_harmony_before` or `no_harmony_after` when a set is empty;
  - cadence at boundary = the subtype (PAC, IAC, HC, PC, DC, none) of the realised-notes cadence checker at the phrase
    end it derives from the section that ends at B (notes_only key of MG-736); unknown with the checker's
    not-applicable reason;
  - closing long note = 1 when the last melody note before B (as for pitch jump) lasts at least 1.25 quarter notes,
    else 0; unknown `no_melody_before`;
  - closing tonic = 1 when that note's pitch class is the tonic of the notes_only key, else 0; unknown
    `no_melody_before` or `no_key`.
- **FR-005**: Song values: the mean over the boundaries where the metric is defined (pitch jump raw in semitones,
  normalised min(1, raw / 12); the other five raw = normalised, 0..1); the cadence song value is the share of defined
  boundaries whose subtype is PAC, IAC, HC, PC or DC. A song value with no defined boundary is unknown (`no_boundary`
  or the reason `no_defined_boundary`), never 0. Confidence = min(1, defined boundaries / 4).
- **FR-006**: The cadence entries MUST come only from the product's realised-notes cadence checker (MG-753) with the
  MG-736 notes_only key: no engine rule, no chord-map reading, no declared key.
- **FR-007**: `midigenesis analyze --all` MUST print the six seam ids in `metrics` and add a `seams` object with the
  per-boundary entries; `studio analyze seeds` MUST list the six ids; output without `--all` is unchanged; no new
  command and no new exit code is added (exit codes stay 0 ok, 2 usage, 3 io, 4 parse); an unknown seam value is a
  reason in the output, never an error.
- **FR-008**: Every seam report and the `seams` object MUST state the cadence report's scope and scope flags; the
  contract states MG-753's consumer rule: boundaries in `diagnostic_polyphonic` or `diagnostic_unquantised` scope are
  excluded from primaries or reported separately with their counts, never pooled.
- **FR-009**: The definitions MUST be written to the seam contract before implementation, with a freeze record holding
  its sha256 and record time; a later change needs a deviation entry (date, reason, old hash, new hash, E17 reference).
- **FR-010**: `governance.r6_seam_contract_frozen` MUST fail when the contract hash matches neither the recorded hash
  nor the last deviation's new hash, when MG-760 or MG-766 started before the freeze record time, or when any source
  under the generators module refers to the seam metric functions or header; it carries self-test cases for each.
- **FR-011**: This feature MUST NOT change any generator source; seam metric cards are `unchecked` (MG-646).
- **FR-012**: The seam computations MUST stay in the Qt-free core, read no file, open no connection and be
  deterministic (byte-identical JSON for the same input).
- **FR-013**: Seam reports, CLI output and evidence MUST hold musical data and repository-relative paths only: no
  credentials, no user home paths, no provider payloads.

### Key Entities

- **Seam boundary**: tick, bar, index, the section names before and after, per seam metric a value or unknown reason,
  and the cadence subtype and scope.
- **Seam report**: boundaries, song values, key used (notes_only), cadence scope and flags, schema `mg.seam_report/1`.
- **Freeze record**: contract path, sha256, record time, deviation entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 24 of 24 R6-004 songs, every boundary has an entry for each of the six seam metrics (value or
  unknown with a listed reason).
- **SC-002**: The hand-built fixtures reproduce the values stated in the contract's worked examples exactly (pitch
  jump, closing long note, closing tonic) or within 1e-9 (ratios).
- **SC-003**: The freeze record time precedes the start of MG-760 and MG-766 (or they have not started), and the
  governance check's five self-test cases each give the expected verdict.
- **SC-004**: The diff of this feature touches no file under the generators module.
- **SC-005**: The three named tests pass: `core.r6_seam_metrics`, `governance.r6_seam_contract_frozen`,
  `cli.r6_seam_metrics_in_analyze`.

## Assumptions

- Section ends between sections are the only boundaries; the song's final end is not a seam.
- The quarter note is the beat unit of the windows in every metre (a frozen convention, stated in the contract).
- The 1.25-quarter threshold of the closing long note follows the MTC rule cited for C02-R3 (van Kranenburg and
  Karsdorp 2020); its other conditions (followed by a shorter note, measure-completing position) are not used.
- All 24 R6-004 songs are `diagnostic_unquantised` for the cadence checker (MG-753); the values are still reported,
  with the scope.
