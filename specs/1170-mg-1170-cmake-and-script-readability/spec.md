# Feature Specification: CMake and script readability

**Feature Branch**: `round8/specs-s6` (spec folder `specs/1170-mg-1170-cmake-and-script-readability`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1170 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md, section F2; priority P2;
kind new; batch S6; predecessor MG-1083; research input RP-226; research table row B14, scope widened). Scope as
drafted: "Each cmake/*.cmake and scripts/experiments/*.py starts with a purpose comment; cmake/gate.cmake split into named
functions; experiment step scripts within the CLAUDE.md 50-120 line rule; logic still in scripts moves to
studio/mg_evidence commands per research's RP-226 findings (research B14), byte-identical outputs on dev fixtures."
Acceptance as drafted: `governance.script_headers`: every listed file has a header comment; step scripts <= 120 lines;
gate.cmake split into named functions listed in its header. Byte-identical outputs on dev, synthetic and planted inputs.
Guard: no edit to a file named in any `*frozen.json` or the registration list; no change reaches a running lane's
binaries or scripts. Owner basis (PM relay 2026-12-10 18:11 EST): the repository must be readable with English and basic
programming skills, with no regex knowledge needed.

**Research inputs (read, not copied)**:
- RP-226 (`research/paper` 6a5c2cd83, `docs/lab/research-review-audit/rp-226-scripts-readability.md`, audit commit
  f0f2188cb): 53 Python files, 18,142 lines; 121 regex call sites in 12 files; 34 long functions (over 50 lines) and 92
  branchy functions (15 or more decision points); `smf.py` has no importer (remove); retention rules R1-R10; change kinds
  A-F (A remove, B plain-string rewrite, C move to an existing C++ command, D split a branchy step function, E explicit
  input file instead of an optional hidden import, F keep on purpose); work packets WP1-WP10.
- RP-227 (`research/paper` `docs/lab/research-review-audit/rp-227/`): the same 121 `scripts/experiments` sites route to
  this feature; checker parts route to MG-1166.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What counts as a header comment, and what program checks it? → A: The file's first non-blank lines are a comment
  block (CMake `#`, Python `#` after an optional shebang, or a module docstring) of at least one line that does not
  only repeat the file name; checked by a new `script-headers` subcommand of the existing Qt-free C++ repository
  checker (`mg_repo_check script-headers --root DIR`), registered as `governance.script_headers` with a negative
  companion `governance.script_headers_negative` over planted files under `tests/governance/script_headers/planted/`.
- Q: Where is the exempt list kept and how is it built? → A: One plain text file
  `tests/governance/script_headers/exempt.txt`, one `path<TAB>reason` line per file (reasons: frozen, registration,
  lane, record), written by hand at implement from the `*frozen.json` files, the registration list in
  `tools/ledger/repath.cpp` and the running lanes' driver lists; the check fails when a listed path does not exist and
  reports every exempt file it skipped.
- Q: Does "split gate.cmake into named functions" require moving code? → A: No. The file already defines its steps as
  functions (33 at this base); the requirement is that its header lists every function with a one-line purpose and the
  check compares the list with the definitions. Any further split is optional and must keep the gate's existing tests
  and a planted-feature dry run unchanged.
- Q: Which work packets are in this feature's delivery? → A: WP1-WP4 at delivery; WP5-WP10 stay in a deferred list with
  their RP-226 retention rule and trigger and land as later amendments or follow-up ids when the rule ends, so the
  feature can pass without waiting on R4-R10.

## User Scenarios & Testing *(mandatory)*

The users are a new contributor who opens a CMake script or an experiment script for the first time, the engineering
lead who keeps the tooling readable, and the gate and experiment lanes, which must see byte-identical behaviour.

### User Story 1 - Every tooling file says what it is for (Priority: P1)

A reader opens any `cmake/*.cmake` file or any `scripts/experiments/*.py` (including `eNN/analysis.py`) and the first
lines say, in plain words, what the file does, who calls it and how to run it.

**Why this priority**: Cheapest change with the widest effect; the check guards it from then on.

**Independent Test**: run `governance.script_headers` on the tree; every listed file passes; a planted file without a
header fails.

**Acceptance Scenarios**:

1. **Given** the tree at delivery, **When** `governance.script_headers` runs, **Then** every non-exempt top-level `cmake/*.cmake` and every
   non-exempt tracked `scripts/experiments/**/*.py` starts with a purpose comment and the check passes.
