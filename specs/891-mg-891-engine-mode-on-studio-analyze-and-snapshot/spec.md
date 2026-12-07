# Feature Specification: `--engine-mode` on studio analyze and snapshot, and a seams block in studio analyze --all

**Feature Branch**: `feat/mg-775-891-exp-analyze-route`

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-891 (Round 6 follow-ups, amendment window 2026-12-06b). `--engine-mode default|boundary-aware` on
`studio analyze` and on `studio snapshot --out` for .mgl inputs (the mode reaches the realisation only), plus a
structured `seams` block in `studio analyze --all`, the seam report that legacy `midigenesis analyze --all` prints.
MG-785's run of record (E17) waits on this feature. Predecessors MG-756 (seam metrics, pass), MG-760 (boundary-aware
melody engine, pending: its `--engine-mode` contract is fixed on its branch), MG-651, MG-652 (pass).

## Divergence note

MG-760 reached main at 3a49baf50 during planning (merged into this branch at 45727bbd1). Specify..tasks ran against MG-760's fixed contract (the mode values `default` and
`boundary-aware`, the realisation of an MGL plan for a seed and a mode, the usage error for any other value). The seams
block and the seam-guard entries do not depend on MG-760 and are implemented first; `--engine-mode` is wired when
MG-760 reaches main (pipelined Spec Kit, schedule rule 2).

## Why

E17 compares seam metrics of songs realised in default and boundary-aware mode through the scriptable studio CLI. Today
only the legacy CLI prints the seam report, and only `studio reproduce` and `mgl compile` will take the mode. MG-891
lets one studio CLI path realise an MGL plan in either mode and report its seams, without giving the realisation (the
engine or compiler) any access to the held-out seam measures.

**Who**: the experiment runner (E17, MG-785) and the research lead who audits that the measures stay held out.

## Clarifications

### Session 2026-12-06

- Q: How does research condition 1 ("exactly one allow-list line") meet the guard, which counts each guarded pattern
  per file and needs the seam header included as well as the report called? → A: (lead decision, reversible, sent to
  research for review with the branch sha) one analysis-only source file and one use site: that file is the only CLI
  source that names the seam report; it needs one entry for the header include (count 1) and one for the report call
  (`seamReport`, count 2: the report and its serialisation in one expression), both with the reason naming MG-891 and
  "analysis only". A single entry would need the header to arrive through another header, which hides the use from
  the guard, so it is not done. If research rules otherwise, only the allow list changes.
- Q: Which source holds the seams code? → A: a new analysis-only source `src/cli/studio_analyze_seams.cpp` with one
  function that returns the seams block of a song; `studio analyze --all` calls it. Neither the snapshot source nor
  the export source (which realises and writes files) nor mgl_cli.cpp names the seam report.
- Q: How is byte-equality with legacy `midigenesis analyze --all` checked, given that it reads MIDI or project files and
  not MGL plans? → A: each R6-004 song is realised once in default mode with `midigenesis mgl compile --seed 1` to a
  MIDI file; legacy `analyze --all FILE` and `studio analyze --all --input FILE` then read the same file, and their
  seam values are compared after one shared serialisation (byte-equal JSON text). `studio analyze --all --mgl PLAN`
  (default mode, seed 1) is also compared with legacy `analyze --all` of the project file the same compile writes (a MIDI
  file drops the track roles the lead-based seam measures read; found during implement).
- Q: What does `--engine-mode` do with `--seeds LIST`? → A: every listed seed is realised in the given mode; the seams
  block is of the analysed song (the `--seed` realisation, 1 when absent).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seams block in studio analyze --all (Priority: P1)

The runner calls `studio analyze --all` on a song and receives, beside the registry report, a `seams` block that is the
same per-boundary seam report the legacy `midigenesis analyze --all` prints for the same song.

**Why this priority**: E17's measures; independent of MG-760.

**Independent Test**: `cli.r6_studio_analyze_seams_block`.

**Acceptance Scenarios**:

1. **Given** each of the 24 R6-004 songs realised in default mode as a MIDI file, **When** both `midigenesis analyze
   --all FILE` and `studio analyze --all --input FILE` run, **Then** the studio `seams` block is byte-equal to the
   legacy `seams` value (same serialisation) for all 24 songs.
2. **Given** `studio analyze` without `--all`, **When** it runs, **Then** the output has no `seams` block and is
   otherwise unchanged.

### User Story 2 - `--engine-mode` reaches the realisation only (Priority: P1)

The runner passes `--engine-mode boundary-aware` to `studio analyze --mgl PLAN` or `studio snapshot --input PLAN.mgl
--out FILE` and the plan is realised in that mode; the analysis and the written file are of that realisation.

**Why this priority**: E17's arm switch.

**Independent Test**: `cli.r6_studio_analyze_engine_mode`.

**Acceptance Scenarios**:

1. **Given** an MGL plan and no `--engine-mode` (or `--engine-mode default`), **When** analyze or snapshot runs,
   **Then** the realised song and any written file are byte-identical to those before this feature, and the JSON output
   differs only by the new `seams` block (analyze `--all`) and the `realisation` object (FR-009).
2. **Given** a hand-built or planted MGL plan and `--engine-mode boundary-aware`, **When** snapshot `--out` writes the
   MIDI file, **Then** it equals the file `midigenesis mgl compile` writes for the same plan, seed and mode, and the
   reported source names the mode.
3. **Given** `--engine-mode` with any other value, **When** either command runs, **Then** it fails with the usage exit
   code and the message lists `default|boundary-aware`.
