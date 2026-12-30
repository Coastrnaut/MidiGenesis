# Feature Specification: The lint's JSON answer says ok false for a plan that is refused

**Feature Branch**: `feat/g17-small-faults` (ledger id MG-5331, spec folder `specs/5331-mg-5331-lint-json-ok-false-on-refusal`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5331; audit of MG-1258 (`audit-700/commands-faults.md`, `closeout/reads-audit-commands.md` section 4). Follows MG-1258
(FR-005) and MG-4121, which cured the same fault in the MCP tool `mgl.lint`.

## Background (facts at 99bcdd641e)

`midigenesis mgl validate PLAN --lint --json` takes `ok`, `errors` and `findings` from the lint rules alone. What the plan check refuses
stands only in `validation` and `validationOk`. So a plan whose fault no lint rule knows, for example a patch note over a theme note,
answers `"ok": true` beside `"validationOk": false` and ends with exit code 5. A program that reads only `ok` builds on a refused plan.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: What does the answer do with an error that a lint rule already names? → A: As MG-4121: the same code at the same line and column is
  listed once, and the lint's own finding stays.
- Q: Do warnings and notes of the plan check become findings too? → A: No, only errors. `warnings` counts the lint's warnings as before.
- Q: Do `validation` and `validationOk` stay? → A: Yes, unchanged, so a program that reads them today still can.
- Q: The check keeps at most 100 messages and closes a cut list with `mgl.too_many_diagnostics`, always an error. A good plan with more than
  100 warnings then answers `ok` false (`--lint --json`, `mgl validate --json`, the MCP tools `mgl.validate` and `mgl.lint`), or is even
  refused with exit code 5, when its compile has more than 100 messages. → A: The closing line is an error only when the whole list, also the
  part that was cut, has an error; else it is a warning. All these answers take it from one place, so all are cured by it.
- Q: What about an error that `--brief` finds? → A: It makes the plan refused today (`validationOk` false), so it is an error finding too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A program that reads only `ok` learns that the plan is refused (Priority: P1)

A script or an assistant checks a plan with `--lint --json` before it makes a song of it, and looks at `ok`.

**Why this priority**: this is the fault. The wrong answer is a silent yes.

**Independent Test**: check a plan whose only fault is a patch note over a theme note, and read the JSON answer.

**Acceptance Scenarios**:

1. **Given** a plan that the plan check refuses with `mgl.patch.overlap` and in which the lint rules find no error, **When** it is checked
   with `--lint --json`, **Then** `ok` is false, `errors` is at least 1, and one finding of severity `error` has the rule
   `mgl.patch.overlap` with the line and column of the entry in `validation`.
2. **Given** a plan with an engine that does not exist, **When** it is checked the same way, **Then** the same holds for
   `mgl.sem.unknown_engine`.
3. **Given** an error that a lint rule names with the same code, line and column, **When** the plan is checked, **Then** it is listed once.
4. **Given** a plan that is fine but conflicts with the brief given with `--brief`, **When** it is checked, **Then** `ok` is false and the
   conflict is an error finding.

---

### User Story 2 - The command and the MCP tool give the same errors (Priority: P2)

**Why this priority**: two answers for one plan make people distrust both.

**Independent Test**: check the same plans with the command and with the MCP tool `mgl.lint`, and compare.

**Acceptance Scenarios**:

1. **Given** each plan of user story 1 without a brief, **When** both check it, **Then** `ok`, `errors` and the list of error codes with
   line and column are the same.

---

### User Story 3 - Everything else stays (Priority: P1)

**Independent Test**: compare the exit codes, the text output and the answers for good plans with those of before.

**Acceptance Scenarios**:

1. **Given** a refused plan, **When** it is checked with `--lint --json`, **Then** the exit code is the one of before (5 for a patch
   overlap, 6 for an engine that refuses its register).
2. **Given** a plan without an error, **When** it is checked, **Then** the JSON answer is byte for byte the one of before.
3. **Given** any plan with at most 100 messages, **When** it is checked without `--json`, **Then** the output is the one of before.
4. **Given** a good plan with more than 100 warnings, **When** it is checked in any of these ways, **Then** it is accepted: `ok` is true, no
   error is counted, the exit code is 0, and the closing line is a warning.

### Edge Cases

- More than 100 errors: the check stops its list at 100 and adds the closing line, so `errors` counts at most these 101 and those of the lint
  rules; `ok` is false.
- More than 100 messages without an error: the closing line is a warning and `ok` is true.
- 100 warnings and an error behind them: the error itself may be cut; the closing line is an error, so `ok` is false.
- A plan that can't be read at all: as today, the messages stand on the error stream, no JSON answer is printed, and the exit code is 4.
- An error without a line: it is a finding with line 0 and column 0. In `validation` line and column are left out for it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The JSON answer of the lint MUST have `ok` false whenever the plan is refused, that is whenever `validationOk` is false or
  the lint finds an error.
- **FR-002**: Every error of the plan check, with or without a brief, that is not already a finding with the same code, line and column
  MUST be a finding of severity `error`, after the lint's own findings, with the check's code, place, message and hint; `errors` MUST
  count it.
- **FR-003**: The exit codes, the text output, `validation`, `validationOk`, `warnings`, `rulesRun`, `rulesSkipped` and `flags` MUST NOT
  change, except as FR-006 says.
- **FR-004**: The command and the MCP tool `mgl.lint` MUST give the same answer for the same plan.
- **FR-005**: The guide `docs/mgl/README.md` MUST say that `ok` covers the plan check and the lint. Accepted when that sentence stands
  beside the sentence about `--json` of the lint.
- **FR-006**: The closing line of a list that was cut MUST be an error only when the whole list has an error, and a warning otherwise. A plan
  without an error MUST NOT be refused, or answered with `ok` false, because it has many warnings.

### Key Entities

- **Finding**: one problem in the answer: its code (`rule`), severity, line, column, message and hint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the tested refused plans answer `ok` true (before: 2 of 2 without a lint error).
- **SC-002**: For every tested plan the command and the MCP tool list the same error codes and lines.
- **SC-003**: For every tested plan without an error and with at most 100 messages the answer is unchanged, byte for byte.
- **SC-004**: A good plan with 110 warnings is accepted in 4 of 4 answers: lint and plain JSON, lint as text, the MCP tool (before: 0).

## Assumptions

- A reader that stops early (more than 100 messages while a plan is read or laid out) still closes with an error, because nothing behind the
  stop was looked at. That isn't part of this feature.
- `studio plan lint` already counts the errors of both and is out of scope.
- The answer goes to the person's own program on this computer. Nothing is sent, stored or resent.
- Two committed answers of MG-750 (`unknown-chord`, `fixable`) hold the fault itself; they are renewed, and only in `ok`, `errors` and
  `findings`.
