# Feature Specification: mg_ledger record, set, extend, wording and lint (MG-838, R6-262)

**Feature Branch**: `feat/mg-838-ledger-cpp-part2`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-838 (R6-262) mg_ledger record, set, extend, wording and lint. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: the C++ ledger writes exactly what the Python ledger writes. Acceptance scenarios: for record, set, extend, wording and lint the written ledger copies are byte-identical and the messages equal between ledger.py and mg_ledger on the real ledger, on a recorded gate manifest and on every planted case; tests named here pass. Failure that must be detectable: Any written byte or message differs. Any of these means not done."

## Background

The execution ledger (`.autonomy/ledger.json`) is read and written by `python -I scripts/ledger.py`. The owner's
scripts consolidation plan (docs/lab/process/scripts-consolidation-plan.md) moves the repository tooling to portable
C++20 programs built by CMake and run through CTest. MG-837 (R6-261) delivered `mg_ledger` with a byte-identical
load/save, `mg_ledger validate` and a differential harness. This feature ports the commands that **write** the
ledger or judge a change to it: `record` (attach a gate manifest), `set` (change a feature's state, including the
refusals of the validator such as unticked checklists and the no-reopen rule), `extend` (append a round's planned
records, check or write its provenance manifest), `wording` (accept a wording-only spec edit) and `lint` (the R6-250
transition rules and the spec-freeze findings). `ledger.py` stays the live tool until the cutover feature R6-264;
no caller switches here.

## Clarifications

### Session 2026-12-04

- Q: Is the manifest schema changed? → A: No: record reads the manifest the gate writes today, and the CMake gate keeps that schema (FR-001).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recording a gate manifest and extending a round write the same ledger (Priority: P1)

The lead records a finished gate run for a feature (`record ID MANIFEST [--tests REGEX] [--replace]`) or appends a
round's planned records (`extend --round N ...`) with `mg_ledger` instead of `ledger.py`. The ledger file written is
byte-identical to the one `ledger.py` writes from the same input, and the printed lines and exit code are the same.

**Why this priority**: recording is the step that turns a gate into evidence; extend creates records. Both write
large parts of the ledger.

**Independent Test**: `governance.r6_ledger_cpp_record_diff`.

**Acceptance Scenarios**:

1. **Given** a scratch copy of the real ledger and a recorded gate manifest (the committed gate run of the passed feature
   MG-836, its first `evidence` entry), **When**
   both tools record that manifest for a pending feature, **Then** both exit 0, print `recorded N checks for ID`, and
   the two written copies are byte-identical.
2. **Given** the same manifest recorded again for the feature that already holds it (same run id), with and without
   `--replace` and `--tests`, **When** both tools run, **Then** the replaced checks, the unduplicated evidence entry,
   the attempt count and the written bytes are equal.
3. **Given** a pending feature whose spec folder holds a `started.json` and whose record has no start time, **When**
   a manifest is recorded, **Then** both tools copy the bound start time into the record identically.
4. **Given** a manifest file with a UTF-8 byte order mark, **When** it is recorded, **Then** both tools accept it and
   write the same bytes.
5. **Given** an unknown feature id, a manifest that does not exist, is not JSON or lacks `steps`, or a manifest outside
   the repository, **When** both tools run, **Then** both exit 1, print nothing on stdout and leave the copy unchanged.
6. **Given** the real ledger, **When** `extend --round 4|5|6 --check-manifest` runs, **Then** both print the same
   verdict and exit code; **When** `extend --round 6 --write-manifest --manifest <scratch file>` runs, **Then** both
   written manifests are byte-identical; **When** `extend --round 6` (already declared), `--dry-run` or an
   unsupported round runs, **Then** both refuse with the same lines and exit code (2 for an unsupported round).
7. **Given** a planted copy truncated to the 643 records before Round 6 (no `round6` block, no amendments), **When**
   `extend --round 6` runs with and without `--dry-run`, **Then** both append the same 184 records and the same
   `round6` block (same baseline digest) or print the same dry-run line, and the written copies are byte-identical.
8. **Given** a planted copy as in 7 with a manifest whose one record differs, or an unknown `--baseline-rev`, **When**
   `extend --round 6` runs, **Then** both refuse with the same lines, exit 1 and write nothing.

