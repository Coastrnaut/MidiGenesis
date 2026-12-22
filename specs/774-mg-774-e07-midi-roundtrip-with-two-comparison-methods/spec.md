# Feature Specification: E07 MIDI roundtrip with two comparison methods

**Feature Branch**: `feat/mg-772-816-experiment-prebuild`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-774 (R6-028), theme T8 (Export fidelity); kind experiment; cost offline. Runs the preregistered entry E07
(docs/lab/round6/experiments-r6.md#e07, entry sha256
`79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c`) unchanged. Informs paper reasons C08-R2, C08-R4,
C08-R1; moves no claim reason (evidence weight check, no family).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI, a synthetic
recorded corpus and a planted root holding the real E07 entry, run with the slot's Release binaries; dry runs, never
of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-07/result.md remain the only open task.

## Why

Claim C08 says the studio's exports are faithful or list what they drop. E07 exports every census song as a Standard
MIDI File (with the MusicXML export in the same package), re-imports the SMF, and compares notes, tempo map and metre
map with two in-house methods, an exact event diff and an onset/pitch F1. Every difference must appear in the export's
own drop report; an unreported difference falsifies the check. As secondary checks (the former E66) the accepted
recorded LLM plans and the R6-004 songs go through compile, decompile, compile and through export with re-import.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Is the MusicXML file re-imported? → A: No. No MusicXML reader exists on main and Round 6 adds none; the MusicXML
  note F1 secondary is dropped as a logged pre-freeze deviation (RP-169 U1); the MusicXML export itself is still
  exercised in every package export.
- Q: Is a third-party reader part of the pass? → A: No. The two in-house methods are the registered analysis; a third-
  party reader is an optional extension outside the pass (no download in Round 6).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data read through the R6-220 corpus loader, labelled with model
  and date; the mock arm is a pipeline check only.

### Session 2026-12-22

