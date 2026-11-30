# Feature Specification: MG-305 Usability heuristics

**Feature Branch**: `305-mg-305-usability-heuristics`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-305 Usability heuristics: Review the existing Studio UI against Nielsen's 10 usability heuristics and the NN/g complex-application guidance. Prioritized severity-ranked findings with reproduction steps, each tied to objectNames/action texts and source lines verified in the repository."

## Clarifications

### Session 2026-11-30

Answered autonomously with documented, reversible defaults (Round 3 agent rule); no owner approval implied.

- Q: Which parts of the UI are in scope for the review? → A: The main window (menus, actions, docks, status bar, close/recovery dialogs) and the two central editors (timeline, piano roll) plus the composer session and workbench docks; provider configuration dialogs only where they affect the main journeys. Deeper panel-by-panel review is left to MG-302/MG-309.
- Q: How is a finding's evidence written so a checker can verify it? → A: One or more backticked `path:line` references plus backticked identifiers; each identifier must occur in at least one cited file.
- Q: How should severity be assigned with one evaluator? → A: NN/g 0-4 scale, findings use 1-4, with frequency/impact/persistence stated; the note discloses the single-rater limitation and invites owner re-rating.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Designer prioritizes Studio 2.0 fixes (Priority: P1)

A Round 3 designer or engineer (shell, piano roll, persistence, composer features) opens the heuristic review and
sees the current studio's usability problems ordered by severity, each with the heuristic it violates, where it
lives (menu action, dock or widget name and source location), how to reproduce it, and the Round 3 features that
should fix it.

**Why this priority**: Round 3 replaces the dock collection and the piano roll; the review prevents carrying known
problems forward and ranks what matters most.

**Independent Test**: Open the note; the findings table is sorted from severity 4 to 1, every finding has numbered
reproduction steps and owner features.

**Acceptance Scenarios**:

1. **Given** the note, **When** a reader takes the first finding, **Then** they can follow its reproduction steps
   using the named actions/docks and see the described behaviour (or read the cited source line that causes it).
2. **Given** any of the ten heuristics or eight complex-application guidelines, **When** the reader looks it up,
   **Then** the coverage table lists the findings for it or states that no violation was found in scope.

### User Story 2 - Reviewer verifies findings are grounded (Priority: P2)

A reviewer confirms each finding points at real code: the cited file exists, the cited line exists, and the
identifiers (objectNames, action names, functions) quoted in the finding appear in the cited files.

**Why this priority**: Another agent produces the MG-302 inventory in parallel; this review must stand on verified
source evidence, not on assumptions about the UI.

**Independent Test**: The checker fails when a cited path, line number or identifier does not exist.

**Acceptance Scenarios**:

1. **Given** a copy of the note with an invented action name, **When** the checker runs, **Then** it fails naming it.

### User Story 3 - No inspection is mistaken for user research (Priority: P3)

The note states it is a single-evaluator inspection of source code and offscreen behaviour, not a usability test,
and the checker rejects observed-user wording.

**Independent Test**: Seeded "users told us" wording fails the checker.

### Edge Cases

- A behaviour depends on platform defaults (e.g. dock context menus provided by the window framework): the finding
  states the default and adjusts severity rather than claiming the feature is absent.
- A finding spans several heuristics: list all; it counts toward each.
- A heuristic has no finding in scope: say so explicitly with a reason.
- Line numbers drift as the code changes: the checker validates line existence and identifiers at the current
  revision; the note records the revision reviewed.
- Positive observations (things already done well) are recorded separately and never as findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The note MUST assess all ten Nielsen heuristics (H1-H10) and all eight NN/g complex-application
  guidelines (C1-C8) in a coverage table.
- **FR-002**: Each finding MUST have an ID, severity 1-4 (NN/g scale), the heuristics violated, location (action
  text/objectName/dock/widget), evidence (repository path with line and quoted identifiers), numbered reproduction
  steps, frequency/impact/persistence notes, a recommendation and owner features (MG-302..MG-581).
- **FR-003**: Findings MUST be ordered by severity, highest first.
- **FR-009**: Scope MUST be the main window, its menus/actions/docks/status bar and close/recovery dialogs, the
  timeline and piano roll, and the composer session and workbench docks.
- **FR-004**: Evidence MUST be written as backticked `path:line` references plus backticked identifiers. Every cited path MUST exist, every cited line MUST be within the file, and every quoted identifier MUST
  occur in one of the finding's cited files.
- **FR-005**: The note MUST disclose scope, evaluator count (one agent), inspection mode (source reading plus
  reasoning about Qt behaviour, no interactive session) and the reviewed revision.
- **FR-006**: Sources S313-S317 MUST be registered with the Round 3 fields and cited.
- **FR-007**: The checker MUST reject observed-user wording and missing evidence-status marker (common rules).
- **FR-008**: Positive observations MUST be listed separately from findings.

### Non-functional Requirements

- **NFR-001**: Checker offline, under 10 seconds, no third-party packages.
- **NFR-002**: No screenshots claimed; if any figure is added it is labelled conceptual.

### Key Entities

- **Finding**: ID, severity, heuristics, location, evidence, steps, factors, recommendation, features.
- **Coverage row**: heuristic/guideline ID, name, findings, assessment.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10/10 heuristics and 8/8 complex-application guidelines assessed.
- **SC-002**: 100% of findings have verified evidence (path, line, identifiers) and at least two reproduction steps.
- **SC-003**: Findings sorted by severity; at least one finding of severity 3 or more if any exists, else stated.
- **SC-004**: Negative self-test detects each seeded defect (unknown identifier, missing file, out-of-range line,
  unsorted severity, missing heuristic, missing steps).

## Assumptions

- Single evaluator (agent) without a running interactive session; NN/g recommends 3-5 evaluators (S317), so the
  findings are probable issues; the owner may re-rate.
- The UI reviewed is the current main revision of src/gui; the MG-302 inventory may later cross-reference findings.
- No participant study (owner decision).