2. **Given** a planted CMake or Python file with no header comment, **When** the check runs, **Then** it fails naming
   the file.
3. **Given** a file named in any `*frozen.json` or the registration list, **When** the check runs, **Then** it is
   reported as exempt (frozen) and never edited.

---

### User Story 2 - Step scripts stay short and plain (Priority: P1)

Each experiment step script (`scripts/experiments/eNN/analysis.py`) is at most 120 lines; the regex sites, branchy
step functions and optional hidden imports that RP-226 found in step scripts are replaced by plain string steps, named
steps or explicit input files (WP2, WP3, WP4), with byte-identical entry results.

**Why this priority**: The step scripts are what readers open to understand an experiment (CLAUDE.md 50-120 line rule).

**Independent Test**: each changed entry's own `research.r6_eNN` test gives byte-identical `steps.json` and result files
on dev inputs before and after; the line-count part of `governance.script_headers` passes.

**Acceptance Scenarios**:

1. **Given** WP2 (`e02`, `e31`, `e63`), **When** their regex sites become plain string steps, **Then** each entry test
   and a planted-string table (normal, edge, malformed) give the same results with the old and new code.
2. **Given** WP3 (`e11`, `e13`, `e48`), **When** optional untracked imports become explicit input files named on the
   command line, **Then** the entry test gives byte-identical `steps.json` with the input present and absent.
3. **Given** WP4 (`e10`, `e29`, `e52`, `e57`), **When** branchy functions are split into named steps or their counting
   moves to `mg_evidence entry analyze`, **Then** entry results are byte-identical on dev inputs.
4. **Given** a planted step script of 121 lines, **When** the check runs, **Then** it fails naming the file and count.

---

### User Story 3 - Remove dead code and move remaining logic to C++ commands (Priority: P2)

Code no one runs is removed (WP1: `smf.py`, with its two prose readers re-pointed), and logic still held in shared
Python modules moves to existing `studio` or `mg_evidence` commands as each module's retention rule ends (WP5-WP10),
always with byte-identical outputs.

**Why this priority**: WP1 lands now; WP5-WP10 are scheduled by their retention rules and are not needed for the first
passing check.

**Independent Test**: for WP1, no importer exists on the removal commit and the governance/docs suite gives the same
results before and after; for each later packet, outputs are byte-identical on dev, synthetic and planted inputs with
the old side loaded from a git export of the old revision.

**Acceptance Scenarios**:

1. **Given** WP1, **When** `smf.py` is removed, **Then** a fixed-string search finds no importer and
   `scripts/experiments/README.md` and `docs/cli/README.md` no longer name it as a reader.
2. **Given** a packet whose retention rule has not ended (R4-R10), **When** this feature is delivered, **Then** that
   packet is listed as deferred with its rule and trigger, and its file is not changed.

---

### User Story 4 - The gate script reads as a list of named steps (Priority: P2)

`cmake/gate.cmake` lists its named functions in its header comment, one line each with what it does, so a reader can
follow a gate run without reading 1,500 lines top to bottom.

**Why this priority**: The gate file is the one most often read during a failure.

**Independent Test**: the header lists every `function(...)` defined in the file and no other; a gate dry run on a
planted feature gives the same step list and logs before and after.

**Acceptance Scenarios**:

1. **Given** `cmake/gate.cmake`, **When** the check runs, **Then** every function and macro it defines appears in the header list
   and every listed name is defined.
2. **Given** the change, **When** the gate's existing tests run, **Then** they pass unchanged.

### Edge Cases

- Files under R2 (`theory_reference/`), R3 (`citations.py`) and R4 (`stats.py`) stay Python on purpose (kind F): they
  get a header comment only, unless they are frozen.
- `corpus.py` (R7, E48 pin) and `freeze.py` (R8) are byte-pinned: they are exempt from edits, including the header.
- A file used by a running paid or MIDI lane (driver copies, frozen bin-root scripts): never edited; the check lists it
  as exempt.
- Step scripts already at 120 lines (e29, e63): any change must not push them over 120.
- Removing `smf.py` must not touch dated records that mention it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tracked top-level `cmake/*.cmake` file and every tracked `scripts/experiments/**/*.py` file MUST
  start with a purpose comment stating what the file does and how it is run, except files on the exempt list (FR-008).
  A purpose comment is the file's first non-blank lines (after an optional `#!` line): a `#` comment block, or a Python
  module docstring, with at least one line that does not only repeat the file name.
