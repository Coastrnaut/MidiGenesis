# Feature Specification: mg_ledger library, validate and the byte-for-byte differential harness (MG-837, R6-261)

**Feature Branch**: `feat/mg-837-mg-ledger-validate`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-837 (R6-261) mg_ledger library, validate and the byte-for-byte differential harness. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: the ledger can be read, validated and written by C++ without changing a byte. Acceptance scenarios: load-then-save of the real ledger and of the three historical ledger fixtures is byte-identical; `mg_ledger validate` and `ledger.py validate` give the same exit code and messages on the real ledger and on every planted invalid fixture of the existing ledger tests; tests named here pass. Failure that must be detectable: a round trip changes a byte, or a planted invalid ledger passes one validator and fails the other."

## Background

The execution ledger (`.autonomy/ledger.json`) is the contract every gate, feature agent and generated report reads.
Today it is read, checked and written only by the Python tool `python -I scripts/ledger.py`. The owner's scripts
consolidation plan (docs/lab/process/scripts-consolidation-plan.md, 2026-12-04) moves the repository tooling to
portable C++20 programs built by CMake and run through CTest, with Python kept for experiments. The ledger is the
riskiest part of that move, so the plan asks for the port to start with a program `mg_ledger` that reads and writes
the ledger without changing a byte, a `validate` command that agrees with `ledger.py validate` exactly, and a
differential harness that later ledger commands (record, set, lint, evidence, owner review, ...) reuse to prove the
same equivalence. `ledger.py` stays the live tool until the cutover feature R6-264; nothing switches callers here.

## Clarifications

### Session 2026-12-04

- Q: Why byte-identical? → A: Every gate, agent and generated report reads the ledger; any formatting change would create diffs and merge conflicts across all slots (FR-002, FR-003, SC-001).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-011).
- Q: Which line ending does `mg_ledger` write when it saves a ledger? → A: The input file's convention (LF stays LF, CRLF stays CRLF); `ledger.py` writes the platform newline, so the history holds both forms (FR-003; reversible lead decision).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ledger survives a C++ round trip unchanged (Priority: P1)

An engineer or agent loads the ledger with `mg_ledger` and writes it back without editing it. The written file is
byte-identical to the input: same key order, indentation, separators, escaping of non-ASCII and control characters,
number spelling, line endings and trailing newline. The same holds for the ledger as it was at the three historical
round baselines (the Round 4, Round 5 and Round 6 extend baselines recorded in the ledger's `round4`, `round5` and
`round6` blocks), and a small writer corpus covers the value shapes the real ledger does not contain.

**Why this priority**: without an exact round trip no later `mg_ledger` command can write the ledger, and any
difference would show up as whole-file diffs in every slot.

**Independent Test**: `governance.r6_ledger_cpp_roundtrip`.

**Acceptance Scenarios**:

1. **Given** the real ledger at the checked-out revision, **When** `mg_ledger roundtrip` loads it and writes it to a
   scratch file, **Then** the scratch file's SHA-256 equals the input's.
2. **Given** each of the three historical ledgers (read from git at the `round4`, `round5` and `round6`
   `baseline_revision` of the real ledger; these were written with CRLF line endings), **When** each is round-tripped,
   **Then** each output is byte-identical to its input.
3. **Given** the writer corpus fixture (non-canonical spacing, non-ASCII text, astral characters, control characters,
   quotes and backslashes, integers, negative zero, floats in fixed and exponent form, empty arrays and objects,
   nested values, duplicate keys) and its expected output written once by Python's `json.dumps(value, indent=2)`
   plus a newline, **When** `mg_ledger roundtrip` writes it, **Then** the output is byte-identical to the expected
   file.

### User Story 2 - `mg_ledger validate` agrees with `ledger.py validate` (Priority: P1)

An engineer or agent runs `mg_ledger validate` instead of `python -I scripts/ledger.py validate`. On the real ledger
and on every planted invalid ledger of the existing ledger tests (tests/scripts/test_ledger.py,
tests/scripts/test_round2_audit.py and the stale-evidence and wording-note rules of
tests/scripts/test_ledger_wording.py), both tools return the same exit code and print the same lines in the same
order, and neither changes the ledger file.

**Why this priority**: `validate` is run after every ledger update and in the gate; a validator that disagrees with
the live one cannot replace it.