### User Story 2 - Changing a feature's state and accepting wording write the same ledger (Priority: P1)

The lead changes a feature's state (`set ID STATE [--blocker] [--next] [--divergence] [--note] [--reopen-owner]`) or
accepts a wording-only spec edit (`wording ID --note TEXT`) with `mg_ledger`. The refusals (the validator's errors for
that feature, unticked checklist items, the no-reopen rule, a changed FR/SC id set) and the written bytes equal
`ledger.py`'s.

**Why this priority**: `set` is the most frequent ledger write and enforces the pass rules.

**Independent Test**: `governance.r6_ledger_cpp_set_diff`.

**Acceptance Scenarios**:

1. **Given** a pending feature, **When** both tools set it to `in_progress`, to `blocked` with `--blocker`, `--next`,
   `--divergence` and `--note`, **Then** both print `ID: old -> new`, exit 0 and write byte-identical copies.
2. **Given** a pending feature without checks, **When** both tools set it to `pass`, **Then** both print the same
   `REFUSED` lines (fake pass, no native evidence, no source revision ...), exit 1 and leave the copy unchanged.
3. **Given** a passed feature whose spec folder (a scratch copy named by an absolute spec path) holds an unticked
   checklist item, **When** both tools set it to `pass`, **Then** both refuse with `unchecked item in <file>`.
4. **Given** a passed feature, **When** both tools set it to another state without `--reopen-owner`, **Then** both
   refuse with the no-reopen message; **When** `--reopen-owner REASON` is given, **Then** both record the same owner
   reopen note and state and write byte-identical copies.
5. **Given** an unknown feature or an invalid state, **When** both tools run, **Then** both exit 1 with nothing on
   stdout and the copy unchanged.
6. **Given** a passed feature whose spec is unchanged since its gated revision, **When** both run `wording ID --note
   TEXT`, **Then** both record the same wording note (note, revision, blob hashes, time) and print the same line.
7. **Given** a feature without a gated revision, with an absolute spec path, whose spec.md is missing at the gated
   revision, or whose FR/SC id set changed since it, **When** both run `wording`, **Then** both print the same
   `REFUSED` line and exit 1; an empty `--note` exits 1 with nothing on stdout.

### User Story 3 - The transition lint reports the same findings (Priority: P1)

Before a ledger commit the lead runs `lint [--before FILE | --base REV] [--from N] [--no-frozen]` with `mg_ledger`.
It reports the same REOPEN-NO-REASON, ATTEMPT-NO-GATE, NO-START, FROZEN-DRIFT, AMENDMENT-UNREFERENCED and NO-REVISION
lines in the same order, the same summary line and the same exit code (0 clean, 1 findings, 2 unreadable input).

**Why this priority**: lint is the R6-250 guard for every ledger change; a lint that disagrees cannot replace it.

**Independent Test**: `governance.r6_ledger_cpp_lint_diff`.

**Acceptance Scenarios**:

1. **Given** the real ledger compared with itself (`--before` a copy, and `--base HEAD`), **When** both run, **Then**
   both print `ledger lint: OK (0 finding(s))` and exit 0.
2. **Given** a planted copy where a passed feature became pending without a new note, a feature's attempts rose
   without a new gate run id, and a Round 6 feature left pending without a start time, **When** both run against the
   real ledger as `--before` (with `--no-frozen`, with the frozen part, and with `--from 137`), **Then** both print
   the same findings and exit 1.
3. **Given** a planted copy where a passed Round 6 feature's gated revision is older than its spec folder, or is
   missing, **When** both run with the frozen part, **Then** both print the same FROZEN-DRIFT and NO-REVISION lines.
4. **Given** a `--before` file that does not exist or is not a ledger, **When** both run, **Then** both exit 2.

### Edge Cases

- Timestamps: every written time (`updated_utc`, `started_utc`, notes, wording notes) uses the same clock format
  (`YYYY-MM-DDTHH:MM:SS+00:00`); the comparison runs both tools with the same fixed time.
- Line endings: the written ledger keeps the input's line ending form (MG-837 A1); write cases compare copies in the
  platform's newline form, as `ledger.py` writes them.