- Q: Where does the E07 evidence that FR-009 asks for live? → A: In the recorded result.json fields of the frozen registry record (4a638e5a2a), not in separate units.json or roundtrip-paths.json files; the record is never rewritten or split (lead decision under owner decision 322, reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export, re-import and compare the census (Priority: P1)

The agent runs E07 through the preregistered runner. Each census unit (each engine fixture and each of the 24 R6-004
songs, seed 20261203) is exported as a package (SMF, MusicXML and the export drop report) through the studio CLI; the
SMF is re-imported and written again; notes, tempo map and metre map of the two SMF files are compared by both methods.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e07`.

**Acceptance Scenarios**:

1. **Given** every unit round-trips with no difference, **When** the analysis runs, **Then** the fraction of notes
   round-tripped exactly is 1.0, unreported differences are 0 and the outcome is `support`.
2. **Given** a unit whose re-imported notes differ and whose drop report names that track for the SMF, **When** the
   analysis runs, **Then** the difference is counted as reported and the outcome stays `support`.
3. **Given** a unit whose notes, tempo map or metre map differ with no drop-report item covering it, **When** the
   analysis runs, **Then** the difference is listed as unreported and the outcome is `contrary`.
4. **Given** a build without the export or re-import command, **When** E07 runs, **Then** the outcome is
   `not_estimable` with the reason and a coverage table.

### User Story 2 - Recorded plans and R6-004 songs through both paths (Priority: P2)

The accepted recorded plans (read through the recorded-plan corpus loader with each plan's sha256 checked) and the
R6-004 songs go through the decompile path (compile, decompile, compile) and the export path (export with re-import),
the two X8 overlap plans listed first.

**Independent Test**: `research.r6_e07`.

**Acceptance Scenarios**:

1. **Given** recorded plans that round-trip on the export path, **When** the analysis runs, **Then** the per-path count
   of items with a lost or added note event or a tempo or metre difference is 0 and the X8 plans are listed first.
2. **Given** no studio command that decompiles, **When** the analysis runs, **Then** the decompile path is reported
   `not_estimable` with that reason and the primary outcome is unaffected.
3. **Given** a checkout without the recorded sources, **When** the analysis runs, **Then** the recorded-plan part is
   `not_estimable` with the missing sources listed; no cell is synthesised.

### Edge Cases

- A crash (recorded exit code) or a timeout is a pre-declared technical failure: excluded, counted and listed; the
  census is then incomplete and the outcome is `not_estimable`.
- A recorded plan whose file sha256 differs from its cell is excluded by the loader and listed.
- MusicXML is exported but not re-imported (no reader exists): the MusicXML note F1 secondary is a logged pre-freeze
  deviation (RP-169 U1), never measured.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E07 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output (`studio export --format package`, `studio snapshot`).
- **FR-002**: Units: every engine fixture plus the 24 R6-004 songs, seed 20261203 (census); secondary units: the R6-004
  songs plus every accepted recorded plan with its cell seed.
- **FR-003**: Method 1 (exact event diff): note events (track, onset, pitch, duration, velocity, channel), tempo map and
  metre map compared as multisets. Method 2 (onset/pitch F1): (onset, pitch) pairs over all tracks, precision, recall,
  F1 and the count of unmatched pairs.
- **FR-004**: Primary: fraction of notes round-tripped exactly (method 1). Secondaries: tempo and metre map identity;
  drop-report agreement; per-path counts for the recorded plans and R6-004 songs (onsets and pitches separate from
  durations and metre); red-team cases RT-C08-2 (the two methods disagree on a unit's difference count by more than
  2x; upheld by one unit) and RT-C19-2 (a reference or licence label lost on a path).
- **FR-005**: An unreported difference is a method-1 difference kind (notes of a track, tempo map, metre map) with no
  drop-report item whose target is an SMF file and whose track (or no track) covers it.
- **FR-006**: Outcome: `support` when every census unit is observed and unreported differences are 0 (support predicate
  `unreported_differences == 0`); `contrary` on any unreported difference; `not_estimable` when a census unit is not
  observed. `null` is not used (census). `not_run` (a runner refusal) is a blocker. No test, no interval, no p.
- **FR-007**: The pre-freeze MusicXML deviation (RP-169 U1) is recorded in deviations.md of every run.
- **FR-008**: Recorded data only through the corpus loader, labelled `recorded <model> <date>`; missing cells are counted
  and listed, never synthesised; Claude and local cells are never pooled. Only accepted plans enter (cells the loader
  grades bindable: status ok, plan file present, sha256 equal); failed cells have no plan to round-trip and are counted
  per arm, not scored. The two X8 overlap plans are the `local-llm-tools` cells of prompt P012 seed 2026 and prompt
  P025 seed 7.
- **FR-009**: Evidence: result.md and result.json under docs/lab/engineering/rounds/round6/results/E-07/ (the frozen
  registry record; never rewritten or split). The data lives in these result.json fields: `coverage` (one row per unit,
  50 units, with its status), `primary` (method 1, SMF: `n_units`, `notes`, `exact`, `estimate`), `secondary.paths.export.r6_songs`
  (method 2 counts over the r6 songs: `items`, `observed`, `onset_pitch_unmatched`, `with_lost_or_added_note`,
  `with_tempo_or_metre_difference`, `duration_or_velocity_only`), `secondary.paths.decompile` (not_estimable with its
  reason), `secondary.paths.x8` and `secondary.drop_report`. Per-unit counts of each method are not in the record: the
  method counts are aggregates.
- **FR-010**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Only pre-declared technical
  failures are excluded, each counted and listed.
- **FR-011**: Offline only: no provider, no network, 0 USD; no third-party reader is downloaded; evidence holds no
  credentials, no prompt or reply text and no home-directory path.

### Key Entities

- **Unit**: kind (engine fixture, R6-004 song, recorded plan), file, seed, label.
- **Comparison**: notes exported, notes matched exactly, differences by kind and track, F1 figures, tempo/metre identity.
- **Drop report**: items (kind, target, track, disposition) from the export.
- **E07 result**: outcome, primary, secondaries, red-team cases, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every census unit is compared by both methods or listed in the coverage table.
- **SC-002**: 100% of planted unreported differences are listed and end `contrary`; planted reported differences do not.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e07` passes.

## Assumptions

- Engine fixtures: the same 26 MGL plans as E01 (tests/fixtures/mgl/corpus/songs, .../exercises, tests/fixtures/mgl/genres;
  lead decision, reversible).
- The package export holds the SMF (full_composition.mid), the MusicXML score and the drop report (export_report.json);
  re-import is `studio snapshot --input <SMF> --out <SMF>`.
- No studio command decompiles on main dde65554a (`midigenesis mgl decompile` is not a studio CLI command); the decompile
  path is discovered from the catalog and stays `not_estimable` until one exists.
- RT-C19-2: no reference or licence label exists in the package manifest or the SMF on main, and the MCP path is not a
  studio CLI path, so RT-C19-2 is reported `not_estimable` with that reason (reported as a preregistration mismatch).
- No product change: mg_core stays Qt-free. The R6-004 songs are LLM-written plans (MG-659) and are labelled so.
