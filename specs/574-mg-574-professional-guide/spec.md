# Feature Specification: MG-574 Professional guide

**Feature Branch**: `574-mg-574-professional-guide`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-574 Professional guide: Document piano roll, arrangement, versions, alternatives and shortcuts. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: All workflows trace to tested commands."

**Sequencing divergence**: the formal predecessor chain runs through MG-571 (release readiness gate, not recorded yet);
MG-572 and MG-573 are done in this branch. The guide consumes no result of MG-571.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults; no owner blocker.

- Q: What is a "workflow" for the traceability check? → A: Every `### ` section of the guide; each must cite at least
  one test name that ctest lists (`--show-only=json-v1`). The checker's TRACE section enforces it.
- Q: What does "tested command" mean for panels that no studio menu opens (MG-442..445, MG-497..506)? → A: The
  workflow cites the panel's test and says plainly that the panel is not in a studio menu yet; no menu path is
  invented. A short "Not in the studio menus yet" section lists them.
- Q: Are the full key tables repeated? → A: No; the guide gives the keys per workflow and links the keyboard map
  (which `test_keyboard_action_map` compares with the live window) for the complete tables.
- Q: Are unregistered names in older quickstarts (`test_candidate_annotations_sqlite`, `core.ranking`) cited? → A: No;
  only names ctest lists are cited (`test_candidate_annotation_panel`, `test_ranking`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Precise piano-roll editing (Priority: P1)

An experienced producer edits several tracks precisely: chooses the active track, uses ghost context, selects
overlapping notes, draws, moves, resizes, copies, quantizes, edits velocity and expression, and works entirely by
keyboard when wanted.

**Why this priority**: the piano roll is where professional users spend most time.

**Independent Test**: every workflow section cites at least one registered test; every key and menu name exists in
the keyboard map.

**Acceptance Scenarios**:

1. **Given** the guide's piano-roll sections, **When** the check runs, **Then** each section cites a registered test
   and every key is in the keyboard map.
2. **Given** a workflow without a cited test is added, **Then** the check fails naming the section.

---

### User Story 2 - Arrangement (Priority: P1)

The producer navigates the arrangement timeline, selects section ranges, edits sections, manages tracks and works
with harmony, motif and energy lanes, always with preview before commit and locks respected.

**Independent Test**: as US1 for the arrangement sections.

---

### User Story 3 - Versions and branches (Priority: P2)

The producer undoes across sessions, switches branches, merges a selection from another branch with conflict
choices, restores an older version as a new version, searches history, promotes a candidate and manages history
storage.

**Independent Test**: as US1; every Edit menu command used exists.

---

### User Story 4 - Alternatives (Priority: P2)

The producer compares alternatives: candidate promotion as a named alternative, side-by-side and A/B listening,
metrics, annotations, preference and ranking. Where a panel is not yet reachable from a studio menu, the guide says so
and points to the test that validates it.

**Independent Test**: no workflow claims a menu path that does not exist; panels without a menu are labelled.

---

### User Story 5 - Shortcuts (Priority: P3)

The producer finds and customizes keys: keyboard reference, shortcut editor, command palette, workspaces, panel areas.

### Edge Cases

- Locked notes, tracks or chords: edits refused, song unchanged.
- Stale preview after the song changed: preview removed, compare again.
- Merge conflicts: three-way choices; nothing applied until confirmed.
- Features without studio UI (named versions, version diff, several alternatives panels): stated plainly, not
  invented.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST cover the piano roll, arrangement, versions, alternatives and shortcuts.
- **FR-002**: Every workflow section MUST cite at least one registered automated test (traceability), checked by an
  executable check.
- **FR-003**: Every menu path MUST exist in the current command map; every key MUST appear in the keyboard map; a key
  named beside a command MUST equal its default key.
- **FR-004**: Behaviour without studio UI MUST be labelled as such ("not in a studio menu yet") with its test, never
  presented as a menu path.
- **FR-005**: Guarantees stated (one undo step, locks respected, nothing deleted) MUST come from the cited tests' specs.
- **FR-006**: The guide MUST link, not duplicate, the keyboard map for the full key tables.
- **FR-007**: Links MUST resolve; the quickstart MUST link to the professional guide.

### Non-goals

- Provider-backed AI composer sessions, privacy, architecture (MG-575..MG-577).
- New UI for features without one.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of workflow sections cite a registered test (0 TRACE defects).
- **SC-002**: 0 unknown menu paths, 0 undocumented keys, 0 unregistered tests, 0 broken links.
- **SC-003**: Every feature group (piano roll, arrangement, versions, alternatives, shortcuts) has at least one section.

## Assumptions

- Studio 2.0 default shell; Professional level enables the timeline above the roll and the velocity and expression
  lanes.
- A song workspace is needed for versions, branches, merge, restore, history search and promotion.
- The guide lives at docs/guides/professional.md.
