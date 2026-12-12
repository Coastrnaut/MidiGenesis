# Feature Specification: Stale-reference scan of engineering docs and code comments

**Feature Branch**: `chore/lane-d-cleanup`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3455: scan docs/lab/engineering and comments in src, tools, tests and cmake for paths not on main and commit ids that are not commits; mark every hit fixed, noted, record or false positive; 0 unfixed run instructions (research cleanup lane D, LD-04)."

## Clarifications

### Session 2026-12-12

Answered by the agent with documented, reversible defaults.

- Q: What is a dated record? → A: Everything under `docs/lab/engineering/rounds/` except the pages listed as living in the evidence, the archived plans, `autocreator.md`, `steer.md`, the backlog folder and file, the research register and its notes, generated reports, and any sentence that says a file was ported, moved, renamed, retired or "formerly" somewhere.
- Q: Is a page whose own status note already translates its old commands stale? → A: It counts as noted; the commands stay as recorded.
- Q: Are local-only evidence, log and worktree paths hits? → A: They are false positives (kept outside git by design).
- Q: What is done with a hit in a file the documentation-move branch changes? → A: Noted and reported, not edited (FR-004).
- Q: Are output paths that a program creates stale? → A: No, false positives; so are planned files in a proposal and template names such as eNN or main-NN.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Instructions that work (Priority: P1)

A maintainer follows a command or a file path from an engineering page or a code comment and it exists.

**Why this priority**: a wrong path in a live instruction costs time and can make a check look broken.

**Independent Test**: repeat the scan; no hit classed as a live instruction remains.

**Acceptance Scenarios**:

1. **Given** the scope, **When** the scan runs on the final revision, **Then** every hit has one class in the table and
   no live instruction is unfixed.
2. **Given** a dated record, a gated spec, a frozen record or a registration file, **When** the change is reviewed,
   **Then** that file is unchanged.

### User Story 2 - A table that explains what stays (Priority: P2)

A reader who finds an old path can look up why it stays.

**Why this priority**: most hits are history, and fixing history would falsify it.

**Independent Test**: pick any hit and find its row.

**Acceptance Scenarios**:

1. **Given** the classification table, **When** its counts are added, **Then** they equal the scan's hit count.


### Edge Cases

- A file being moved by another running branch: its hits are listed as noted, with the branch named, and reported instead of edited.
- A generated file: the generator's text is fixed, not the output; if that needs a build, the hit is noted.
- Placeholders, globs that match, shortened file families and planted test paths are false positives.
- Text that a check compares exactly is not changed without its check.
- Any path with the sealed test-set name is never opened; such files are left out of the scan by name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The scan MUST cover every tracked text file under `docs/lab/engineering/` and the comments of tracked files under `src/`, `tools/`, `tests/` and `cmake/`, except files with the sealed test-set name.
- **FR-002**: A hit is a repository path that names no tracked file or folder on the scanned revision, or a backticked commit-like id that is not a commit in main's history.
- **FR-003**: Every hit MUST have exactly one class: fixed, noted, record or false positive, with a reason.
- **FR-004**: Every live run instruction or live pointer whose new place is known MUST be fixed, unless its file is being changed by the documentation-move branch, in which case it MUST be noted and reported.
- **FR-005**: Dated records, gated specs, frozen records, registration files and files pinned by a recorded hash MUST NOT change.
- **FR-006**: Code changes MUST touch comment text only.
- **FR-007**: No edited area MUST gain a line with round wording.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of hits are classed; class counts add up to the hit count.
- **SC-002**: 0 unfixed run instructions outside the files the move branch changes.
- **SC-003**: 0 changed lines outside comments in code files; 0 changed record, spec or registration files.

## Assumptions

- "Main" is the base revision of this branch (db4cb7b6b).
- Rows may be grouped per file and reason for records and false positives, with the hit count in the row, as lane D did.
- The scan script is a throwaway and is not committed; its rules are written in the evidence.