- **FR-002**: Every step script (`scripts/experiments/eNN/analysis.py`) MUST be at most 120 lines, its purpose
  comment included. Step scripts already open with a module docstring, so FR-001 adds no lines to them.
- **FR-003**: `cmake/gate.cmake` MUST list every `function(...)` and `macro(...)` it defines (28 and 5 at this base) in
  its header comment with a one-line purpose, and the list MUST match the definitions exactly. Any change to gate.cmake
  MUST leave a gate dry run on a planted feature with the same step list and logs, and the gate's existing tests
  passing.
- **FR-004**: CTest `governance.script_headers` MUST check FR-001..FR-003 and fail naming the file and rule; it MUST
  include planted failures (no header, 121-line step script, gate function missing from the header list) checked by
  `governance.script_headers_negative`; it runs as `mg_repo_check script-headers`.
- **FR-005**: WP1 MUST remove `scripts/experiments/smf.py` and re-point its two prose readers, after a fixed-string
  search shows no importer on the removal commit.
- **FR-006**: WP2, WP3 and WP4 (step scripts `e02`, `e31`, `e63`, `e11`, `e13`, `e48`, `e10`, `e29`, `e52`, `e57`) MUST
  be applied with the RP-226 equivalence test of their change kind (B, E, D), giving byte-identical `steps.json` and
  result files on dev inputs. The old side is the output of the same entry test on the same dev inputs, captured on the
  commit before the edit. Each comparison (file, old hash, new hash) is logged in the feature's `evidence.md`. WP3's
  explicit input files are data files named on the command line, not new Python.
- **FR-007**: WP5-WP10 MUST be applied only after their retention rule ends (R4-R10 in RP-226); until then each is
  recorded in the spec's deferred list with its rule and trigger. Each move to C++ gives byte-identical outputs on dev,
  synthetic and planted inputs, with the old side loaded from a git export of the old revision. The deferred list is a
  `## Deferred work packets` table in this spec's `evidence.md` (packet, files, retention rule, trigger).
- **FR-008**: The feature MUST NOT edit any file named in any `*frozen.json`, the registration list, a running lane's
  binaries or scripts, or a dated record; such files are on the exempt list
  `tests/governance/script_headers/exempt.txt` (path and reason per line), which the check reads and reports; a listed
  path that does not exist fails the check.
- **FR-009**: No new Python file is added; new logic goes to existing C++ commands (`studio`, `mg_evidence`) per CLAUDE.md.
- **FR-010**: The check itself MUST use plain string steps (no regular expressions).
- **FR-011**: `mg_repo_check script-headers` MUST exit 0 with no findings, 1 with findings, and 2 on a bad option or an
  unreadable exempt list, and MUST finish in under 10 seconds on the tree.
- **FR-012**: The negative test's planted set MUST hold exactly three cases: a CMake file with no header, a 121-line
  step script, and a gate file with a function missing from its header list.

### Key Entities

- **Header comment**: the leading comment block of a file; purpose, caller, how to run.
- **Exempt list**: paths the check does not require or edit, each with its reason (frozen, registration, lane, record).
- **Work packet**: an RP-226 WP row with its files, change kind, equivalence test and when it can land.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the non-exempt top-level `cmake/*.cmake` files (42 at this base) and of the non-exempt
  `scripts/experiments` Python files carry a header comment at delivery.
- **SC-002**: 0 step scripts over 120 lines.
- **SC-003**: The 5 regex sites in the step scripts (WP2) drop to 0; the scripts/experiments regex total (counted by the
  RP-226 method, a fixed-string search for `re.` calls, at f0f2188cb: 121) falls by at least those 5, and by every site
  in removed code.
- **SC-004**: 100% of changed entries give byte-identical `steps.json` and result files before and after on dev inputs.
- **SC-005**: Each planted failure makes the check fail with the file named.

## Assumptions

- MG-1083 (predecessor) is the Python-to-C++ move feature whose commands WP5-WP10 call; this feature does not duplicate
  its moves.
- RP-226 line numbers are at f0f2188cb; implementation re-locates each site on the current tree before editing.
- The check is part of the build-independent governance suite.
