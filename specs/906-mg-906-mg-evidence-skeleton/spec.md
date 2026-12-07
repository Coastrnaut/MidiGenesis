# Feature Specification: `mg_evidence` tool skeleton

**Feature Branch**: `feat/mg-906-909-evidence-core` (spec directory `906-mg-906-mg-evidence-skeleton`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-906, Round 7 group G1 (mg_evidence core), amendment `round7pre1206` (owner "Yes, amend both",
CLAUDE.md e912ef9cf; owner Q2 in docs/lab/engineering/rounds/round7/round7-plan.md section 1: a separate tool, not
mg_ledger subcommands). New repository tooling executable `mg_evidence` under tools/evidence, built like mg_ledger:
command dispatch, the `--json` envelope, a canonical JSON writer, schema files under docs/cli/schema/, git through a
process helper and CTest wiring. It links mg_core (JSON, sha256, statistics) and the tooling process helper (FR-002), never Qt, and makes no network
connection. Predecessor: MG-752 (passed). Successors in the same group: MG-907 (`equiv`), MG-908 (`registry`,
`selfcheck`, `transcript`), and later G2, G6 and OA-OD add commands to the same executable.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: What does a command print without `--json`? → A: Its result alone in the `pretty` form (help: usage text), with no envelope (FR-004).
- Q: Are line ends on standard output platform text mode (CRLF on Windows)? → A: No; stdout is written in binary, LF only, so bytes are the same on every platform and equal to the Python pipeline's files (FR-007).
- Q: Which version does the help listing report? → A: A fixed tool version string (`mg_evidence/1 (MG-906)`) compiled in, never a build commit, time or path, so the listing is identical on repeat and across rebuilds of the same source (FR-003).
- Q: How is the guard shown to refuse planted targets without breaking the real configure? → A: The governance test runs the shared guard functions in CMake script mode on a scratch project with planted Qt and network targets; the real tree's configure check stays as is (FR-010).
- Q: May later features add commands without changing the envelope or exit table? → A: Yes; commands register name, summary and schema id; the envelope and exit table are fixed by this feature and change only through a new schema version (FR-003, FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Discover the evidence commands (Priority: P1)

An engineer, the research lead or a thin Python wrapper asks `mg_evidence --help --json` which commands exist, with
their one-line summaries, exit-code table and output schema names, and gets one stable machine-readable answer.

**Why this priority**: Every later Round 7 group adds commands to this tool; the wrappers (MG-961) and the operator
skills find them through this listing.

**Independent Test**: Run `mg_evidence --help --json` twice; parse the output; compare bytes.

**Acceptance Scenarios**:

1. **Given** a built tool, **When** `mg_evidence --help --json` runs, **Then** it exits 0 and prints one canonical JSON
   envelope whose result lists every command the build registers (name, summary, schema), the exit-code table and the
   tool version.
2. **Given** the same build, **When** the listing runs twice, **Then** both outputs are byte-identical.
3. **Given** `mg_evidence --help` without `--json`, **When** it runs, **Then** it prints a human-readable usage text
   naming the same commands and exits 0.

### User Story 2 - Canonical JSON for comparisons (Priority: P1)

An engineer or a later command (equiv compare, registry write, bundles) turns a JSON file into its canonical form in
one of the fixed byte forms the Python pipeline writes today, so that C++ and Python outputs can be compared byte for
byte.

**Why this priority**: Track C equivalence (MG-907) and the byte-identical ports (MG-908, G2) all rest on one fixed
JSON writer.

**Independent Test**: Run the sample command `mg_evidence canon FILE --form F` on planted JSON files (nested objects,
unicode, floats such as 0.1, 1e-05, 1e+16, 100000.0, -0.0, large and small integers) and compare with hand-written
expected bytes.

**Acceptance Scenarios**:

1. **Given** a planted JSON file, **When** `canon` runs with each form (`pretty`: two-space indent, sorted keys, ASCII
   escapes, trailing LF; `compact`: no spaces, sorted keys, UTF-8 kept; `compact-ascii`: no spaces, sorted keys, ASCII
   escapes), **Then** the bytes equal the hand-written expected file for that form.
2. **Given** the same input, **When** `canon` runs twice, **Then** the outputs are byte-identical.
3. **Given** a file that is not JSON, **When** `canon` runs, **Then** it exits 5 with a diagnostic naming the offset;
   a missing file exits 3; an unknown form exits 2.

### User Story 3 - Qt-free, network-free guard (Priority: P1)

The lead and CI rely on a configure-time check and a governance test that fail when `mg_evidence` reaches Qt or a
network library through its link closure, so evidence tooling can never open a connection or pull in GUI code.

**Why this priority**: The offline rule and the owner's Q2 condition (a separate tool with no Qt and no network) are hard rules.

**Independent Test**: The governance test runs the shared guard on the real target (passes) and on a planted target that
links a network library (must fail with the item named).

**Acceptance Scenarios**:

1. **Given** the configured tree, **When** CMake configures, **Then** the guard reports `mg_evidence` free of Qt and
   network libraries, and stops the configure with an error when it is not.
2. **Given** `governance.r7_evidence_no_qt`, **When** it runs, **Then** it passes on the real target and shows that a
   planted target linking a network library (and one linking a Qt target) is refused by the same guard.

### Edge Cases

- An unknown command exits 2 with an error envelope (`--json`) or one stderr line, never a stack trace.
- A command run without `--json` writes the same result as plain text or the canonical JSON alone; the envelope is only
  added with `--json`.
- Non-finite numbers cannot appear in canonical output: a NaN or infinity in a result is an internal error (exit 1), as
  Python's `allow_nan=False` refuses it.
- Integers outside the signed 64-bit range in an input file are refused (exit 5) rather than silently rounded.
- Duplicate keys in an input object are refused (exit 5, `evidence.validation.json`): mg::Json keeps one value per key,
  and the pipeline never writes duplicate keys, so a refusal is safer than silently keeping one of them.
- Output paths in results are relative to the repository root or the given folder; no absolute path, clock time or host
  name appears outside an `environment` block.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST build a tooling executable `mg_evidence` from tools/evidence with the normal presets;
  it is never installed and is a separate tool from mg_ledger.
- **FR-002**: `mg_evidence` MUST link only mg_core and the repository tooling's process helper library mg_ledger_lib
  (which itself links nothing; reused so git and programs start through the one allowlisted launch site), plus the C++
  runtime; the configure-time Qt-free guard (`mg_assert_qt_free`) MUST run on it and stop the configure when its link
  closure reaches Qt or a network library. Code under tools/evidence uses portable standard C++ only (no Windows-only
  header or call), so the Linux builds need no change.
- **FR-003**: `mg_evidence --help --json` MUST print one envelope `{"schema": "mg.evidence.cli/1", "command": "help",
  "ok": true, "result": {...}}` listing each registered command (name, summary, output schema id), the exit-code table
  and the tool version; `--help` alone MUST print usage text.
- **FR-004**: Every command MUST support `--json`, which wraps its result in the same envelope; failures MUST give
  `ok: false` with `error: {code, message}` and the exit code from the table.
- **FR-005**: The exit-code table MUST be the R6-061 table: 0 done (the verdict is in the result), 1 internal, 2 usage,
  3 io, 5 validation, 7 refused.
- **FR-006**: The tool MUST provide one JSON writer that reproduces the three byte forms the Python pipeline writes:
  `pretty` (`json.dumps(indent=2, sort_keys=True) + "\n"`), `compact` (`separators=(",", ":"), sort_keys=True,
  ensure_ascii=False`) and `compact-ascii` (`separators=(",", ":"), sort_keys=True`, ASCII escapes), including Python
  float `repr` and integer text.
- **FR-007**: The sample command `mg_evidence canon FILE [--form pretty|compact|compact-ascii]` MUST print the file in
  the chosen form (default `pretty`); stdout is written in binary with LF line ends only, and the output MUST be
  byte-identical on repeat.
- **FR-008**: The tool MUST provide shared helpers later commands use: sha256 of bytes and files (raw and CRLF-to-LF),
  reading and writing files as bytes, atomic writes (temporary file then rename), and running git and other programs
  with captured output and exit code through one process helper (no shell, arguments passed as a list).
- **FR-009**: The envelope schema (`mg.evidence.cli/1`) MUST be a schema file under docs/cli/schema/ and the help result
  MUST name it.
- **FR-010**: CTest MUST register `evidence.r7_skeleton` (help listing, envelope, exit codes, canonical forms against
  hand-written expected files, repeat identity) and `governance.r7_evidence_no_qt` (real target passes, planted Qt and
  network targets refused); each prints `<test name without prefix>: OK` as its pass line, which CTest matches.
- **FR-011**: The tool MUST make no network connection and read no file under out/r6-holdout or its backup; tests use
  planted fixtures only.
- **FR-012**: Results MUST contain no clock time, host name or absolute path outside an explicit `environment` block.

### Key Entities

- **Envelope (`mg.evidence.cli/1`)**: schema, command, ok, result or error {code, message}.
- **Command registration**: name, summary, output schema id, handler; the help listing is generated from it.
- **Canonical form**: one of `pretty`, `compact`, `compact-ascii`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `mg_evidence --help --json` lists 100% of the registered commands, and two runs give identical bytes.
- **SC-002**: `canon` matches the hand-written expected bytes for all three forms on every planted file (0 differing
  bytes), and repeats are identical.
- **SC-003**: The configure-time guard reports 0 Qt and 0 network items for `mg_evidence`; the planted Qt and network
  targets are each refused (2 of 2).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_skeleton|governance\.r7_evidence_no_qt)$"` passes
  (2 of 2).

## Assumptions

- `--help --json` is the discovery path for wrappers; there is no separate catalog file (unlike the studio catalog).
- The tool reuses mg_core's JSON value (sorted keys) and sha256; the Python-compatible writer lives in tools/evidence.
- The Python-compatible writer only needs the value range the pipeline produces (strings, booleans, null, signed 64-bit
  integers, finite doubles, arrays and objects with string keys).
- The test label prefix `evidence.` is new; governance and gate regexes that select by label keep working because the
  tests also carry a label.
- Lone surrogates (which Python can read) are outside scope: the core parser refuses them (exit 5).
