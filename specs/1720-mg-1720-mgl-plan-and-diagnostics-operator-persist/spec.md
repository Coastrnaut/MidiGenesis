# Feature Specification: Documentation links exist (MG-1720)

**Feature Branch**: `feat/r7-g047-mgl` (group branch; no feature branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1720, "MGL plan and diagnostics, operator: persist" (source CAP-0263; R-IDEA-30147, R-IDEA-7820,
R-IDEA-5306). AC-1: every linked path in the documentation exists at the pinned revision. Test
`backlog.cap_0263.ac01_doc_links_exist`; it fails when a link to a moved file is left in place.

## Scope

The links section of the existing documentation check (MG-300, MG-853) already resolves every relative link and anchor
of the public documentation (README.md, examples/README.md and the docs/guides, docs/mgl, docs/mcp, docs/cli,
docs/architecture and docs/metrics folders) and never fetches external links. It runs today only inside the full
`docs.check`, which CI runs but the gate's product guards do not. This feature is a residual: one named test that runs
only the links section on the checked-out tree (the pinned revision) and proves on a planted copy that a moved file
and a missing anchor are reported.

## Clarifications

### Session 2026-12-22

- Q: Should the named test run in the gate's product guards or only in CI like docs.check? → A: In the product guards
  (its name is not a governance or docs test), so a moved file breaks the next gate, not only CI.
- Q: Where does the planted root live? → A: In the test's own build folder, written fresh at each run; nothing is
  written in the repository.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A link never points at a moved file (Priority: P1)

An operator follows a link in the documentation and finds the page. When a file moves and a link is left behind, the
named test fails and names the page, the line and the link.

**Why this priority**: broken links in the reference pages stop an operator at the first step.

**Independent Test**: run `backlog.cap_0263.ac01_doc_links_exist`: the links section on the repository reports 0
defects; on a planted copy whose page links to a moved file and to a missing anchor it reports both.

**Acceptance Scenarios**:

1. **Given** the checked-out tree, **When** the test runs, **Then** every relative link and anchor of the public
   documentation resolves (0 defects).
2. **Given** a small planted root whose page links to `moved.md` (absent) and to `target.md#missing-heading`,
   **When** the links section runs on it, **Then** both defects are reported with page and line, and the check exits
   non-zero.

### Edge Cases

- External (http/https) links are not fetched and not counted (offline rule).
- A link to a folder counts when the folder exists.
- Lab pages (docs/lab) are research and engineering records and are outside this check, as in the existing section.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST run the links section of the documentation check on the checked-out tree and pass only
  with 0 defects.
- **FR-002**: The test MUST run the same section on a planted root holding a link to a moved file and a link to a
  missing anchor, and MUST fail unless both are reported.
- **FR-003**: The test MUST not fetch any external link and MUST not write into the repository.
- **FR-004**: If the run finds a broken link in the tree, the link is fixed in the same change and named in the
  report; otherwise no documentation or product file changes.

### Key Entities

- **Relative link**: a Markdown link to a repository path, with an optional `#anchor`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 broken relative links or anchors in the public documentation at the tested revision.
- **SC-002**: 2 of 2 planted defects reported.
- **SC-003**: 0 network connections during the test.

## Assumptions

- "The documentation" is the public documentation set of the existing links section (listed in Scope); the
  docs/lab records are excluded as there.
- "The pinned revision" is the revision the test runs on (the gate pins it).
