# Feature Specification: MGL usage text equals the README block (MG-1719)

**Feature Branch**: `feat/r7-g047-mgl` (group branch; no feature branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1719, "MGL plan and diagnostics, operator: measure (part 2: MGL CLI usage text)" (source CAP-0262;
P-E-0204, P-E-0064). AC-2: the mgl usage text equals the usage block in the README. Test
`backlog.cap_0262.ac02_mgl_usage_equals_readme`; it fails when the README and the usage differ.

## Scope

"The usage text" is what `midigenesis mgl` prints after its `usage:` line when it is run without a subcommand (on
standard error, exit 2). "The README" is the MGL page docs/mgl/README.md; "its usage block" is the text block under
`### Commands`. Today that block is a shortened, hand-written synopsis: it lacks `contrast`, `effects`, `spec`, `fill`
and `scaffold`, merges `schema`, `examples` and `coverage` into one line and drops the explanation lines. Out of scope:
CAP-0262 row 1 (MG-1718, the audit hash chain).

## Clarifications

### Session 2026-12-22

- Q: Should the README carry the explanation lines too, or only the command lines? → A: All lines. "Equals" is read
  strictly; a synopsis-only comparison would leave the notes free to drift.
- Q: Where is the comparison done? → A: In a CMake test script that runs the built tool and reads the README; the tool
  gets no new option and no file is generated from it.
- Q: How is the README block found? → A: The first fenced block after the `### Commands` heading of docs/mgl/README.md;
  the test fails when the heading or the block is missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The README shows exactly what the tool says (Priority: P1)

An operator reads the command list on the MGL page and sees every subcommand and option the tool accepts, with the
same notes the tool prints. When either side changes alone, the named test fails and shows the first differing line.

**Why this priority**: a reference page that silently drifts from the tool sends operators to options that do not
exist, or hides ones that do.

**Independent Test**: run `backlog.cap_0262.ac02_mgl_usage_equals_readme`.

**Acceptance Scenarios**:

1. **Given** the built tool and the README, **When** the test runs, **Then** every line of the usage text, with its
   two-space indent removed, equals the line at the same place in the README block, and both have the same number of
   lines.
2. **Given** a copy of the README block with one line changed, **When** the comparison runs on it, **Then** it reports a
   difference naming the line number and both texts.

### Edge Cases

- The leading `error: missing subcommand` line and the `usage:` header are not part of the usage text.
- Line endings (CR LF on Windows) do not count; trailing spaces do.
- A missing `### Commands` heading or block fails the test with that reason.
- Indented explanation lines (six spaces in the tool) keep their remaining four-space indent in the README.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The README usage block MUST equal the usage text line for line, after removing the tool's two-space
  indent from each line.
- **FR-002**: The test MUST fail when they differ and name the first differing line with both texts.
- **FR-003**: The test MUST prove on a planted copy with one changed line that a difference is reported.
- **FR-004**: The usage text itself MUST stay unchanged (its words are relied on by other tests and the docs).
- **FR-005**: The prose under the block (diff, fix-preview, grammar notes, exit codes) stays as it is.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 differing lines between the usage text and the README block.
- **SC-002**: 1 of 1 planted difference reported.
- **SC-003**: Every subcommand the tool lists (21 today) appears in the README block.

## Assumptions

- Only docs/mgl/README.md carries the MGL command block; the top-level README links to it.
- The change to docs/mgl/README.md is the one documentation change, named in the report.
