# Feature Specification: DAW sandbox and writer receipt

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1156-mg-1156-daw-sandbox-and-writer-receipt`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1156 (engineering allocation draft alloc-eng.md, research table B11; priority P1; batch S5). Scope as
drafted: an isolated automated REAPER run with a writer receipt that distinguishes the writer (MidiGenesis) from the
host (REAPER); no host claim before it. Not covered by MG-1088..1091 or MG-1142 (which only gives not_run). Acceptance as
drafted: `daw.sandbox_receipt`: the receipt names the host build, the script hash and the output hashes; without the
sandbox the check prints NOT RUN and CTest shows it skipped (MG-1142 semantics). Predecessors: MG-1088 (DAW report
schema 2 and exact comparator), MG-1142 (NOT RUN, exit 77, CTest skip). Existing pieces: `tools/daw/reaper_import_check.lua`
run by `cmake/owner/reaper_import.cmake` (imports each MIDI file into an empty project, writes one JSON report per
file, never saves a project, never contacts the network, quits REAPER itself). Research input (research/paper, input
files, not ledger edges): RP-218 handoff `specs/rp-218-reaper-comparisons/handoff.md` and protocol
`docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`: the receipt carries host build, script sha256,
input sha256, output sha256 list and time (EST); a receipt missing any field makes a comparison row
`not_run (receipt incomplete)`; when MidiGenesis writes the file itself with no host readback the row is
`export_not_host`, never a host result; a fixture step that produces fixtures F01-F12 (or says which it cannot) is
asked for; the lead runs the scripted host steps as Windows operator. Owner rules: no manual DAW steps (DAW work is
automated with REAPER scripts); the REAPER install, any licence purchase and the script-language wording need the owner
(allocation table E) and gate Windows execution of MG-1156..1159; no "tested in Live" claims.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How does the tool know a sandbox is configured? → A: Only from an explicit operator setting naming the REAPER
  executable (the existing owner runner's setting); the tool never searches the disk for REAPER and never installs it.
  No setting, or a setting naming a missing file, means NOT RUN.
- Q: Where is each receipt written and can it be replaced? → A: As `receipt.json` in a new run folder per run under the
  operator's output folder (folder name: EST date-time plus the first 8 characters of the first input's sha256); a
  receipt is never overwritten; a rerun makes a new folder.
- Q: What identifies the host build? → A: The version string REAPER reports to the script at run time plus the sha256 of
  the executable file; both are required receipt fields.
- Q: When is an output marked `host` rather than `writer`? → A: Only when the import script itself wrote the output after
  loading the input in REAPER and the output records the input's sha256; every file produced by MidiGenesis tools,
  before or after the host step, is `writer`.
- Q: Does CTest ever start REAPER? → A: No. `daw.sandbox_receipt` validates the latest receipt in an operator evidence
  folder when one is named (otherwise NOT RUN, exit 77); a separate always-running test `daw.sandbox_receipt_planted`
  checks the planted good and bad receipts with no host.

### Session 2026-12-20

- Q: How exactly must a host report agree with the input file? → A: Exactly: every note and control event at the file's own
  tick. One note that starts or ends one tick away fails; there is no tolerance.
- Q: Which origins may an output have? → A: Two, `host` and `writer`; any other word is refused by name.
- Q: What proves that the settings were left alone? → A: The sha256 of every copied template file before and after the run,
  and the names, sizes and times of the files in the user's own REAPER folder before and after it (no file there is opened).
- Q: What proves which REAPER ran? → A: The run folder's name and whether REAPER used that run's settings folder, both
  written by the script inside REAPER into each report and copied to the receipt.
- Q: What happens to receipts written before these fields existed? → A: They are reported as incomplete. The receipt format
  becomes version 2; the old version is not accepted as a proof.

## User Scenarios & Testing *(mandatory)*

The users are the lead (Windows operator), who runs the scripted host step, and research (RP-218), who compares only
from receipt files and must be able to tell a host readback from a file MidiGenesis wrote itself.

### User Story 1 - A receipt for every automated host run (Priority: P1)

The operator runs one command; REAPER runs the import script in an isolated scratch area and a receipt is written
naming the host build, the script's sha256, every input's sha256, every output's sha256 and the time in EST.

**Why this priority**: without a receipt no host claim can be made; RP-218 reads receipts only.

**Independent Test**: on a machine with the sandbox configured, run the command on one fixture; the receipt has all
fields and every hash matches the files on disk.

**Acceptance Scenarios**:

1. **Given** a configured sandbox and one input file, **When** the operator runs the sandbox command, **Then** a receipt
   is written with host build, script sha256, input sha256, output sha256 list and time EST, and each hash matches.
2. **Given** a receipt with one field removed (planted), **When** the receipt check runs, **Then** it reports
   `receipt incomplete` naming the field.
3. **Given** the run, **Then** no file outside the sandbox folder is written or changed and no network connection is
   made.

---

### User Story 2 - Writer and host are never confused (Priority: P1)

Every receipt states who produced each output: `host` when REAPER wrote it after reading the input back, `writer` when
MidiGenesis wrote it. A writer-only output can never be counted as a host result.

**Why this priority**: RP-218's `export_not_host` rule; a host claim from a file the host never touched would be false.

**Independent Test**: a planted receipt that lists a writer output under the host role fails the check.

**Acceptance Scenarios**:

1. **Given** a host readback output, **Then** the receipt marks it `host`.
2. **Given** a fallback where MidiGenesis wrote the output, **Then** the receipt marks it `writer` and any comparison of
   it is labelled `export_not_host`.
3. **Given** a planted receipt whose host output hash equals the writer input hash with no host step recorded, **Then**
   the check fails.

---

### User Story 3 - NOT RUN when there is no sandbox (Priority: P1)

On machines without REAPER (CI, Linux, macOS, agents), `daw.sandbox_receipt` prints NOT RUN and CTest shows it skipped,
never passed.

**Why this priority**: MG-1142 semantics; a missing host must never look like a pass.

**Independent Test**: run the check with no sandbox configured; CTest reports skipped.

**Acceptance Scenarios**:

1. **Given** no configured sandbox, **When** the check runs, **Then** it prints NOT RUN, exits 77 and CTest shows it
   skipped.
2. **Given** a configured sandbox and a valid receipt, **Then** the check passes; with an invalid receipt it fails.

---

### User Story 4 - Fixtures F01-F12 for host comparisons (Priority: P2)

A fixture step writes the 12 RP-218 synthetic fixtures (or lists which it cannot write and why), with their sha256
values, so research can compare without writing its own MIDI.

**Why this priority**: RP-218's C1-C8 comparisons need these inputs.

**Independent Test**: the fixture step writes the files; each is read back by the independent SMF reader and has the
defined event class.

**Acceptance Scenarios**:

1. **Given** the fixture step, **Then** F01-F12 are written with sha256 values, or each missing one is listed with a
   reason.
2. **Given** each written fixture, **Then** the independent SMF reader confirms its defining property (for example F08
   contains a zero-length note; F11 uses running status).

### Edge Cases

- REAPER does not quit: the runner's timeout stops it; the receipt records `timeout` and the row is not_run.
- REAPER build changes between runs: each receipt records its build; receipts from different builds are never pooled.
- An input path with non-ASCII characters: hashes and paths in the receipt are recorded exactly.
- The owner has not yet approved the install or licence: every Windows execution stays NOT RUN; nothing is installed
  or bought by this feature.
- Another REAPER is open during the run (for example the owner's): it may write its own profile, and the check then fails.
  The run is repeated when no other REAPER is open; the finding says so.
- A user's own REAPER configuration: the sandbox uses its own scratch settings folder and never reads or writes the
  user's settings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide one command that runs the REAPER import script in an isolated sandbox folder
  without any manual step.
- **FR-002**: Each run MUST write a receipt with: host build, script sha256, input sha256 for each input, output sha256
  list, the role of each output (`host` or `writer`), time in EST, and exit status (`ok`, `timeout`, `error`).
- **FR-003**: A receipt missing any field MUST be reported as `receipt incomplete` naming the field.
- **FR-004**: A writer-produced output MUST never be counted as a host result; comparisons of it are labelled
  `export_not_host`.
- **FR-005**: `daw.sandbox_receipt` MUST print NOT RUN and exit 77 (CTest skipped) when no sandbox is configured, pass on
  a valid receipt and fail on an invalid one.
- **FR-006**: The run MUST write nothing outside the sandbox folder, make no network connection, save no project and
  leave the user's REAPER settings untouched.
- **FR-007**: A fixture step MUST write RP-218 fixtures F01-F12 with sha256 values or list each it cannot write with a
  reason.
- **FR-008**: The check MUST have planted cases: complete receipt (pass), missing field, writer output under the host
  role, hash mismatch, and no sandbox (skipped).
- **FR-009**: No host claim (in docs, reports or help text) MUST be made for any output without a valid receipt.
- **FR-010**: Installing REAPER, buying a licence and wording the script-language choice MUST stay owner decisions; this
  feature installs and buys nothing.

- **FR-011**: A sandbox MUST count as configured only through the explicit operator setting naming the REAPER
  executable; the tool MUST NOT search for or install REAPER; a missing setting or file MUST give NOT RUN.
- **FR-012**: Each run MUST write `receipt.json` in a new run folder (EST date-time plus the first 8 characters of the
  first input's sha256) and MUST NOT overwrite an existing receipt.
- **FR-013**: The host build MUST be recorded as REAPER's reported version string plus the executable's sha256.
- **FR-014**: An output MUST be marked `host` only when the import script wrote it after loading the input in REAPER and
  it records the input's sha256; all other outputs MUST be `writer`.
- **FR-015**: CTest MUST NOT start REAPER: `daw.sandbox_receipt` validates the latest receipt in a named operator
  evidence folder (NOT RUN otherwise) and `daw.sandbox_receipt_planted` always checks the planted receipts.

- **FR-016**: The check MUST fail when a note or control event of a host report is not at the file's own tick, with no
  tolerance (a note ending one tick late fails), or when a host report lists no single notes.
- **FR-017**: The check MUST fail for an origin other than `host` or `writer`, and for any receipt path that is absolute or
  leaves the run folder.
- **FR-018**: The receipt MUST state the sha256 of each copied settings-template file before and after the run; the check
  MUST fail when one changed, went away or was added.
- **FR-019**: The receipt MUST state whether a file of the user's own REAPER folder changed during the run (name, size and
  time only; no file there is opened); the check MUST fail when one did or when it was not looked at.
- **FR-020**: Each host report and the receipt MUST name the run and whether REAPER used that run's own settings; the check
  MUST fail for a report of another run or other settings.
- **FR-021**: The receipt MUST state for each input song whether it was `loaded`, reached `load_timeout` or has
  `no_report`; the check prints one line for each song and MUST fail for every state other than `loaded`.
- **FR-022**: The runner MUST be tested without REAPER through a stand-in program and a planted user folder.

### Key Entities

- **Receipt**: host build, script sha256, inputs (path, sha256), outputs (path, sha256, role), settings template before and
  after, user profile, instance, status of each song, time EST, status.
- **Sandbox**: an isolated folder holding scratch settings, inputs, outputs and the receipt for one run.
- **Fixture set F01-F12**: name, defining property, sha256, or "not written" with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of receipt fields present and every hash matching on the planted complete receipt.
- **SC-002**: 100% of planted bad receipts are rejected with the right reason.
- **SC-003**: On machines without a sandbox the check is reported skipped in 100% of runs, never passed.
- **SC-004**: 0 files changed outside the sandbox folder per run (listing before and after).
- **SC-005**: 12 of 12 fixtures written or each missing one listed with a reason.
- **SC-006**: 100% of the planted changes of FR-016 to FR-021 are rejected, each with its own message.

## Assumptions

- The existing import script and runner are reused; this feature adds isolation, the receipt and the fixture step.
- The owner's REAPER install and licence decision comes before any Windows run; until then rows stay NOT RUN.
- Research's RP-218 comparisons (C1-C8) and MG-1157/1158 receipts build on this receipt format.
- Time in EST follows the project rule for times shown to the owner.