4. **Given** `--engine-mode` with a non-MGL input (.mid, .mgproj, `--project`), **When** either command runs, **Then**
   it fails with a usage error: the mode applies to realising a plan only.

### User Story 3 - The seam measures stay held out (Priority: P1)

Research audits that only the analysis command reaches the seam report, and that snapshot (a realisation path) never
does.

**Independent Test**: `governance.r6_seam_contract_frozen` (with its planted self-tests) and
`cli.r6_seam_metrics_in_analyze`.

**Acceptance Scenarios**:

1. **Given** the CLI sources, **When** the seam guard runs, **Then** the only new allowed use is in one analysis-only
   command source, with exact counts and a reason naming MG-891 and "analysis only"; no entry names mgl_cli.cpp, the
   snapshot source or any compile path.
2. **Given** a planted copy of that source with one extra seam-report use, **When** the guard self-test runs, **Then**
   the guard refuses it.

### Edge Cases

- A song with no section boundary: the seams block is the seam report of zero boundaries (as legacy prints it).
- `--engine-mode` given twice or empty: usage error.
- `--seeds LIST` with `--engine-mode`: each seed is realised in the given mode.
- `--humanize on`, or a non-zero `--groove`: usage error; no MGL realisation can honour it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio analyze --all` MUST add a `seams` block equal to the legacy seam report of the analysed song
  (the same serialisation as `midigenesis analyze --all`); without `--all` there is no block.
- **FR-002**: `studio analyze` and `studio snapshot` MUST accept `--engine-mode default|boundary-aware` for .mgl inputs
  (`--input`, `--mgl`, `--spec`); the value is passed only to the realisation of the plan (the same realisation as
  `midigenesis mgl compile --engine-mode`); default when absent; any other value, or the option with a non-MGL input,
  is a usage error (`studio.usage.engine_mode`, exit 2, the message lists `default|boundary-aware`). "The realisation
  only" means the mode is set only on the MGL compile of the plan (and on the `--seeds` re-realisations); the analysis
  and seam code receive the realised song and never the mode.
- **FR-003** (research condition 1): the seam-guard allow list gains entries for ONE analysis-only command source only
  (`src/cli/studio_analyze_seams.cpp`: the header include, count 1, and `seamReport`, count 2), with exact counts and a
  reason naming MG-891 and "analysis only"; never mgl_cli.cpp, the snapshot source, the export source or a compile path.
  Two entries rather than research's "one line" (clarification 1) is a reversible lead decision sent to research for
  review; `--engine-mode`
  reaches the realisation only.
- **FR-004** (research condition 2): the snapshot source gains no seam pattern. If one were needed, work stops and it is
  reported to research as a separate entry for review.
- **FR-005** (research condition 3): the seam guard's self-test plants one extra use in the allowed source and the guard
  refuses it.
- **FR-006** (research condition 4): the seams block is byte-equal to legacy `midigenesis analyze --all`'s seam report
  on the 24 R6-004 songs in default mode, checked by a named test.
- **FR-007** (research condition 5, no peek): until seam deviation 3 (MG-890) is recorded, MG-891's tests run
  `--engine-mode boundary-aware` only on hand-built or planted fixtures, never on the R6-004 songs, the E17 variants or
  any MG-760/MG-766 output; no seam metric or analyze runs on MG-760/MG-766 output; every test log names its inputs.
- **FR-009**: `studio analyze` and `studio snapshot` MUST accept `--humanize off` and `--groove 0` as assertions of the
  unhumanised realisation of an MGL plan (an MGL realisation never humanises and applies no groove). Any other value is
  a usage error (`studio.usage.humanize`, `studio.usage.groove`, exit 2), and so is either option with a non-MGL input. When the
  input is an MGL plan, `analyze --all` and snapshot report a `realisation` object (source, seed, engine mode, humanize,
  groove, and notes_sha256 of the realised notes by the seam report's scored-notes rule), and only then; tested by `cli.r6_studio_analyze_engine_mode`. These are the option names the E17 runner (MG-785) uses (lead request 2026-12-06).
- **FR-008**: default-mode outputs of analyze and snapshot are unchanged apart from the new `seams` block; the studio
  catalog documents the options (`engine_mode`, `humanize`, `groove`) and the output keys (`seams`, `realisation`).

### Key Entities

- **Seams block**: the per-boundary seam report of the analysed song (boundaries, song values, scored tracks), the
  legacy serialisation.
- **Engine mode**: `default` or `boundary-aware`; a realisation setting of an MGL plan, never an analysis setting.

## Success Criteria *(mandatory)*

- **SC-001**: 24 of 24 R6-004 songs: studio seams block byte-equal to the legacy seam report (default mode).
- **SC-002**: 0 seam-pattern uses outside the allowed entries; the planted extra use is refused (1 of 1) and the
  guard's printed self-test count includes the new planted cases.
- **SC-003**: 0 boundary-aware runs on R6-004 songs, E17 variants or MG-760/MG-766 output in MG-891's tests (logs name
  every input).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze|cli\.r6_studio_analyze_engine_mode|cli\.r6_studio_analyze_seams_block)$"` passes.
- **SC-005**: `--humanize off --groove 0` is accepted with an MGL input on both commands; `--humanize on` and
  `--groove 1` are refused with exit 2 (2 of 2 cases per command).

## Assumptions

- MG-760's contract is as fixed on its branch: mode names `default` and `boundary-aware`, realisation by seed and mode,
  the default leaving song hashes unchanged.
- The seam report code (MG-756, hash-frozen) is not changed; only its callers.
- Offline only; no provider; 0 USD.