**Independent Test**: `governance.r6_ledger_cpp_validate_diff`.

**Acceptance Scenarios**:

1. **Given** a scratch copy of the real ledger, **When** both validators run on their own copy, **Then** both exit
   0, both print exactly `ledger valid`, and both copies are byte-identical to the original afterwards; the same
   holds for a copy where a passed feature with a not-passed predecessor carries a `divergence` note.
2. **Given** each planted invalid ledger (one planted defect per case: blocked without blocker, skipped dependency,
   fake pass without checks, mock-only pass, failed check, missing evidence log, tampered log hash, unknown source
   revision, real-validation pass with mock evidence, missing feature id, predecessors differing from the plan,
   invalid state, invalid real-validation state, invalid current feature, check not in any manifest, manifest
   revision mismatch, dirty manifest, missing and unreadable manifest, missing plan.md, unchecked task, unchecked
   checklist item, open clarification marker, unknown, later and differing predecessors, blocked real validation
   without a note, stale spec without, with a mismatched and with a matching wording note, a declared Round 6
   amendment record missing, and non-string values in message fields), **When** both validators run on separate
   copies, **Then** both exit 1, their stdout is equal line for line, the expected message of the case appears in
   it, and neither copy was changed.
3. **Given** a planted ledger that makes `ledger.py validate` stop with an internal error (a feature without `state`,
   a `real_validation` that is not an object), **When** both run, **Then** both exit 1 and both print nothing on
   stdout (the C++ tool explains the reason on stderr).

### User Story 3 - A harness that proves equivalence for later commands (Priority: P2)

The engineer porting the next `ledger.py` command reuses one differential harness: it copies the ledger and the
fixture cases to a scratch folder, runs a given command with `ledger.py` and with `mg_ledger` on separate copies, and
compares the written ledger files byte for byte and stdout line for line. A difference is reported with the case
name and the first differing line, and makes the test fail.

**Why this priority**: the later mg_ledger features (R6-262 onward) depend on it, but it is only useful once
validate works.

**Independent Test**: `governance.r6_ledger_cpp_negative`.

**Acceptance Scenarios**:

1. **Given** a case whose copy for `mg_ledger` was deliberately planted differently from the copy for `ledger.py`,
   **When** the harness runs, **Then** it exits non-zero and names the case and the first differing stdout line.
2. **Given** a round trip input that is not in the writer's form (compact JSON), **When** the round trip check runs on
   it, **Then** it reports that the bytes differ and exits non-zero.
3. **Given** `mg_ledger` with an unknown command, no command, or a ledger that is not valid JSON, **When** it runs,
   **Then** it exits 2 for usage errors and 1 for an unreadable ledger, with a message on stderr and the ledger file
   unchanged.

### Edge Cases

- Ledger files written with CRLF line endings (the Python writer on Windows) and with LF (the current ledger): the
  round trip keeps the input's line ending convention.
- Values `ledger.py` formats with Python's `str()`/`repr()` in messages (lists of predecessors, `None`, `True`,
  floats, strings containing quotes) print the same way.
- Python's equality rules where validate compares values (`0 == 0.0 == False`).
- A git revision that does not exist, is not an ancestor of HEAD, or a spec path that is absolute.
- Python internal errors on malformed ledgers: same exit code 1 and the same (empty) stdout.
- The real ledger at a later revision: the harness compares the two tools on whatever ledger the checkout holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free, portable C++20 program `mg_ledger`, built by the normal presets and never installed, MUST
  offer the commands `validate` (same meaning as `ledger.py validate`) and `roundtrip IN OUT` (load IN, write it
  unchanged to OUT) and a `--root DIR` option naming the repository root (default: found from the working directory).
- **FR-002**: Loading then saving a ledger MUST reproduce the bytes `ledger.py`'s writer produces for that data:
  2-space indentation, `", "`/`": "` separators as Python's `json.dumps(d, indent=2)`, ASCII-only output with
  `\uXXXX` escapes (surrogate pairs above U+FFFF), Python's float spelling, key order as read, and a trailing newline.
- **FR-003**: The line ending convention of the input (LF or CRLF) MUST be kept on write, so the current LF ledger and
  the historical CRLF ledgers both round-trip byte-identically.
