# Feature Specification: Fidelity runner fixes (MG-3720)

**Feature Branch**: `feat/mg-3728-import-fidelity`
**Created**: 2026-12-19
**Status**: Draft
**Input**: Defects found by the MG-3713 T015 run (record 9404e366f4), research's T015 ruling (fidelity-t015-ruling.md) and
research proposals P4 and P6.

## Context

The MG-3713 fidelity runner (`mg_evidence fidelity-run`, `fidelity-report`) took each member MIDI file through the product
(chart-import, then midi-export) and compared the result. Its T015 run produced no usable measurement:

- Set A: 188 rows refused "LANE needs a lane": the import stage passed no dialect, so chart-import used funk while the
  export used the member's industrial dialect.
- Set B: 196 rows never ran: set B members carry no dialect and midi-export needs one.
- 200 rows ended with exit -1: the runner's process helper refuses any argument that holds `%` (present in folder names)
  before the child starts.
- The contract names `fidelity-report --members members.json`; the tool reads only `members.tsv`.

The frozen fidelity definition (ef73b4f7), CHART scoring and the importer itself (MG-3728, MG-3729) are unchanged.

## Clarifications

### Session 2026-12-19

- Q: Where does a row's reason (timeout, input_sha_mismatch) appear? → A: rows.tsv keeps its columns: the category count
  is 1 and the examples column holds `STAGE:timeout` or `input_sha_mismatch`; no new column (the report reads rows as before).
- Q: Does `--set-b-dialect` also fill set A members without a dialect? → A: No. Set A members carry their dialect; an
  empty set A dialect is a runner fault (exit 5) before anything is written.
- Q: What does the probe run? → A: per distinct dialect, the import stage on a planted two-note MIDI the runner writes in
  `OUT/work/probe-D/` (removed after the probe), then the export stage on the chart it wrote; with no `--import-command`, only the export stage is
  probed on a planted chart (rows then record `no_midi_to_mgchart_importer` as before). Exit codes other than 0 and 2 from
  a probe are not faults (the planted song may legitimately be refused); 2, cannot start and timeout are.
- Q: Does `--jobs` still run rows in parallel with the new launch? → A: Yes; launches are not serialised and each row has
  its own work folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Both stages use the member's dialect (Priority: P1)

A researcher runs set A; every member is imported and exported with the same dialect, so no row is refused because the
two stages disagree.

**Independent Test**: a planted member list with one funk and one industrial member; the stub product records the
arguments it received; both stages of each row received the member's dialect.

**Acceptance Scenarios**:

1. **Given** an industrial member, **When** the runner imports it, **Then** the import call holds `--dialect industrial`
   and the export call holds `--dialect industrial`.
2. **Given** a planted song, **When** the real `midigenesis chart-import --dialect D` then `midi-export --dialect D` run
   for D = funk and D = industrial, **Then** both exit 0 and nothing is refused for format (research P4).

### User Story 2 - Set B runs with a given dialect (Priority: P1)

Set B members have no dialect. The researcher names one with `--set-b-dialect`; it is used for every dialect-less member
and recorded in run.json. Without it, the run is refused before anything is written.

**Independent Test**: a planted set B member list without dialects; a run with `--set-b-dialect funk` executes every row
with funk and records `set_b_dialect: funk`; a run without the option exits 5 before run.json or any row exists.

**Acceptance Scenarios**:

1. **Given** dialect-less set B members and `--set-b-dialect funk`, **When** the run executes, **Then** every row runs
   with funk and run.json records it.
2. **Given** dialect-less members and no `--set-b-dialect`, **When** the run starts, **Then** it exits 5 with
   `evidence.validation.runner_fault` naming `--set-b-dialect`, and the output folder holds no run.json and no row.

### User Story 3 - Any path reaches the product unchanged (Priority: P1)

Member paths and output folders may hold `%`, spaces or an apostrophe; the product receives them byte for byte.

**Independent Test**: a planted member under a folder named with `%`, a space and an apostrophe (`a%20b c'd`); the stub
product records its arguments; the recorded path equals the member path.

**Acceptance Scenarios**:

1. **Given** a member path holding `%`, **When** the runner calls the product, **Then** the child starts and receives the
   path unchanged (no exit -1).
2. **Given** a path with an apostrophe and a space, **Then** the same holds.

### User Story 4 - Faults stop the run before any row; hangs become timeouts (Priority: P2)

A product that cannot start, or that refuses its own command line, makes every row meaningless. The runner probes each
stage once per dialect on a tiny planted song before row 1 and stops with a runner fault instead of writing rows (P6).
A stage that hangs during a row is stopped at the per-stage timeout and recorded as a category-2 loss with reason
`timeout`.

**Independent Test**: stub product modes: "usage" (exit 2 on every call) gives exit 5 and no rows; "hang" on one member
with `--stage-timeout 2` gives a category-2 row with reason timeout and the other rows normal.

**Acceptance Scenarios**:

1. **Given** a product that exits 2 for its import command, **When** the run starts, **Then** the probe fails, the run
   exits 5 with `evidence.validation.runner_fault` naming the stage, and no row is written.
2. **Given** a product path that does not exist, **Then** the same holds (cannot start).
3. **Given** one member whose import hangs and `--stage-timeout 2`, **When** the run reaches it, **Then** that row is
   category 2 with reason `timeout`, within about 2 seconds plus start-up, and the run continues.

### User Story 5 - Input integrity and the contract's members file (Priority: P2)

