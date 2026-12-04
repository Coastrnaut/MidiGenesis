# Feature Specification: Stable goldens: structural MCP oracle, one update path, pin classes

**Feature Branch**: `feat/mg-651-stable-goldens` (spec directory `specs/651-mg-651-stable-goldens-structural-mcp-oracle-one-update`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-651 (R6-249) Stable goldens: structural MCP oracle, one update path, pin classes. Why: theme T6 (Reproducibility); informs paper reasons C20-R1, C19-R1 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: a new tool or a model-reference edit no longer forces lead fix-ups across whole-stdout goldens, every re-pin has a stated cause, and the determinism pins the paper relies on stay exact."

## Context

Research write-up RP-170 (`docs/lab/eng-support/golden-churn.md`) measured Rounds 3-5: 76 re-pin events, half of them in
three MCP stdio goldens that store the whole `tools/list` reply (about 232 KB) on one line, 4 of 5 lead fix-ups after
merges caused by those goldens, and one model-reference text edit cascading into four checked-in places. This feature
makes golden maintenance cheap without weakening any determinism pin the paper relies on. It is test infrastructure only:
no product behaviour changes.

## Clarifications

### Session 2026-12-04

- Q: Does this feature weaken determinism? → A: No: the listed determinism pins stay byte-exact; only whole-stdout MCP goldens become structural, and their protocol shape stays exact (FR-001, FR-013, User Story 6).
- Q: Which regeneration paths merge? → A: The MCP golden refresh script, `regression_tool repin` and `round5_journeys_check --write-oracles` become classes of the one front end (FR-006).
- Q: Why is this feature scheduled first? → A: It changes test infrastructure that later features extend; scheduling it after the bootstrap keeps every later golden on the new rules (Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-014).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tool addition changes one golden line (Priority: P1)

A feature agent adds a tool to the MCP tool registry. Today every whole-stdout MCP golden changes (one 232 KB line per
session file), and a second branch merged later makes them stale again. After this feature the MCP stdio interop tests
still check the protocol shape exactly (request ids in order, `jsonrpc` 2.0, exactly one of result or error, response
line count, stderr log lines), but compare the tool catalogue as one sorted line per tool (tool name plus a digest of
that tool's full definition: name, title, description, input and output schemas, annotations and metadata), shared by every session file, and compare embedded content hashes as masked tokens checked against
the header constants.

**Why this priority**: it removes the largest single source of churn and of lead fix-ups (38 of 76 events).

**Independent Test**: `governance.r6_mcp_interop_structural` drives the structural interop test against a planted
registry served by a planted stdio server and counts changed golden lines.

**Acceptance Scenarios**:

1. **Given** goldens written from a planted registry of N tools, **When** one tool is added to the registry and the
   goldens are regenerated, **Then** exactly one line changes across all golden files (the new tool's catalogue line)
   and the structural comparison of the new output passes.
2. **Given** goldens written from a planted registry, **When** one tool's description is edited and the goldens are
   regenerated, **Then** exactly one line changes (that tool's catalogue line).
3. **Given** goldens written from a planted registry, **When** the server output omits a tool, adds an unknown tool,
   changes a tool's schema, or breaks the protocol shape (missing `jsonrpc`, both result and error, an extra or missing
   response line), **Then** the structural comparison fails with a message naming the difference.
4. **Given** a resources reply that embeds the model-reference and schema SHA-256 values, **When** the embedded values
   equal the header constants, **Then** the golden stores `@MODEL_REF_SHA@` and `@SCHEMA_SHA@` tokens and the
   comparison passes; **When** the embedded value differs from the header constant, **Then** the comparison fails.
5. **Given** the real `midigenesis_mcp` server, **When** the existing tests `mcp.stdio_legacy`, `mcp.stdio_modern`,
   `mcp.stdio_resources` and `mcp.stdio_noise` run against the converted goldens, **Then** they pass.

---

### User Story 2 - A model-reference edit changes one checked-in hash (Priority: P1)

An engineer edits the MGL model-reference text. Today the header constant, two MCP goldens and the composed planner
prompt pins all change. After this feature every derived artefact reads the header constant at test time, so a
model-reference text edit changes exactly one checked-in hash: the header constant `kModelReferenceSha256`.

**Why this priority**: it removes the hash cascade (RP-170 group 2) that made one doc edit touch four files.

**Independent Test**: `governance.r6_model_ref_single_source` plants a model-reference text edit (a new constant value)
and counts the checked-in files that would have to change.

**Acceptance Scenarios**:

1. **Given** the checked-in tests, fixtures, headers and sources, **When** the check searches for the literal values of
   `kModelReferenceSha256` and `kMglSchemaSha256`, **Then** each value occurs in exactly one checked-in file (its
   header).
2. **Given** a planted copy of the header with a changed model-reference constant, **When** the check counts the
   checked-in files whose content must change for the tests to stay green, **Then** the count is exactly 1.
3. **Given** a planted fixture that copies the model-reference hash literally, **When** the check runs on the planted
   tree, **Then** it fails and names the copying file.
4. **Given** the composed planner prompt pins, **When** they are checked, **Then** they pin the composed prompt with the
   model-reference text replaced by a fixed token, and the composition order check still proves that the full model
   reference is embedded.

---

### User Story 3 - One update path with a mandatory reason and a diff report (Priority: P2)

A feature agent needs to refresh goldens after an intended behaviour change. Today three regeneration paths follow
different rules. After this feature one front end, `python -I scripts/update_goldens.py`, regenerates every golden class
from the built binaries (MCP interop goldens, the regression library as a new version, the Round 5 journey oracles and
the pin manifest), requires `--reason`, refuses a dirty tree or a stale build, and writes a diff report.

**Why this priority**: one path with one set of rules prevents unreviewed refreshes and gives the lead a reviewable report.

**Independent Test**: `governance.r6_update_goldens_report` runs the front end against a planted repository and build.

**Acceptance Scenarios**:

1. **Given** a clean planted repository and a fresh build, **When** `update_goldens.py` runs without `--reason` (or with
   an empty reason), **Then** it exits with code 2 and writes nothing.
2. **Given** a planted repository with an uncommitted change, **When** `update_goldens.py --reason "..."` runs,
   **Then** it exits with code 2, names the dirty paths and writes nothing.
3. **Given** a planted build whose binary is older than a tracked product source or CMake file, **When**
   `update_goldens.py --reason "..."` runs, **Then** it exits with code 2, names the stale binary and writes nothing.
4. **Given** a clean planted repository, a fresh build and a reason, **When** `update_goldens.py --reason "..."` runs,
   **Then** it exits 0, regenerates the selected classes and writes a JSON diff report listing every changed file with
   its old and new SHA-256, the changed line count, the added, removed and changed tool names, and the reason.
5. **Given** an unknown class name, **When** `update_goldens.py --class nosuch --reason "..."` runs, **Then** it exits
   with code 2 and lists the known classes.

---

### User Story 4 - Pin classes: determinism pins never change in place (Priority: P2)

The lead verifying evidence needs to tell reproducibility pins from convenience snapshots. A checked-in manifest,
`tests/fixtures/pins-manifest.json`, lists every SHA-256 constant in `tests/` and `include/` by file with its class:
`determinism` (guards byte-exact reproducibility; can change only by adding a new version with a reason),
`behaviour` (a snapshot of intended behaviour; names the property or tolerance check that stands beside the hash) or
`input` (a hash that is test input or provenance data, not an output pin).

**Why this priority**: it makes the paper's determinism pins tamper-evident while keeping behaviour pins cheap.

**Independent Test**: `governance.r6_pin_manifest` checks the manifest against the tree and against planted edits.

**Acceptance Scenarios**:

1. **Given** the checked-in tree, **When** the manifest check runs, **Then** every tracked file under `tests/` and
   `include/` that contains a SHA-256 literal is listed with a class and its literal count (equal to the file's count
   for `determinism` and `input` entries; informational for `behaviour` entries), and every listed file exists.
2. **Given** a planted copy where one recorded determinism value is replaced in place, **When** the check runs,
   **Then** it fails and names the file and the missing value.
3. **Given** a planted copy where a determinism file gains a new version (a new regression library version with a
   reason, or a corpus pin whose previous value is kept with a reason), **When** the check runs, **Then** it passes.
4. **Given** a planted copy with a SHA-256 literal in an unlisted file, or a behaviour entry without a named property
   check, **When** the check runs, **Then** it fails and names the file.
5. **Given** the checked-in tree, **When** the check runs, **Then** the paper-critical determinism pins are listed as
   `determinism`: `tests/fixtures/regression/library_v1.txt`..`library_v3.txt`, the corpus `midi_sha256` pins in
   `tests/fixtures/mgl/corpus/corpus.json`, `tests/fixtures/mgl/compile/oracle.json` (exact.mgl oracle) and the
   pre-repair pins in `tests/fixtures/round5/pre-repair/pre_repair.json`.

---

### User Story 5 - Every re-pin states its cause (Priority: P3)

The lead reviewing a branch needs every fixture re-pin to cite why it happened. A governance check,
`python -I scripts/repin_cause_check.py`, fails when a non-merge commit modifies an existing fixture-class file without
one of three allowed causes: a product change in the same commit, a `Re-pin-cause: <commit sha or MG id>` line in the
commit message, or a reason entry (a `"reason":` key, or a line starting with
`reason:` or `reason=`) added to the fixture in the same commit.

**Why this priority**: it makes silent re-pins visible; it builds on the classes of Stories 3 and 4.

**Independent Test**: `governance.r6_repin_cause` runs the check over planted commits in a temporary repository.

**Acceptance Scenarios**:

1. **Given** a planted commit that modifies a fixture-class file and nothing else, with no cause line and no added
   reason, **When** the check runs over that commit, **Then** it exits 1 and names the commit and file.
2. **Given** a planted commit that modifies a fixture-class file together with a product source file, **When** the
   check runs, **Then** it accepts the commit.
3. **Given** a planted fixture-only commit whose message contains `Re-pin-cause: MG-651` (or a commit sha), **When**
   the check runs, **Then** it accepts the commit; a malformed cause line (`Re-pin-cause:` with no value) is rejected.
4. **Given** a planted fixture-only commit that adds a reason entry to the fixture it modifies, **When** the check runs,
   **Then** it accepts the commit.
5. **Given** commits that only add new fixture files, or merge commits, **When** the check runs, **Then** they are not
   re-pin events and are accepted.

---

### User Story 6 - The paper's determinism pins stay exact (Priority: P1)

The paper's determinism result rests on byte-exact replay. This feature must not touch it.

**Independent Test**: the existing determinism tests run unchanged.

**Acceptance Scenarios**:

1. **Given** this feature merged, **When** `cli.mgl_compile_deterministic_midi`, `cli.mgl_compile_deterministic_project`,
   `cli.mgl_corpus_reproduce`, `cli.reproduce` and `core.regression_library` run, **Then** they pass.
2. **Given** this feature merged, **When** `tests/fixtures/regression/library_v*.txt`,
   `tests/fixtures/mgl/corpus/corpus.json` and `tests/fixtures/mgl/compile/oracle.json` are compared with main before
   the feature, **Then** they are byte-identical (their SHA-256 is recorded in the evidence report).
3. **Given** a planted copy in which one of these determinism values is replaced in place, **When**
   `governance.r6_pin_manifest` runs, **Then** it fails and names the file (the same guard as User Story 4, scenario 2).

### Edge Cases

- A session file without any `tools/list` reply (noise, resources) keeps exact line comparison after masking; only
  `tools/list` replies become structural.
- Two `tools/list` replies in one session must both match the shared catalogue.
- Whitespace-only edits inside one tool's text do not change that tool's digest (the digest ignores whitespace so it is
  independent of the JSON writer's layout); every other content change does.
- The front end run with no classes changed writes a report with zero changed files and exits 0.
- `Re-pin-cause:` must be at the start of a message line; the words in the subject line do not count.
- A fixture file deleted or renamed is not a re-pin event.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MCP stdio interop test MUST keep exact checks on protocol shape: request ids answered in order,
  every stdout line a JSON object with `jsonrpc` 2.0 and exactly one of result or error, the expected response line count
  and the minimum stderr log line count.
- **FR-002**: For every `tools/list` reply the test MUST compare the sorted set of tool names and one digest per tool
  against a catalogue golden stored one tool per line and shared by all session files, so that adding, removing or
  changing one tool changes exactly one golden line.
- **FR-003**: Embedded content hashes MUST be stored in goldens as `@MODEL_REF_SHA@` and `@SCHEMA_SHA@` tokens and
  checked against the header constants read at test time; `@VERSION@` keeps its current meaning.
- **FR-004**: Golden lines other than `tools/list` replies MUST stay exact after masking.
- **FR-005**: The literal values of `kModelReferenceSha256` and `kMglSchemaSha256` MUST occur in exactly one checked-in
  file each under `tests/`, `include/` and `src/`; the composed planner prompt pins MUST pin the composition with the
  model reference masked, so that a model-reference text edit changes exactly one checked-in hash.
- **FR-006**: `python -I scripts/update_goldens.py` MUST be the one front end for regenerating golden classes `mcp`,
  `regression`, `journeys` and `pins` from the built binaries (default: all classes); the old paths
  (`tests/scripts/mcp_refresh_goldens.py`, `regression_tool repin`, `round5_journeys_check --write-oracles`) become
  classes of it: the front end is the one documented update path, the refresh script forwards to it, and the two
  underlying tool modes stay available only for their own existing tests.
- **FR-007**: The front end MUST require a non-empty `--reason`, MUST refuse a dirty tree and a stale build (the binary's last
  build, i.e. its link time or the build system's last-build stamp for it, older than any tracked file of its input set: `src/`, `include/` and every `CMakeLists.txt` for every binary, plus
  test sources under `tests/` for the test program that hosts `regression_tool` and `round5_journeys_check`), and MUST exit 2 on any refusal with
  nothing written.
- **FR-008**: The front end MUST write a JSON diff report (default `out/goldens-report.json`, `--report PATH`) with
  reason, revision, classes run, and per changed file the old and new SHA-256, changed line count and changed tool
  names.
- **FR-009**: `tests/fixtures/pins-manifest.json` MUST list every tracked file under `tests/` and `include/` that
  contains a SHA-256 literal, with class `determinism`, `behaviour` or `input`, the literal count, for `determinism` the
  recorded values, and for `behaviour` the named property or tolerance check.
- **FR-010**: The manifest check MUST fail when a recorded determinism value disappears (an in-place change), when a
  SHA-256 literal appears in an unlisted file, when the count of a `determinism` or `input` entry differs, or when a
  behaviour entry names no property check. A `behaviour` entry's count is informational (refreshed by the `pins` class)
  so that a tool addition or a model-reference edit, whose behaviour pins change by design, needs no manifest edit.
- **FR-011**: `python -I scripts/repin_cause_check.py --range <rev-range>` MUST exit 1 for any non-merge commit that
  modifies an existing fixture-class file without a product change, a `Re-pin-cause:` line or an added reason entry, and
  exit 0 otherwise; usage errors exit 2. A cause line is `Re-pin-cause: <value>` at the start of a message line, where the
  value is an MG id (`MG-651`), an RP id (`RP-170`) or a 7-40 digit lowercase hex commit sha; any other value is malformed
  and does not count as a cause.
- **FR-012**: Fixture class MUST follow RP-170: files under `tests/fixtures/`, `*oracle*.json`, files whose name contains
  `sha256`, `regression/library_*.txt`, `corpus.json`, and test sources (tracked files under `tests/` outside
  `tests/fixtures/`) where every changed non-comment line differs only in a 16+ digit hex literal. Product change means any file under `src/` or `include/` or a CMake file outside
  `tests/`.
- **FR-013**: The determinism fixtures `tests/fixtures/regression/library_v*.txt`, `tests/fixtures/mgl/corpus/corpus.json`
  and `tests/fixtures/mgl/compile/oracle.json` MUST stay byte-identical, and the five determinism tests MUST pass.
- **FR-014**: All new checks MUST be offline (zero outbound connections, no provider contact, 0 USD), read only the repository and planted temporary copies, run with
  `python -I` or CMake script mode, and store no credentials; reports and evidence contain only paths, hashes, counts,
  tool names, the reason and the revision (no credentials, no personal data); no product source changes; mg_core stays
  Qt-free. Both scripts are repository maintenance tools, not studio CLI commands: they use the repository's script
  convention (0 success, 1 check failure, 2 refusal or usage) and add no studio CLI exit code.
- **FR-015**: The new tests MUST be registered in one self-contained include block so they can move with the per-area
  test list split.

### Key Entities

- **Tool catalogue golden**: one line per tool, `<name> <digest>`, sorted by name, shared by all session goldens.
- **Structural session golden**: one line per response; `tools/list` replies store `"@TOOLS@"` in place of the tool
  array; embedded hashes and the version are masked tokens.
- **Pin manifest entry**: file path, class, literal count, recorded values (determinism) or property check (behaviour).
- **Diff report**: reason, revision, classes, changed files with old/new SHA-256, changed lines and tool names.
- **Re-pin event**: a modification of an existing fixture-class file in a non-merge commit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Adding one tool to a planted registry changes exactly 1 golden line (previously every session golden).
- **SC-002**: A planted model-reference text edit requires exactly 1 checked-in hash change (previously 4 files).
- **SC-003**: 100% of SHA-256 literals in `tests/` and `include/` are classified in the manifest; 0 determinism values
  change in place.
- **SC-004**: The re-pin cause check rejects 1 of 1 planted cause-less commits and accepts 3 of 3 planted allowed forms.
- **SC-005**: All 10 named tests pass in the Release suite and the determinism fixtures are byte-identical to main.

## Assumptions

- The planted registry and server live in `tests/r6/goldens/`; they never contact a network or provider.
- The re-pin cause check is wired as a self-test plus a range mode for the lead; wiring it into the pre-merge freshness
  step belongs to the process-tooling feature (R6-250).
- The feature is scheduled right after the Round 6 bootstrap; every later build feature that edits files under
  `tests/` follows the rules introduced here.
- Hash constant means a 64-digit lowercase hexadecimal SHA-256 literal.
- Previous full-text composed prompt pins stay recorded in comments and in the MG-628 protocol for history.
