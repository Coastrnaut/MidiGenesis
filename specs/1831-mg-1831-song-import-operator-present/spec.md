# Feature Specification: Import errors name the place and a missing file

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1831 song import, operator: present (CAP-0327). AC-1: show mgl import error line column: stderr names line:column and hint
(`backlog.cap_0327.ac01_show_mgl_import_error_line_column`). AC-2: show missing import path not found: exit 3 with not_found
(`backlog.cap_0327.ac02_show_missing_import_path_not_found`). Fail text for both: planted cli-ws-import-output, the step skipped.
**Source**: ledger MG-1831. Related: MG-1829, MG-1830 and MG-1607 change the same import command; merge note, different lines.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Do studio commands that read a plan through the same reader also get the place form? → A: Yes; the plan reader is shared, so every
  caller's `ws.import.plan` message gains line, column and hint; only codes and exit codes are pinned by existing tests, not the text
- Q: How are several errors joined on stderr? → A: With "; " on one line, the first 5 errors, as today
- Q: Is a missing source checked before `--format` and the other options? → A: After the argument-count and seed checks and before the format
  is chosen (so before the MIDI-only, inside-target, target-state and minimum-free-space checks), so a mistyped path never reads as a format problem

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan error says where it is (Priority: P1)

An operator imports an MGL plan with a mistake. Today the refusal lists only the error code and message. It must name the line and column of
each error and its hint, as the plan checker does, so the operator can go straight to the place.

**Independent Test**: import a plan with an error on a known line; stderr shows `line:column`, the code and the hint.

**Acceptance Scenarios**:

1. **Given** a plan with an unknown statement on line 3, **When** it is imported, **Then** the import is refused (exit 5) and stderr contains
   `3:` followed by the column, the error code and `(hint: ...)` when the error has a hint.
2. **Given** a plan whose error comes from the compile step (after parsing), **When** it is imported, **Then** the same form is used.

### User Story 2 - A missing file is named as missing (Priority: P1)

An operator mistypes the path to import. Today the answer depends on the extension: a file with an unknown extension gets "cannot tell the
source format", and others get a general read failure. A missing file must be reported as not found, with exit 3, whatever its extension.

**Independent Test**: import a path that does not exist; stderr has `not_found`, exit 3, no folder is made.

**Acceptance Scenarios**:

1. **Given** a path that does not exist (any extension, or none), **When** it is imported, **Then** the import is refused with
   `ws.cli.not_found`, exit 3, the message names the path, and the target folder is not created.
2. **Given** a `--journal` path that does not exist, **When** it is imported, **Then** the same refusal names the journal path.

### Edge Cases

- More than 5 errors: the first 5 are shown, as today, each in the place form.
- An error without a known place (no line): it is shown with its plan path, as the plan checker shows it.
- The path exists but is a folder: refused as not a file with `ws.cli.not_found`, exit 3.
- A missing source that would also lie inside the target: the missing-path refusal comes first (it is checked earlier).
- Plan text with control characters: shown terminal-safe, as the plan checker already shows it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every plan error (up to 5, joined with "; ") shown by a plan refusal from the shared plan reader MUST be written in the plan checker's form: `line:column: error code: message
  (hint: ...)`, the hint only when present.
- **FR-002**: The refusal code (`ws.import.plan`) and exit code (5) MUST stay as today.
- **FR-003**: An import whose source path or journal path does not exist or is not a file MUST be refused with `ws.cli.not_found`, exit 3,
  naming the path, before the format is chosen and before the target is touched.
- **FR-003a**: Plan error text MUST be terminal-safe (control characters made visible), as in the plan checker's form.
- **FR-004**: Existing files MUST import exactly as today; stored projects and songs are unaffected.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 plan error kinds (parse, compile) show line and column and the hint.
- **SC-002**: 3 of 3 missing paths (`.mgl`, unknown extension, journal) give exit 3 with `not_found`; 0 folders are created.
- **SC-003**: Each planted fault (one step skipped) makes its acceptance test fail.

## Assumptions

- The plan checker's form is the existing diagnostic format already shown by plan validation; no new format.
- Offline; no provider calls or spend in tests; no metric registry rows.