The run uses the same member list and the same files (ruling condition a). A member whose bytes no longer hash to the
list's sha256 is recorded as a category-1 loss `input_sha_mismatch`, never silently measured. `fidelity-report` and
`fidelity-run` accept `--members members.json`, the name the contract uses, as well as `members.tsv`.

**Independent Test**: a planted list where one member file was changed after listing gives that row category 1
`input_sha_mismatch`; `fidelity-report --members <dir>/members.json` gives the same report as with members.tsv.

**Acceptance Scenarios**:

1. **Given** a member whose bytes changed, **Then** its row is category 1 with reason `input_sha_mismatch` and no stage
   ran for it.
2. **Given** `--members members.json` whose recorded members sha256 matches members.tsv beside it, **Then** the report is
   byte-identical to the one made from members.tsv.
3. **Given** members.json whose recorded sha256 does not match members.tsv, **Then** the command refuses (exit 5,
   runner fault) and writes nothing.

### Edge Cases

- A member with its own dialect in set B keeps it; `--set-b-dialect` only fills empty dialects.
- `--set-b-dialect` other than funk or industrial: usage error (exit 2).
- `--stage-timeout` must be a whole number from 1 to 86400; otherwise usage error (exit 2).
- The probe song is written in the run's work folder, never beside members, and is not a member and not a row.
- A stage that cannot start during a row (after a good probe) stops the run as a runner fault: run.json (already
  written) stays as the record of the attempt, rows.tsv is not written, and the work folder is removed.
- Windows file names cannot hold a double quote, so the planted quote test uses an apostrophe there (ruling condition c).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The import stage MUST be called as `EXE <import-command> IN.mid --dialect D --out OUT.mgchart`, D being the
  row's dialect; the export stage MUST receive the same D.
- **FR-002**: `fidelity-run` MUST accept `--set-b-dialect funk|industrial`; a set B member with an empty dialect MUST take it,
  and run.json MUST record it (`set_b_dialect`, empty when not given).
- **FR-003**: When any set A member has an empty dialect, or a set B member has one and `--set-b-dialect` is absent, the run MUST exit 5 with
  `evidence.validation.runner_fault` naming the option, before run.json or any row is written.
- **FR-004**: Before row 1 the runner MUST run each stage once for every distinct dialect in the run on a planted song it
  writes in its work folder; a probe that cannot start, times out or exits 2 MUST stop the run with exit 5 and
  `evidence.validation.runner_fault` naming the stage and dialect, before any row is written.
- **FR-005**: Every product call MUST pass its arguments to the child unchanged, including `%`, spaces, apostrophes and
  double quotes, with no shell in between.
- **FR-006**: `fidelity-run` MUST accept `--stage-timeout SECONDS` (whole number 1..86400, default 600), recorded in
  run.json; a stage still running at the limit MUST be stopped and its row recorded as category 2 with the example
  `STAGE:timeout`.
- **FR-007**: A stage that cannot start during a row MUST stop the run with exit 5 (runner fault), never become a row
  result.
- **FR-008**: Before running a member the runner MUST hash its bytes; when they differ from the member list's sha256 the
  row MUST be category 1 with the example `input_sha_mismatch` and no stage runs for it. No member is dropped, renamed or
  copied to a working copy.
- **FR-009**: `fidelity-run` and `fidelity-report` MUST accept `--members` naming either members.tsv or members.json;
  for members.json the tool reads members.tsv in the same folder and MUST refuse (exit 5, runner fault) when its sha256
  differs from the one members.json records.
- **FR-010**: The frozen fidelity definition, its categories and the comparison rules MUST stay unchanged; only the
  runner's calls, checks and records change.
- **FR-011**: Tests MUST use synthetic planted MIDI only; no dataset file, real song, title or artist name is read or
  committed.

### Key Entities

- **Member list**: members.tsv (id, set, path, sha256, dialect) and members.json (records the members.tsv sha256).
- **Run record**: run.json gains `set_b_dialect` and `stage_timeout_s`.
- **Row**: category and reason; new reasons `timeout` (category 2) and `input_sha_mismatch` (category 1).
- **Probe**: one planted song per run, one call per stage and dialect, never a row.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted funk and industrial member list, 0 rows are refused for a dialect mismatch (both stages
  receive the member's dialect in 100% of calls).
- **SC-002**: The P4 contract check (chart-import then midi-export per dialect on a planted song) has 0 refusals.
- **SC-003**: A path holding `%`, a space and an apostrophe reaches the child byte for byte; 0 rows end with exit -1.
- **SC-004**: A dialect-less set B list runs every row with `--set-b-dialect`, and without it no file is written.
- **SC-005**: A usage-refusing or missing product stops the run before row 1 in 100% of planted cases; a planted hang
  becomes one category-2 `timeout` row.
- **SC-006**: `fidelity-report --members members.json` gives a byte-identical report to members.tsv.
- **SC-007** (later, outside committed tests): the lead re-runs both sets on the gated binary with the same member list
  sha, kept beside the first record; research's P4 check there finds 0 "LANE needs a lane".

## Assumptions

- The runner already ships mg_evidence_poll's exec launch, which passes arguments as JSON and supports a timeout; it is
  found beside mg_evidence.
- Exit 5 and `evidence.validation.runner_fault` are mg_evidence's existing runner-fault exit and code.
- Category 1 is input loss and category 2 is refusal or failure, as in the frozen definition.
- The re-run of record (AC-5) is the lead's and research's step after the gate, not this feature's test.
