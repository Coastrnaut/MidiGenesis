# Feature Specification: reproduce: rebuild every reported number on the evidence build

**Feature Branch**: `feat/mg-800-824-paper-pipeline`

**Created**: 2026-12-06

**Status**: Draft (pre-built and tested on synthetic planted roots before MG-769)

**Input**: MG-823 (R6-243); kind build; cost offline; part (c) of the Paper v2 evidence pack; informs paper reasons
C20-R1, C20-R4 (moves no claim reason). Behaviour: anyone with the repository and the recorded toolchain can rebuild
every Round 6 number with one command that fails loudly on a difference (Peng 2011, doi:10.1126/science.1213847; Lamb
and Zacchiroli 2022, doi:10.1109/MS.2021.3073045).

## Divergence note

Pre-built before the evidence build (MG-769): there is no evidence-build record and no result of record yet, so the
command and its tests run on planted roots (a few planted entries, the slot's binaries recorded as the planted evidence
build, results and rendered tables committed in the planted root). The real reproduction is part of MG-826 after every
entry has a result.

## Clarifications

### Session 2026-12-06

Recorded from docs/lab/round6/prompts.md#r6-243 step 2 (no question asked).

- Q: Which timing fields? → A: Exactly start_utc, end_utc, wall_ms, duration_s, per-stage durations and the E46 timing values; the list is frozen in the script and printed in the report (FR-005; the runner's own spellings of the same fields, started_utc, ended_utc and duration_ms, are listed beside them).
- Q: Binaries? → A: Built by the person from the recorded commit and preset; matched on commit, preset and compiler version, never on binary sha256 (FR-002: the preset is matched through the record's configuration folder, which names the preset, and the CLIs' `--version --json` fields; reversible lead decision: build type, /fp mode and Qt flag are matched too, as the runner's existing evidence-build check does).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rebuild every number and agree (Priority: P1)

A person checks out the repository, builds the evidence commit with the recorded preset and runs one command naming
that build. The command checks the build, re-runs every registered entry on recorded data and frozen fixtures,
re-renders the claim table and the Results v2 tables from the re-run results and compares every number with the
committed ones. When everything agrees it says `reproduced` and exits 0.

**Why this priority**: the deliverable.

**Independent Test**: `governance.r6_reproduce_rebuilds`.

**Acceptance Scenarios**:

1. **Given** a root with committed results, claim table and tables and a build of the recorded commit, **When** the
   command runs, **Then** the outcome is `reproduced`, exit 0, and the report counts every compared entry and every
   compared rendered file.
2. **Given** the same, **When** the command runs, **Then** no committed file changes and the re-run is never served
   from a committed result (every entry runs again).

### User Story 2 - A difference fails loudly (Priority: P1)

**Independent Test**: `governance.r6_reproduce_planted_difference`.

**Acceptance Scenarios**:

1. **Given** a committed result with one digit of one reported number changed, **When** the command runs, **Then** the
   outcome is `differs`, exit 5, and the first difference names the entry, the file, the field path, the committed and
   the rebuilt value.

### User Story 3 - Timing never fails (Priority: P1)

**Independent Test**: `governance.r6_reproduce_timing_tolerated`.

**Acceptance Scenarios**:

1. **Given** a committed result whose only change is in a timing field, **When** the command runs, **Then** the outcome
   is `reproduced`, exit 0, and the report lists that field under timing with both values.
2. **Given** a change in a volatile field (host, absolute path, process id, binary sha256), **When** the command runs,
   **Then** it is ignored and counted, never a difference.

### User Story 4 - The wrong build is refused (Priority: P1)

**Independent Test**: `governance.r6_reproduce_wrong_build`.

**Acceptance Scenarios**:

1. **Given** a build whose source commit, build type, /fp mode, Qt flag or compiler differs from the evidence-build
   record, **When** the command runs, **Then** the outcome is `wrong_build` naming the differing field, exit 5, and no
   entry runs.

### Edge Cases

- No evidence-build record (before MG-769) or no build folder: exit 3 (io), nothing runs.
- An entry with a committed result that the re-run does not produce (failed, not_run): `differs`.
- An entry without a committed result that the re-run now produces: `differs` (a result that was never committed).
- No committed claim table or tables (before MG-826): those files are reported as `not_committed` and not compared;
  the results are still compared.
- E46's timing values (its primary is a wall-time slope): every difference in E46's numbers is timing class, listed,
  never failing.
- Bad arguments: exit 2. A run folder that exists and is not empty, or a re-run that the pipeline itself could not do
  (run-all exits non-zero): exit 3 with run-all's error.
- A committed rendered file whose re-render differs only in lines that name E46 (its table row or its inline numbers):
  timing, listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Command `python -I scripts/experiments/evidence.py reproduce --build-dir DIR [--root DIR] [--out DIR]`
  where DIR holds one folder per configuration of the evidence-build record.
- **FR-002**: Build check first: every CLI of every configuration in the evidence-build record must report, through its
  `--version --json`, the recorded source commit, build type, /fp mode, Qt flag and compiler; binary sha256 is never
  compared. A mismatch gives outcome `wrong_build` (exit 5) before any entry runs.
- **FR-003**: Re-run: every registered entry runs again through the unattended pipeline (run-all with reuse switched
  off) into a fresh run folder (default `<root>/out/reproduce/<commit>-<n>`); it never reads earlier out/ runs.
- **FR-004**: Re-render: the family table, the claim table and the Results v2 tables are rendered from the re-run
  results with the same commands as the committed ones (`claims holm`, `claims table`, `tables`).
- **FR-005**: Compare with three tolerance classes frozen in the script and printed in the report: **exact** (every
  other value, number, hash and count of each committed result.json and manifest.json, and every line of the committed
  claim-table.md and tables/*.md), **volatile** (the bundle's volatile keys (host, process id, working folder, binary
  sha256 and the like), absolute-path strings and the commit of the checkout that drove the re-run (`driving_commit` and
  the clean-tree check detail; the evidence commit itself is held by the build check, reversible lead decision);
  ignored and counted) and **timing** (start_utc, end_utc and their
  runner spellings started_utc and ended_utc, wall_ms, duration_s and duration_ms, per-stage durations (keys under
  `stages` ending in `_s` or `_ms`) and every value of E46; listed with both values, never failing).
- **FR-006**: Outcomes: `reproduced` (exit 0) when no exact difference; `differs` (exit 5) with the first exact
  difference (entry folder or rendered file, field path or line, committed and rebuilt value) and the full list;
  `wrong_build` (exit 5). Tool failures use the other R6-061 classes: 2 usage, 3 io. Comparison order (which fixes
  the first difference): entries in experiments-file order (result.json, then manifest.json, JSON keys sorted), then
  claim-table.md, then tables/*.md by file name, lines in order.
- **FR-007**: Output: a JSON summary on stdout and `reproduce-report.json` in the run folder (outcome, first
  difference, differences, timing list, volatile count, compared counts, the frozen class lists, the build check).
- **FR-008**: Offline: no provider and no network connection, 0 USD; LLM evidence only from recorded data; never
  writes a committed file; never reads out/ caches.

### Key Entities

- **Evidence-build record**: docs/lab/engineering/rounds/round6/evidence-build.json (MG-769): source commit and one
  configuration per build folder with preset, build type, /fp mode, Qt flag, compiler, CLIs.
- **Difference**: where (entry folder and file, or rendered file and line), path, committed value, rebuilt value,
  class.
- **Report**: outcome, build check, compared counts, differences, timing, volatile count, class lists.

## Success Criteria *(mandatory)*

- **SC-001**: A rebuild of the recorded commit reproduces 100% of compared numbers (outcome `reproduced`).
- **SC-002**: A planted one-digit change outside the timing class is caught 100% of the time, named precisely.
- **SC-003**: A planted timing-only change never fails and is always listed.
- **SC-004**: A build of another commit is refused before any entry runs.

## Assumptions

- The person builds the evidence commit with the recorded preset; binaries are never committed.
- Results of record are deterministic apart from the timing and volatile classes (MG-795 clean-room evidence); a
  difference anywhere else is a finding, never tolerated.
- MG-826 runs the real reproduction after every entry has a result; this feature pre-builds the command.