- **FR-004**: `mg_ledger validate` MUST apply every rule of `ledger.py validate` (plan ids, declared totals and
  Round 4/6 amendments, states, blockers, real-validation sub-gates, predecessor and dependency rules, fake-pass and
  evidence-hash rules, source revision existence and ancestry, round-2 manifest, spec completeness, unchecked items,
  open clarification markers, stale evidence and wording notes) and print the same `ERROR <message>` lines in the same
  order followed by `ledger valid` or `<n> violation(s)`, with exit code 0 when valid and 1 otherwise.
- **FR-005**: `mg_ledger validate` MUST honour the same environment overrides as `ledger.py`: `MG_LEDGER_PATH`,
  `MG_PLAN_PATH` and `MG_ID_MAP_PATH`.
- **FR-006**: Where `ledger.py validate` stops with an internal error, `mg_ledger validate` MUST exit 1 with nothing on
  stdout and a reason on stderr.
- **FR-007**: `mg_ledger validate` MUST NOT write the ledger.
- **FR-008**: A differential harness, run by CMake in script mode, MUST copy the ledger and each fixture case to a
  scratch folder, run one command with `python -I scripts/ledger.py` and with `mg_ledger` on separate copies, and
  compare exit codes, stdout line for line (CRLF and LF line ends count as equal) and the ledger files byte for byte; it MUST report the case and the first
  difference and fail on any difference, and MUST check that each planted case produced its expected message.
- **FR-009**: The planted invalid ledgers MUST be described as fixture files (one per case) applied to a copy of the
  real ledger at test time, covering every planted defect of the existing ledger tests listed in User Story 2.
- **FR-010**: The new code and its CMake MUST use standard C++20, CMake and CTest only: no `windows.h`, COM, .NET or
  Win32 calls, and no `cmd` or `powershell` invocations; running programs, timeouts, logs and hashes in the tests go
  through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest properties.
- **FR-011**: The feature MUST be offline (zero outbound connections, no download, 0 USD), keep `mg_core` Qt-free,
  change no product source under src/, and leave `ledger.py` and its callers unchanged (the cutover is R6-264).
- **FR-012**: The three named tests `governance.r6_ledger_cpp_roundtrip`, `governance.r6_ledger_cpp_validate_diff`
  and `governance.r6_ledger_cpp_negative` MUST be registered with CTest and pass in the Release preset; the
  evidence of the comparison is written to `.autonomy/evidence/MG-837/ledger-diff.md` and holds only case names,
  exit codes, stdout line counts, the first differing line and SHA-256 hashes (no credentials, no ledger content).

### Key Entities

- **Ledger**: the JSON execution ledger; an ordered object with round blocks and a list of feature records.
- **Historical ledger fixture**: the ledger at the `baseline_revision` of the `round4`, `round5` and `round6` blocks.
- **Planted case**: a fixture file that applies one defect to a scratch copy of the real ledger (and may create a
  private manifest, spec copy or log), with the message the validators must print.
- **Differential run**: one case run through both tools on separate copies, with exit codes, stdout and the files
  compared.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 real and historical ledgers and the writer corpus round-trip with 0 differing bytes.
- **SC-002**: On the real ledger and every planted case (at least 30), the two validators agree on the exit code and
  on 100% of stdout lines, and 0 ledger copies change.
- **SC-003**: The harness detects 100% of the planted divergences in the negative test.
- **SC-004**: `mg_ledger validate` on the real ledger finishes within the CTest timeout of the diff test (600 s for
  all cases together).
- **SC-005**: 0 outbound connections, 0 Windows-only headers or calls and 0 `cmd`/`powershell` invocations in the
  new code and CMake (checked by a text scan in the negative test).

## Assumptions

- `ledger.py` remains the reference implementation; where its behaviour depends on the platform (CRLF writing on
  Windows, the ANSI code page for git output and stdout), the C++ tool follows the same platform rule.
- The historical fixtures are read from git history (CI clones with full history, fetch-depth 0); without that
  history the round-trip test fails with a message naming the missing revision.
- Python 3 is available to CTest (`Python3_EXECUTABLE`) for the differential tests, as for the existing governance
  tests; without it the tests are not registered.
- MG-836 (mg_repo_check) is built in parallel; this feature keeps its own small JSON and file helpers under its tool
  folder and notes them for later consolidation.
