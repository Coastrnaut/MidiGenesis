# Feature Specification: MG-3030 No studio panel left undocked

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3030 (capability gui-studio | studio-screen, source RR03-0014): "no panel left with not docked yet placeholder"; a planted run where it does not must be rejected. Group R7-G116.

## Context

36 studio panel descriptions still say "Not docked yet". 34 of those panels are in fact reachable in the studio (the Panels tab, the composer tabs, the role views, the compare dock or the quick-start wizard), so the note is out of date. Two panels are reachable nowhere: the boundary cadence list (every section end with its cadence) and the punch join view (the in and out joins of a punch edit). A person can never see them, and nothing stops the next panel from being left the same way.

## Clarifications

### Session 2026-12-22

- Q: Which page holds Boundary cadences? → A: The Arrange page with the other lanes (the Harmony lane's home, "arrange/lanes", professional level), tabbed beside the Harmony lane; not Analyze.
- Q: Which page holds Punch joins? → A: The Edit page, tabbed beside the Section inspector (its home there), professional level.
- Q: What replaces the out-of-date "Not docked yet" notes? → A: One plain sentence naming where the panel is shown (for example "Shown in the composer tabs (Regions)."), from the place that builds it.
- Q: What counts as "built" for the check? → A: The class name used in a `new <Class>(` or `make_unique<Class>`/`make_shared<Class>` expression, or a local object of the class at the start of a statement (`Class name(` or `Class name{`, as src/gui/main.cpp builds the experiment monitor window), in a studio source file other than the panel's own file; test files do not count. (Implementation finding 2026-12-22: the experiment monitor panel is built only as a local object.)
- Q: Which files does the check read? → A: The studio sources in src/gui (headers for the phrase, .cpp files for construction); other folders are out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The two hidden panels can be reached (Priority: P1)

A person on the Arrange or Edit page opens "Boundary cadences" or "Punch joins" from the Panels tab, the View menu's panel list or the command palette, like any other panel, at the level that shows analysis panels.

**Why this priority**: a built panel that no one can open is lost work and a broken promise in its own description.

**Independent Test**: offscreen, in a studio window at the professional level, both panels are found by their dock names, can be shown by keyboard alone, and show their content for a fixture song; selecting a boundary moves the song position to its bar.

**Acceptance Scenarios**:

1. **Given** a song with three sections, **When** the person shows Boundary cadences, **Then** three boundaries are listed with their labels in words, and choosing one moves to its bar.
2. **Given** a selected range on one track, **When** the person shows Punch joins, **Then** it shows the in and out joins for that track and range; with no range selected it says "Select a range on one track to see its joins."
3. **Given** the simple level, **When** the person looks for either panel, **Then** each is hidden as other analysis panels are at that level, and the level change is the stated way to reach it.
4. **Given** either panel is empty (no sections, or no song), **When** shown, **Then** it gives its empty-state reason and next step like every other panel.

---

### User Story 2 - No panel says "Not docked yet", and a new one cannot (Priority: P1)

A check over the studio sources fails when any panel description says "Not docked yet", or when a studio panel is built nowhere in the studio window. It names the file and the panel.

**Why this priority**: it keeps the promise without a person re-reading 100 files.

**Independent Test**: the check passes on the tree after the change and fails on two planted inputs: a panel description that says "Not docked yet" and a panel that is never built.

**Acceptance Scenarios**:

1. **Given** the current tree after this change, **When** the check runs, **Then** it passes with 0 findings.
2. **Given** a planted header with "Not docked yet", **When** the check runs, **Then** it fails naming that file.
3. **Given** a planted panel class built nowhere, **When** the check runs, **Then** it fails naming the class and its file.

### Edge Cases

- A panel built only inside another panel (for example inside the compare dock or a composer tab) counts as reachable.
- A panel built only by a test does not count.
- Panels intentionally used only in a dialog or wizard (the quick-start wizard) count as reachable.
- A panel the owner later retires is removed with its file, not left listed as an exception; the check has no allow-list.
- The words "docked" in other senses (for example "it is docked in the window again") are not findings: the check matches the phrase "not docked yet" in a header's comment only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The boundary cadence panel MUST be reachable as the "Boundary cadences" panel on the Arrange page (tabbed beside the Harmony lane), at the professional level, by keyboard, the Panels tab and the command palette, like other analysis panels.
- **FR-002**: The punch join panel MUST be reachable as the "Punch joins" panel on the Edit page (tabbed beside the Section inspector), following the shared selection (the active track and the selected range), re-read when the selection or the song changes; with no range it states the reason.
- **FR-003**: Both panels MUST have an empty-state reason and next step and a help entry, like every panel (MG-599 rules; both use the existing no-notes kind, and Punch joins states the no-range case itself), and appear in the interface catalogue with their page, level and purpose.
- **FR-004**: No studio panel description MAY say "Not docked yet"; the 34 out-of-date notes MUST be replaced by one sentence naming where the panel is shown.
- **FR-005**: A repository check over src/gui MUST fail when a header comment says "not docked yet" (any case) or when a class named *Panel declared there is built (a `new <Class>(`, `make_unique<Class>`, `make_shared<Class>` or a local object `<Class> name(` / `<Class> name{` at the start of a statement) in no src/gui source other than its own file (test files do not count; a forward declaration such as `class XPanel;` is not a panel definition); it MUST name each finding; it has no allow-list.
- **FR-006**: Two planted inputs (a "Not docked yet" header and an unbuilt panel) MUST each make the check fail.
- **FR-007**: The panels stay read-only: showing them never edits the song; stored songs and saved layouts open unchanged (a saved layout without the new panels keeps them hidden until shown).
- **FR-008**: No menu mnemonic or shortcut changes beyond the new panel entries; the menu-letter checks pass and keyboard.md lists any new entry.

### Key Entities

- **Studio panel**: a studio widget class whose name ends in Panel, declared in the studio sources.

## Success Criteria *(mandatory)*

- **SC-001**: 0 studio panel headers say "Not docked yet" (from 36).
- **SC-002**: Both previously hidden panels open by keyboard on their pages (2 of 2) and show the fixture content.
- **SC-003**: The check passes on the tree and fails on both planted inputs (3 of 3 outcomes).
- **SC-004**: Saved layouts from before open unchanged (the existing layout tests pass unchanged).

## Assumptions

- "Panel" means a studio widget class named *Panel (the classes the description notes name); views not named Panel are out of scope of the check.
- Placement (Arrange beside the Harmony lane; Edit beside the Section inspector) follows where their data lives; a lead default, reversible.
- No metric registry rows and nothing the CHART reads change.
- Estimate about 3.5 h; proposed split: 3030a check and note clean-up (US2), 3030b dock the two panels (US1).
