# Feature Specification: One exit code for bad arguments, one for rule refusals (MG-3749)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3749: one documented exit code for bad arguments (unknown option or value), another for rule refusals; analyze --weights with an unknown name fails. AC-1 unknown option on each listed command exits with the bad-argument code. AC-2 a planted rule refusal exits with the refusal code. AC-3 analyze --weights nosuch exits with the bad-argument code naming the value." Source: Music suggestion MS-20, CLI test-drive finding F#11.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief): answered with the recommended defaults.

- Q: Is a request file field that the contract does not allow (for example `chart.write.request`) a bad argument or a rule refusal? → A: A rule refusal (5): the file is well formed and the field is judged by the request contract, as the MCP tool does.
- Q: Is a request that conflicts with an option (a `source` field together with `--base`) a bad argument? → A: Yes, exit 2: the fix is in the call.
- Q: Where do the messages of codes 2 and 5 go? → A: To stderr as `error: ...`, with the rule's code in brackets for 5 (unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script can tell "I typed it wrong" from "the rules said no" (Priority: P1)

A batch script calls the chart commands and must decide whether to fix its own call or to try another edit. Today the same kind of mistake (a bad option value, an unknown lane) returns 2, 4 or 5 depending on the command, and `analyze --weights nosuch` even returns 0. After this feature, every listed command returns 2 for a bad argument and 5 for a refusal by a rule, and the usage text states the codes.

**Why this priority**: Batch tools branch on exit codes; inconsistent codes make them retry hopeless calls or give up on good ones.

**Independent Test**: Run each listed command with an unknown option and with an unknown lane or profile name; all exit 2. Run a planted crossing-note extract without the boundary policy; it exits 5.

**Acceptance Scenarios**:

1. **Given** any listed command, **When** it is run with `--nosuch`, **Then** it exits 2 and the message names `--nosuch` (AC-1).
2. **Given** the planted funk chart, **When** `chart-extract` reads CLAV section 1 (a note crosses into section 2) without `--boundary-policy preserve`, **Then** it exits 5 with `[chart.extract.straddle]` (AC-2).
3. **Given** a planted MIDI file, **When** `analyze FILE --weights nosuch` runs, **Then** it exits 2 and the message names `nosuch` (AC-3).
4. **Given** the planted chart, **When** `chart-extract` or `chart-morph` is given `--lane NOPE`, **Then** each exits 2 (bad argument) and lists the valid lane codes.

### Edge Cases

- A malformed input file (not JSON, not a chart) is neither a bad argument nor a rule refusal: it keeps exit 4; an unreadable file keeps 3.
- `chart check --identity` keeps 5 for "fail" and 7 for "unknown" as its documented verdicts.
- A missing required option is a bad argument (2).
- A request field outside the contract is a rule refusal (5); a request field that conflicts with an option is a bad argument (2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The listed commands are `chart-extract`, `chart-write`, `chart-morph`, `chart-replace`, `chart check`, `occurrences` (join, lock, lock-check, list) and `analyze`.
- **FR-002**: A bad argument MUST exit 2 on every listed command: an unknown option, a missing required option, a value that is not of the right form, or a name (lane, section, dialect, weights profile) that does not exist.
- **FR-003**: A refusal by a rule (the inputs are well formed and named correctly, but the change or check is not allowed) MUST exit 5.
- **FR-004**: Unreadable files keep exit 3, malformed input files keep exit 4, write failures keep 6 (or 3 where a command already uses 3 for its output), and `chart check` keeps 7 for unknown.
- **FR-005**: `analyze --weights NAME` with no such profile MUST exit 2 with a message naming NAME, and print no result. Without `--weights`, the automatic profile choice is unchanged (an unavailable profile stays a `compositeError` field).
- **FR-006**: An unknown lane given to `chart-extract --lane` or `chart-morph --lane` MUST exit 2 and list the dialect's lane codes.
- **FR-007**: The general usage text MUST list the exit codes and their meaning in one line.

### Key Entities

- **Exit code table**: 0 ok, 2 bad argument, 3 file not readable or not writable, 4 input file not understood, 5 refused by a rule, 6 export or write failed, 7 unknown verdict (`chart check`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 listed commands exit 2 on an unknown option (AC-1).
- **SC-002**: The planted straddle refusal exits 5 (AC-2).
- **SC-003**: `analyze --weights nosuch` exits 2 naming `nosuch` (AC-3).
- **SC-004**: A reader finds the exit codes in the usage text without reading code.

## Assumptions

- Commands outside the listed set keep their codes; the finding's other commands (generate, validate, memory) are follow-ups.
- Planted inputs only: the committed synthetic fixtures under `tests/fixtures/chart/` and a MIDI exported from them.
- Existing callers keep working: the review scripts already treat 2, 4 and 5 as caller errors, and no success output changes.
- MG-3748 (same group) already uses 2 for an unknown lane in `occurrences`.
