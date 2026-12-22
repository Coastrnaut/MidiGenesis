# Feature Specification: MG-2341 Semantic MGL diff

**Feature Branch**: `feat/r7-g046-mgl` (spec directory `2341-mg-2341-mgl-semantic-diff`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2341: rule-8 addition to the passed MG-156 canonical formatter: compare MGL documents semantically (`midigenesis mgl diff A B`)."

## Clarifications

### Session 2026-12-21

Autonomous run: documented reversible defaults under the owner's standing instruction.

- Q: Where do the diff lines go, standard output or standard error? → A: Standard output (lines, then the `differ:` line); diagnostics go to standard error like the other mgl commands (FR-003, FR-004).
- Q: Does `--check` style quiet output exist? → A: No option in this feature; the exit code alone tells same (0) from different (5) (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether two plans say the same thing (Priority: P1)

A musician has two versions of a song plan, one reformatted by hand or by an agent. They want to know whether the music the plans describe differs, ignoring layout, spacing, comments and line endings, and, if it differs, which statements changed.

**Why this priority**: AC-1 of MG-2341; a byte comparison reports a difference for every reformatting.

**Independent Test**: `cli.mg2341_mgl_diff` runs the command on planted plan pairs.

**Acceptance Scenarios**:

1. **Given** two plans that differ only in layout, spacing, comments or line endings, **When** `midigenesis mgl diff A B` runs, **Then** it prints `same: A B` and exits 0.
2. **Given** two plans whose canonical forms differ (for example a changed tempo and an added section), **When** the command runs, **Then** it prints each line only in A as `- <line>` and each line only in B as `+ <line>`, in document order, then `differ: N removed, M added`, and exits 5.
3. **Given** a plan that does not parse, **When** the command runs, **Then** it prints that plan's diagnostics and exits 4.
4. **Given** not exactly two plans, **When** the command runs, **Then** it prints the usage and exits 2.

### Edge Cases

- A and B are the same file: `same`, exit 0.
- A missing file: an I/O error, exit 3, like the other mgl commands.
- A plan over the size limit of the other mgl commands: refused the same way.
- Reordered lines: shown as removed and added lines (a line diff, not a move detector).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The CLI MUST offer `midigenesis mgl diff A B` that compares the canonical text forms of the two plans, as produced by the existing canonical formatter.
- **FR-002**: Equal canonical forms MUST print exactly `same: A B` (the two paths as given) and exit 0.
- **FR-003**: Different canonical forms MUST print the longest-common-subsequence line differences as `- ` and `+ ` lines in document order (at each change, removed lines before added lines), then `differ: N removed, M added`, all on standard output, and exit 5.
- **FR-004**: Parse failures MUST print the diagnostics and exit with the code the other mgl commands use (4); a missing file exits 3; a wrong argument count exits 2.
- **FR-005**: The canonical formatter MUST stay unchanged and idempotent, and no existing MGL file changes.
- **FR-006**: The output MUST be deterministic: the same inputs give the same bytes.

### Key Entities

- **Canonical form**: the text the formatter prints for a plan; two plans are semantically equal when their canonical forms are equal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 formatting-only pairs (spacing, comments, CRLF line endings) report `same`.
- **SC-002**: 1 of 1 changed pair reports the exact expected `-`/`+` lines and counts.
- **SC-003**: Parse error, missing file and usage cases exit 4, 3 and 2.
- **SC-004**: A planted fault (raw bytes compared instead of canonical forms) fails the test.

## Assumptions

- "Semantically equal" means equal canonical form; two plans that compile to the same notes but state different things (for example an explicit default) are reported as different.
- Text output only, no options; a JSON form or a quiet option is a later change if asked for.