- Values in messages formatted with Python's `str()` (None, numbers, lists).
- Python internal errors (KeyError, ValueError, SystemExit messages): same exit code 1 and same (empty) stdout.
- The live ledger is never written by the tests; only scratch copies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_ledger record ID MANIFEST [--tests REGEX] [--replace]` MUST write the same ledger bytes, stdout and
  exit code as `ledger.py record` for the same input, reading the gate manifest schema the gate writes today.
- **FR-002**: `mg_ledger set ID STATE [--blocker T] [--next T] [--divergence T] [--note T] [--reopen-owner R]` MUST
  behave as `ledger.py set`, including the validator-based refusals for that feature (unticked checklist and task
  items among them), the no-reopen rule and its owner override.
- **FR-003**: `mg_ledger extend --round N [--dry-run] [--baseline-rev REV] [--manifest P] [--write-manifest |
  --check-manifest]` MUST behave as `ledger.py extend` for rounds 4, 5 and 6 (refusals, dry run, manifest check and
  write, the appended records and round block), and exit 2 for an unsupported round.
- **FR-004**: `mg_ledger wording ID --note TEXT` MUST behave as `ledger.py wording` (refusals, stored note and blob
  hashes, printed line).
- **FR-005**: `mg_ledger lint [--before FILE | --base REV] [--from N] [--no-frozen]` MUST print the same findings,
  summary and exit code as `ledger.py lint`, including the frozen-spec findings of `premerge_check.py`.
- **FR-006**: Every written ledger MUST be byte-identical to `ledger.py`'s for the same input and the same clock;
  where `ledger.py` stops with an exception or an error message, `mg_ledger` MUST exit 1 (2 for usage errors), print
  nothing further on stdout and leave the ledger unchanged.
- **FR-007**: For the differential tests only, both tools MUST accept a fixed clock (`MG_LEDGER_NOW`) so written
  times are comparable; without it the current UTC time is used.
- **FR-008**: The differential harness MUST let each case choose its own command arguments, compare extra written
  files (a manifest written by `extend --write-manifest`) byte for byte, and allow write commands; the three named
  tests MUST run every case of their folder and fail on any differing byte, line or exit code.
- **FR-009**: The evidence `.autonomy/evidence/MG-838/ledger-diff.md` MUST hold the per-case report of the three
  tests; `.autonomy/evidence/MG-838/parity.md` MUST list each ported command with its test and result.
- **FR-010**: The new code MUST stay portable standard C++20 with CMake and CTest only (no platform-specific
  headers, no command shells in new code or CMake), Qt-free, offline and download-free; the live ledger is never
  written by a test; evidence files hold no credentials or tokens; existing CTest names stay unchanged.

### Key Entities

- **Ledger copy**: a scratch copy of `.autonomy/ledger.json`, possibly with one planted change.
- **Gate manifest**: the JSON the gate writes per run (`run_id`, `source_revision`, `kind`, `steps` with name,
  command, exit code, log, log hash).
- **Case**: one planted input with its command arguments, expected exit code and expected message.
- **Round extend manifest**: the provenance file of a round's appended records (`ledger-append.json`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In `governance.r6_ledger_cpp_record_diff`, `governance.r6_ledger_cpp_set_diff` and
  `governance.r6_ledger_cpp_lint_diff`, 100% of cases show the same exit code, the same stdout lines (compared line for line, CRLF and LF line ends
  equal) and
  byte-identical written files for both tools; any difference fails the test.
- **SC-002**: Every acceptance scenario above maps to at least one case, and every case's expected message appears in
  `ledger.py`'s output (a case that stops planting its defect fails).
- **SC-003**: The live ledger's SHA-256 is unchanged by a full run of the three tests.
- **SC-004**: `ctest -N` lists every earlier test name unchanged plus exactly the three new names.

## Assumptions

- `ledger.py` remains the live tool; `amend-round4`, `amend-round6`, `real`, `current`, `summary`, `init`, `evidence`
  and `owner-review` are out of scope (R6-263 and later).
- Planted cases are applied to the real ledger as it is at test time (MG-837 A3).
- argparse details beyond the documented options (option prefixes, help text) are not reproduced; usage errors exit 2
  in both tools with messages on stderr, which is not compared.
