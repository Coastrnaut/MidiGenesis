# Feature Specification: One validation result on the command line and over MCP, and paging that shows each bar once (MG-2369, extends MG-201)

**Feature Branch**: `feat/r7-g134-roles` (spec directory `2369-mg-2369-extends-mg-201-mcp-end-to-end`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2369, a rule-8 addition to the passed MG-201 (MCP end-to-end; its spec folder is not changed).
Acceptance: "AC-1: show same result cli mcp @ cli-mgl-validate-output [extension]. Test backlog.r8_096.ac01 | AC-2: show
bar once through paging @ mcp-tool-reply [extension]. Test backlog.r8_096.ac02 | AC-3: midigenesis_ws_mcp
--grant-propose; absence of shell/file/network/approve/merge/lock tools; Claude Code as planner and critic [r8_covered
R-IDEA-6300]". Each planted fault: "MG-201 behaviour reverted to its passed state, so this ask fails".

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: Must the two results match as printed text or as data? → A: As data, compared in compact canonical form (the command line keeps its indented printing; key order and values must be the same).
- Q: Do `--brief`, `--lint` and `--value-ranges` take part in the comparison? → A: No; MCP `mgl.validate` has none of these options, so only plain `validate --json` is compared; `--lint` and `--value-ranges` keep their output, and `--brief` results use the same diagnostic shape.
- Q: Which side changes when they differ? → A: The command line, because the MCP result follows a published schema that requires `path`, `line` and `column`.

## What already exists (MG-201, MG-750, MG-831, MG-3839)

- `midigenesis mgl validate PLAN --json` prints `{ok, diagnostics[, flags]}` on stdout; its comment says it is "the MCP
  mgl_validate shape". The MCP tool `mgl.validate` returns the same fields.
- MG-831 checks that the two give the same verdict and the same diagnostic text lines, but it does not compare the JSON.
  Measured on this branch over the MG-831 corpus and the examples: 26 of 61 sources give different JSON. The command
  line leaves out `path` when it is empty and `line`/`column` when the position is unknown, while MCP always writes them
  (its published output schema requires them). MCP also caps the list at 100 diagnostics; the command line does not.
- The score inspection tools `score.notes`, `score.harmony` and `score.sections` page their lists (offset, limit,
  total, next_offset, -1 at the end) and accept a bar window (from_bar, to_bar).
- AC-3 is delivered: `midigenesis_ws_mcp --grant-propose` (MG-3839, test `mcp.ws_stdio_flow`; the workspace CLI check
  `ws_cli_check`), the workspace tool server has no shell, file, network, approve, merge or lock tool, and Claude Code is
  used as planner and critic over MCP (MG-201 `mcp.end_to_end`). This id adds no behaviour for AC-3.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script gets the same validation result from either route (Priority: P1)

A person's script validates a plan on the command line with `--json`; their assistant validates the same plan through
MCP. Both get byte-for-byte the same result object, so one parser and one set of rules serve both.

**Why this priority**: it is AC-1, and the measured gap is real (26 of 61 sources differ).

**Independent Test**: for each corpus source, run the command line with `--json` and the MCP tool on the same text and
compare the two objects.

**Acceptance Scenarios**:

1. **Given** a plan with a parse error whose diagnostic has no plan path, **When** it is validated both ways, **Then**
   both objects carry `"path": ""` and are equal.
2. **Given** a valid plan, **When** it is validated both ways, **Then** both objects are equal (`ok` true, the same
   `flags` when present).
3. **Given** a plan with more than 100 diagnostics, **When** it is validated both ways, **Then** both lists are cut the
   same way at 100.
4. **Given** the command line's stderr text and exit code for any corpus source, **When** this feature is in place,
   **Then** they are unchanged.

---

### User Story 2 - An assistant paging a score sees each bar once (Priority: P1)

An assistant reads a long track through `score.notes` a page at a time, or bar window by bar window. Every note, chord
and section appears exactly once, in order, and the last page says there is no more.

**Why this priority**: AC-2; a repeated or skipped bar makes the assistant's analysis wrong.

**Independent Test**: page through each paged score tool at every limit from 1 to the total and walk bar windows of
1, 2 and 3 bars; compare with the one-page read.

**Acceptance Scenarios**:

1. **Given** a song of several bars, **When** `score.notes`, `score.harmony` and `score.sections` are paged at every
   limit from 1 up, **Then** the concatenated items equal the one-page items, with no repeat and no gap, and the last
   reply has `next_offset` -1.
2. **Given** the same song, **When** `score.notes` and `score.harmony` are read in consecutive bar windows, **Then**
   each item appears in exactly one window, the window of its own bar.
3. **Given** a planted pager that repeats the last item of each page, or one that skips one, **When** the same check
   runs on it, **Then** it reports the fault.

---

### User Story 3 - The proposal-only workspace server stays as delivered (Priority: P3)

AC-3 is already covered; the spec records the existing tests so the ledger can cite them.

**Acceptance Scenarios**:

1. **Given** the existing tests `mcp.ws_stdio_flow` and `mcp.end_to_end`, **When** they run, **Then** they pass
   unchanged.

### Edge Cases

- A source the MCP transport refuses (empty, over the size limit) is outside AC-1: the command line reads files and
  answers; the MCP tool refuses before validating. Such sources are listed and skipped by name in the check, as MG-831
  does.
- A file that is not valid UTF-8 cannot be carried as MCP text unchanged; it is skipped by name.
- A bar window past the end of the song yields an empty page with `next_offset` -1.
- Paging with offset past the total yields an empty page with `next_offset` -1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis mgl validate PLAN --json` MUST write every diagnostic with `severity`, `code`, `message`,
  `path` (empty when none), `line` and `column` (0 when unknown), then `hint` and `fixes` when present, exactly as the
  MCP `mgl.validate` result does.
- **FR-001a**: Only the `validate --json` result changes; `--lint` and `--value-ranges` output stays as it is. With `--brief` the result uses the same diagnostic shape (it is the same `--json` result) but is not compared, because MCP has no brief option.
- **FR-002**: The command line `--json` list MUST be capped at 100 diagnostics in the same way as MCP.
- **FR-003**: The stderr text, the exit codes, the `--lint` output and the JSON of other commands (compile, decompile)
  MUST NOT change.
- **FR-004**: The MCP `mgl.validate` result, its schema and every MCP golden MUST NOT change.
- **FR-005**: Test `backlog.r8_096.ac01` MUST compare the two JSON objects for every source of the MG-831 corpus, the
  examples and one generated source with over 100 diagnostics, and MUST report the MG-201-era shape (path left out) as a
  mismatch (planted fault).
- **FR-006**: Test `backlog.r8_096.ac02` MUST page `score.notes`, `score.harmony` and `score.sections` at every limit
  from 1 to the total and walk bar windows of 1, 2 and 3 bars for `score.notes` and `score.harmony`, and MUST catch a
  planted repeating pager and a planted skipping pager.
- **FR-007**: No tool, capability or command-line option is added; offline only.

### Key Entities

- **Validation result**: `ok`, `diagnostics` (list), optional `flags`.
- **Page**: `offset`, `limit`, `total`, `next_offset`, `items`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the compared sources differ between the command line and MCP (was 26 of 61).
- **SC-002**: For every paged tool and every limit tried, 0 repeated and 0 missing items; every bar window holds only
  items of its own bars.
- **SC-003**: Both planted faults of AC-2 and the planted shape of AC-1 are reported.
- **SC-004**: 0 MCP golden files change.

## Assumptions

- The MG-831 corpus (tests/r6/mgl_parity/corpus) and the examples are the comparison set; transport-refused sources are
  skipped by name.
- A script that read the old command-line JSON and treated a missing `path` as empty keeps working (the field is added,
  never removed).
- Offline only: local programs and in-process servers; no provider, no spend.
