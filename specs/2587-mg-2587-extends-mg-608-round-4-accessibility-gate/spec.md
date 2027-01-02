# Feature Specification: MG-2587 Round 4 accessibility additions (extends MG-608)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-608 (source R8-314; units P-E-0003, NA-0483, NA-0485, NA-0498, NA-0542, NA-0544, NA-0557). Seven acceptance items, of which AC-5, AC-6 and AC-7 repeat AC-2, AC-3 and AC-4 word for word (two source units each).

## What already exists on main

| Ask | State on main | Where |
|-----|---------------|-------|
| AC-1 offline fallback announced to assistive technology on the start screen | **Not met**: the start screen shows the reason in a visible text line only; nothing is announced | the start screen's announcement line |
| AC-2/AC-5 Return or Enter with no cell editor activates the current item | Met for macOS by MAC-RUN-011 (a small key filter on the item views, macOS builds only; Windows and Linux already do this); the MG-3525 test checks four lists (instrument browser, Panels tab tree, start screen recent songs, settings search results) | src/gui/mac_enter_activates.h; backlog.mg_3525.ac02_enter_in_lists |
| AC-3/AC-6 the accessibility scan takes a drop-down's name from its accessible name or its label | Met by MAC-TEST-023 (on Linux and macOS the scan reads the same name Windows gives) | src/gui/accessible_naming.cpp |
| AC-4/AC-7 the Cancel button measured 1.49:1 contrast (Linux run of 2026-12-07) | Checked: the rendered contrast audit requires at least 4.5:1 for OK, Cancel and Close in every theme | test_contrast_audit |

So the work is AC-1 (a product change) and tests under the ledger's names that prove AC-2, AC-3 and AC-4 for the views and cases the sources name.

## Clarifications

### Session 2026-12-22

- Q: Should this id be split? → A: No; about 3 h as one group (AC-1 about 1.5 h, the three test additions about 1.5 h). If AC-1 grows past 2 h, the lead may split AC-2..AC-7 into their own id.
- Q: From which object is the start-screen announcement raised? → A: While the start screen stays open (failed connection, hints), from its announcement line (the visible text), raised once. Compose offline closes the start screen and shows its text in the studio window's status bar, so that one is raised from the studio window's alert centre (polite), once.
- Q: Do the AC-2 and AC-3 checks run on Windows? → A: Yes, on every platform: they pass on Windows through the toolkit's own behaviour and on macOS and Linux through the existing fixes; macos-ci and linux-ci provide those platforms' runs.

### Session 2026-12-31

- Q: Which function raises the announcement? → A: The existing `announce` (MG-4866), which came after this spec, in place of the planned `announceTo`; the tasks' name `announceTo` means it.
- Q: Compose offline is chosen a second time with the same words: is it announced again? → A: Yes (default). The alert centre keeps quiet on a repeated text, so the start screen then raises it itself; choosing again is a new event.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The offline fallback is spoken on the start screen (Priority: P1)

A screen-reader user chooses AI on the start screen and the connection fails (or they choose Compose offline). The reason and how to use AI again are spoken, without moving focus away from the place the screen puts it.

**Why this priority**: The only unmet ask; a blind user otherwise hears nothing about why the studio went offline.

**Independent Test**: With an accessibility client active and a mock provider that fails to connect, the start screen raises one assertive announcement whose text equals the visible announcement line.

**Acceptance Scenarios**:

1. **Given** an accessibility client is active, **When** the connection fails on the start screen, **Then** one assertive announcement with the visible fallback text is raised, and focus goes to Compose offline as today.
2. **Given** Compose offline is chosen, **When** its announcement is shown, **Then** it is also announced (polite).
3. **Given** no accessibility client, **When** the fallback happens, **Then** only the visible line is shown, as today.
4. **Given** a build with the MG-608 behaviour as passed (no announcement), **When** the test runs, **Then** it fails.

### User Story 2 - Enter opens the current item in the five named views (Priority: P2)

A keyboard user presses Return or the number pad's Enter in the track panel, the agent findings table, the role task cards, the MGL diagnostics list or the AI activity tree, with no cell editor open. The current item opens (its activation runs), on every platform.

**Independent Test**: For each of the five views, Return and Enter each emit one activation of the current item; with a cell editor open, Return goes to the editor instead.

**Acceptance Scenarios**:

1. **Given** each of the five views with a current item and no editor open, **When** Return or Enter is pressed, **Then** the item's activation runs once.
2. **Given** an editor open in a cell, **When** Return is pressed, **Then** the editor commits and no activation runs.
3. **Given** a planted view that ignores Enter, **When** the same check runs, **Then** it fails.

### User Story 3 - The scan reads a drop-down's name the way a screen reader does (Priority: P3)

The accessibility scan names a drop-down by its accessible name, else its label, and reports one with neither as unnamed, on every platform.

**Acceptance Scenarios**:

1. **Given** a drop-down with an accessible name and a current text, **When** the scan runs, **Then** it reads the accessible name, not the current text.
2. **Given** a drop-down with only a label pointing at it (with an access-key mark), **When** the scan runs, **Then** it reads the label text without the mark.
3. **Given** a drop-down with neither, **When** the scan runs, **Then** it reports it as unnamed.

### User Story 4 - Dialog buttons stay readable (Priority: P3)

The OK, Cancel and Close buttons of a standard dialog have text contrast of at least 4.5:1 against their background in light, dark and high-contrast themes, on every platform CI runs.

**Acceptance Scenarios**:

1. **Given** the rendered contrast audit, **When** it measures the standard dialog buttons, **Then** Cancel is at least 4.5:1 in every theme.
2. **Given** a planted Cancel colour with 1.49:1, **When** the audit runs, **Then** it fails and names Cancel.

### Edge Cases

- The connection fails twice in a row with the same reason: both are announced (a new attempt is a new event).
- The start screen closes while an announcement is pending: nothing is announced after it closes.
- AC-5, AC-6 and AC-7 have no separate behaviour: they are the same checks as AC-2, AC-3 and AC-4 under their own names.
- AC-4 on Windows already passes; the Linux and macOS runs are CI's (the 1.49:1 finding came from a Linux run).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every start-screen announcement (a failed connection, before or after accepting the provider: assertive; Compose offline and the other start-screen hints such as the missing recent song: polite) MUST be raised to assistive technology with the same text as the visible line (for Compose offline: the status-bar text of the studio window, which is where it is shown), when a client is active, without moving focus.
- **FR-002**: Return and the number pad's Enter MUST run the current item's activation in the five named views (track panel, agent findings table, role task cards, MGL diagnostics list, AI activity tree) when no cell editor is open, on Windows, Linux and macOS; with an editor open they go to the editor.
- **FR-003**: The scan MUST read a drop-down's name from its accessible name, else its label (access-key mark removed), and report it unnamed when it has neither, on every platform.
- **FR-004**: Standard dialog buttons (OK, Cancel, Close) MUST measure at least 4.5:1 text contrast in light, dark and high-contrast themes.
- **FR-005**: Each acceptance item MUST have a test under its ledger name (backlog.r8_314.ac01..ac07); ac05, ac06 and ac07 run the same checks as ac02, ac03 and ac04.
- **FR-006**: Each test MUST fail on its planted fault.
- **FR-007**: No provider is contacted: the failing connection is a mock (planted loopback or scripted refusal); mocks never count as real models; no silent switch to another provider, and the existing consent rules are unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: 1 announcement per fallback event, text equal to the visible line; 0 without a client.
- **SC-002**: 5 of 5 views x 2 keys activate once; 0 activations with an editor open.
- **SC-003**: 3 of 3 drop-down cases read as stated.
- **SC-004**: Cancel at least 4.5:1 in 3 of 3 themes.
- **SC-005**: 7 ledger tests registered; each planted fault fails its test.

## Assumptions

- "Announce" uses the studio's existing accessible alert route (visible text plus an announcement while a client is active).
- The five views are the ones MAC-RUN-011 names (macos.md:2371). On Windows and Linux the toolkit already activates on Enter, so these tests pass there without the filter; the planted fault is a view that ignores Enter, as in MG-3525. The macOS proof comes from macos-ci.
- AC-4 is the smallest testable reading of "Cancel button contrast is 1.49:1": the finding is the defect; the requirement is the 4.5:1 floor the audit already enforces. No product change is expected; if Linux or macOS CI still measures below 4.5:1, that is a product fix under this id.
- No edit path, lock or song kind is involved. No metric registry rows and nothing the CHART reads.
- GUI parts, studio window slot. About 3 h; no split (Clarifications Q1).
