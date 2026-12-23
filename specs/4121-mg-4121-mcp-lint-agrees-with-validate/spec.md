# Feature Specification: MCP lint agrees with validate; the merge grant is checked once

**Feature Branch**: `fix/check-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4121, re-check of MG-1710 (2026-12-22; MidiGenesis-tmp/rechecks/MG-1710.md, G1 and G2). Ledger: "AC-1: unknown
engine, unknown reference and bad key give ok false with validate's code and line [planted: today's handler] | AC-2: over
the invalid fixtures lint is never ok where validate isn't | AC-3: valid plans answer as today | AC-4: an archived branch
as --grant-merge exits 2 before serving, and the option given twice exits 2".

## The fault (confirmed by reading main ddf6e82066)

- **G1.** The MCP tool `mgl.lint` answers `ok: true` with 0 errors for a plan that the MCP tool `mgl.validate` refuses,
  for example a track with an engine that does not exist. The plan parses, so lint runs its rules; the plan check's
  errors only become the reason the later rules were skipped and are not reported as findings (src/mgl/lint.cpp:700-717);
  the engine rule passes over an unknown engine because "unknown engines are a validation error" (src/mgl/lint.cpp:308);
  the engine stage does not run because the preview compile fails (src/mcp/tools/mgl_tools.cpp:190); so `ok` is true
  (src/mcp/tools/mgl_tools.cpp:214). A client that reads `ok` takes the plan as clean. MG-1710's AC-2 names this result
  as its failure.
- **G2.** `midigenesis_ws_mcp --grant-merge BRANCH` refuses an archived branch (src/cli_ws/mcp_main.cpp:183-194), but no
  test covers it; given twice, the last name silently wins and the first is dropped (src/cli_ws/mcp_main.cpp:120-133).

## Clarifications

### Session 2026-12-22

Autonomous run (lead rule: documented, reversible defaults; recorded here and in the commit).

- Q: Which validation does lint have to agree with? → A: The whole plan check that the MCP tool `mgl.validate` runs
  (loading, the generator-free stages and the engine stage). Lint takes its errors from that one check. It replaces
  lint's own separate engine run, so a call still does at most one strict compile.
- Q: What happens when lint already reports the same problem? → A: A validate error with the same code, line and column as an
  existing finding is reported once. The existing finding is kept.
- Q: Are validate's warnings and notes added too? → A: No, only its errors. Lint's own warnings and the warning count
  stay as they are.
- Q: Does the findings list keep its size limit? → A: Yes. The list keeps today's bound; the error count still counts every error.
- Q: Is the same branch name given twice also refused? → A: Yes. Any second `--grant-merge`, the same name or another,
  exits 2 with "--grant-merge given more than once".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lint does not pass a plan that validate refuses (Priority: P1)

An AI client (Claude Code over MCP) lints a plan before compiling it. When the plan has an error that validation finds,
lint must say so, with the same code and line, so the client fixes it instead of sending it on.

**Why this priority**: this is the fault; a client that trusts `ok` builds on a broken plan.

**Independent Test**: call `mgl.lint` and `mgl.validate` through the MCP tools on the same plans and compare.

**Acceptance Scenarios**:

1. **Given** a plan whose only fault is an engine that does not exist, **When** `mgl.lint` checks it, **Then** it answers
   `ok: false`, at least 1 error, and a finding with the code and line `mgl.validate` gives for that plan.
2. **Given** a plan that refers to a section or theme that does not exist, and a plan with a key that names no scale,
   **When** linted, **Then** each answers `ok: false` with `mgl.validate`'s code and line.
3. **Given** the same three plans and today's handler (planted), **When** the test reads the answers, **Then** it reports
   that lint said `ok: true`.

---

### User Story 2 - Over every invalid fixture lint and validate agree on "not ok" (Priority: P1)

**Independent Test**: every invalid MGL plan committed as a test fixture.

**Acceptance Scenarios**:

1. **Given** each committed invalid MGL fixture that `mgl.validate` refuses, **When** `mgl.lint` checks it, **Then** it
   is not `ok`.

---

### User Story 3 - Valid plans answer as before (Priority: P1)

**Acceptance Scenarios**:

1. **Given** committed valid plans, **When** linted, **Then** the answer (ok, error and warning counts, findings) is the
   same as before this change.

---

### User Story 4 - The merge grant is checked once, also for archived branches (Priority: P2)

The person who launches the workspace MCP server names the one branch it may merge into. An archived branch is not a
target, and naming the option twice is an error, not a silent choice.

**Acceptance Scenarios**:

1. **Given** a workspace with an archived branch, **When** the server is launched with `--grant-merge` naming it,
   **Then** it exits 2 before serving, with the "no branch" message, and prints nothing on its output.
2. **Given** `--grant-merge` given twice (two names, or the same name twice), **When** launched, **Then** it exits 2
   before serving and names the option.
3. **Given** the archived check removed (planted), **When** the test launches with the archived branch, **Then** it
   reports that the grant was accepted.

### Edge Cases

- A plan with both a lint finding and a validation error lists both; a validation error is not reported twice under the
  same code and line.
- A plan that does not parse keeps today's answer (parse findings, `ok: false`).
- A plan over the size limit keeps today's refusal.
- Validation warnings do not make lint fail; only errors do.
- A plan with more errors than the findings list holds: the list keeps its bound, `errors` counts them all, `ok` is false.
- A plan that fails only in the engine stage (for example a bass register under an octave) answers as today: the same
  errors, now taken from the one plan check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl.lint` MUST report every error that `mgl.validate` reports for the same plan as an error finding with
  validate's code (as the rule), line, column, path, message and hint, once (an existing finding with the same code,
  line and column counts). Validate's warnings and notes are not added.
- **FR-002**: `mgl.lint` MUST answer `ok: false` when `mgl.validate` answers `ok: false` for the same plan, and count
  those errors in `errors`.
- **FR-003**: For a plan `mgl.validate` accepts, the `mgl.lint` answer MUST stay as it was.
- **FR-004**: `midigenesis_ws_mcp` MUST exit 2 before serving when `--grant-merge` names an archived branch, with the
  message it gives for a missing branch.
- **FR-005**: `midigenesis_ws_mcp` MUST exit 2 before serving when `--grant-merge` is given more than once (the same
  name or another), with the message "--grant-merge given more than once".
- **FR-006**: The lint output schema and all other fields stay as they are (only new findings appear in the list).

### Key Entities

- **Lint answer**: ok, parse ok, error and warning counts, findings (rule, severity, line, column, path, message, hint,
  track, section, theme), skipped rules.
- **Validate answer**: ok, diagnostics (code, severity, line, column, message, hint).

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 planted plans (unknown engine, unknown reference, bad key) give lint `ok: false` with validate's code
  and line.
- **SC-002**: over all committed invalid MGL fixtures, 0 are lint-ok while validate refuses them.
- **SC-003**: committed valid plans: lint answers are unchanged (0 differences).
- **SC-004**: 1 of 1 archived-branch launch and 2 of 2 repeated-option launches exit 2 before serving.

## Assumptions

- The user's way is the MCP tool call (`mgl.lint`, `mgl.validate`) and the server's launch command; the tests use both.
- "Invalid fixtures" are the committed MGL plans under tests/fixtures/mgl that `mgl.validate` refuses (the invalid/,
  semantic/ and other folders), found by asking validate, not by name.
- The command line `midigenesis mgl validate --lint` and the studio plan check already validate first (re-check note);
  they are not changed.
- Codes, grammar and schema are unchanged; no new diagnostic code.
