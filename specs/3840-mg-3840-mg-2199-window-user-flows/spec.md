# Feature Specification: Window user flows W7-43, 47, 54, 67 and 118 (and the W7-01 / W7-117 split)

**Feature Branch**: `feat/g-flows-splits` (spec folder `specs/3840-mg-3840-mg-2199-window-user-flows`)

**Created**: 2026-12-21

**Status**: Draft

**Ledger id**: MG-3840 (MG-2199 part 3; split by the lead under owner decision 322). Predecessor: MG-2199.

**Input**: User description: "The window rows W7-01, W7-43, W7-47, W7-54, W7-67, W7-117 and W7-118 of
tests/docs/user_flows/user-flows.tsv as offscreen GUI flow tests. W7-57 waits on MG-1672, W7-101 needs an album view,
and W7-29 stays open by policy. AC-1: each named row has an offscreen flow test that passes and catches one planted
fault; the user-flows table names the test."

## Scope finding (recorded before planning)

Two of the seven rows cannot be covered by an honest offscreen test without a product change or other hardware. They
are proposed as splits and stay `open` in the table with the reason:

- **W7-01** (first start through the real studio program): the start screen through the person's entry point is
  already driven in process (test_start_screen, test_first_song_task_path); what is missing is the real program. Its
  start screen records the person's choice in the platform settings store (the registry on Windows), and the program
  has no way to point that store at a test folder, so a test run would write the person's real settings. Needs a
  product change (a settings-isolated smoke start); proposed split.
- **W7-117** (visuals render through projectM): `midigenesis_visualhost render` needs an OpenGL 3.3 context; the
  offscreen platform has none (measured 2026-12-21: exit 5 "cannot create an OpenGL context" with the test stand-in
  library), and no projectM is installed or downloaded. Needs a desktop GL session and a user-installed libprojectM;
  owner-run, proposed split.

## Clarifications

### Session 2026-12-21

Autonomous run (lead brief): each question was resolved with the recommended default and recorded here.

- Q: What is a "planted fault" for a window flow? → A: A named change to the flow's starting state or one step that a
  correct product must answer differently (for example a locked track, a missing banner condition, a re-hidden panel).
  Each test runs its flow check once as shipped (must pass) and once planted (the check must report the failing step),
  inside the same CTest, so the planted run is part of every gate.
- Q: Which shell do the window tests use? → A: The classic shell for View > Panels (its 12 actions are the classic
  dock commands; the Studio 2.0 routes are covered by test_panels_tab), and the classic window for the Tools, Edit and
  Transport actions, which are the same QAction objects in both shells.
- Q: Is W7-118 run on every platform? → A: Windows only: it removes a DLL from the program's search path and the
  platform plugin from a copied program folder, which is the Windows loader path the troubleshooting guide describes.
- Q: Does W7-118 also close the failure-paths row S-19? → A: Yes; S-19 is the same path, so it becomes covered by the
  same test with its guide section.
- Q: What shows that "the window's song shows" an accepted candidate (W7-67)? → A: The window document's score,
  serialised, equals the score of main's new head, and its track has one more note than before the accept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - View > Panels opens each panel (W7-43, Priority: P1)

A person who closed a panel reopens it from View > Panels.

**Independent Test**: `gui.window_user_flows` function `viewPanelsOpenPanels`.

**Acceptance Scenarios**:

1. **Given** the window with each of the 12 panels of View > Panels hidden, **When** the person chooses each command,
   **Then** its panel is visible afterwards and nothing else in the song changes.
2. **Given** the planted fault (the panel is hidden again right after its command, as a broken command would leave it),
   **When** the flow check runs, **Then** it reports the panel that is not visible.

### User Story 2 - Register planner from the window (W7-47, Priority: P1)

A person opens Tools > Register planner on a crowded song, reviews it, applies it, and undoes it.

**Acceptance Scenarios**:

1. **Given** a song with a bass, a pad and keys in the same middle notes, **When** the person chooses Tools >
   Register planner, **Then** the planner opens over the window listing the three tracks, and opening changes nothing.
2. **When** the person applies the proposal, **Then** the song changes as one undo step and the register collisions
   are those shown as "after"; **When** the person chooses Edit > Undo, **Then** the song is as before.
3. **Given** the planted fault (every track locked, so nothing can move), **When** the flow check runs, **Then** it
   reports that the proposal could not be applied.

### User Story 3 - Preview falls back when FluidSynth or the SoundFont is missing (W7-54, Priority: P1)

**Acceptance Scenarios**:

1. **Given** the settings name a FluidSynth library and a SoundFont that do not exist and the source is FluidSynth,
   **When** the person chooses Transport > Play/Pause, **Then** the song plays with the original oscillator synth, the
   status bar names it, and the instrument preview shows a visible fallback banner naming why FluidSynth cannot be used.
2. **Given** the planted fault (no FluidSynth configured, the automatic source, so no fallback is announced), **When**
   the flow check runs, **Then** it reports that no fallback banner was shown.

### User Story 4 - Candidate decisions from the window (W7-67, Priority: P1)

**Acceptance Scenarios**:

1. **Given** a song workspace open in the window with one stored assistant candidate, **When** the person chooses
   Edit > Candidate decisions, previews a part of it and accepts it, **Then** main gets one new version with the
   candidate's change, and the window's song equals main's new head with one more note than before.
2. **Given** the planted fault (the person changes the previewed bars after the preview, so the preview is stale),
   **When** the flow check runs, **Then** it reports that the accept was refused.

### User Story 5 - The studio does not start: a DLL or the platform plugin is missing (W7-118 / S-19, Priority: P2)

**Acceptance Scenarios**:

1. **Given** the studio program started without the Qt folder on its DLL search path, **When** it starts, **Then** it
   ends with a non-zero exit within 30 seconds and shows no dialog.
2. **Given** a copy of the studio program whose platform plugin folder is empty, **When** it starts, **Then** its error
   output names the missing platform plugin and within 30 seconds it ends with a non-zero exit or stops at its
   fatal-error message box (a Windows GUI program's abort message), which the test then closes.
3. **Given** the troubleshooting guide, **Then** its section "Studio does not start: missing DLLs or platform plugin"
   names both messages.
4. **Given** the planted fault (the complete program, nothing missing), **When** the same check runs, **Then** it
   reports that the studio started, so the check tells a failed start from a good one.

### Edge Cases

- A dialog opened by a command is modal: the test answers it from a queued step and fails, not hangs, when it never appears.
- A child program that hangs is stopped after its bound; only that process is stopped.
- A panel that the Studio 2.0 shell would redirect is out of scope here (classic shell, see Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One offscreen Qt Widgets test, `gui.window_user_flows`, MUST hold the flows of W7-43, W7-47, W7-54 and
  W7-67, each as a flow check run unplanted (pass) and planted (named failure) in the same test function.
- **FR-002**: W7-43 MUST trigger the 12 View > Panels actions (`actionShowTracks`, `actionShowChords`,
  `actionShowQuality`, `actionShowVariations`, `actionShowModels`, `actionShowEvaluation`, `actionShowMgl`,
  `actionShowGenerators`, `actionShowComposerSession`, `actionShowProviderStudio`, `actionShowJobs`,
  `actionShowLibrary`) on hidden docks and require each dock visible and the song unchanged.
- **FR-003**: W7-47 MUST open the planner through `actionRegisterPlanner`, require 3 table rows and an unchanged song on
  opening, apply the proposal (one undo step, collisions equal to the shown after value) and undo it through
  `actionUndo` back to the song before.
- **FR-004**: W7-54 MUST start the window with settings naming a missing FluidSynth library and a missing SoundFont and
  the FluidSynth source, trigger `actionPlay`, and require the status bar to name the original oscillator synth, the
  fallback banner visible and the transport playing.
- **FR-005**: W7-67 MUST open a song workspace, store one assistant candidate, trigger `actionCandidateDecisions`,
  preview a safe part and accept it, and require one new main version whose notes include the candidate's note and the
  window's song equal to main.
- **FR-006**: W7-118 MUST be a Windows-only CTest, `gui.studio_missing_runtime`, that starts the real studio program
  (1) with the Qt folder removed from its search path, (2) from a copied folder with an empty platform plugin folder,
  and (3) complete, with QT_FORCE_STDERR_LOGGING so Qt writes to stderr; case 1 must end non-zero within 30 s, case 2
  must name the platform plugin and end non-zero or stop at its fatal-error message box within 30 s, case 3 must end 0; and the guide section must name both messages.
- **FR-007**: The rows W7-43, W7-47, W7-54, W7-67 and W7-118 of `tests/docs/user_flows/user-flows.tsv` MUST become
  covered and name their test; W7-01 and W7-117 MUST stay open with the reasons of the scope finding; S-19 of
  `tests/docs/failure_paths/failure-paths.tsv` MUST become covered by `gui.studio_missing_runtime`.
- **FR-008**: The tests MUST run offscreen with a timeout, contact no provider and open no network connection, and
  stop only processes they started.

### Key Entities

- **Flow check**: a function returning an empty text when the flow holds, or the first failing step.
- **Plant**: a named change used once per flow to show the check fails.

## Success Criteria *(mandatory)*

- **SC-001**: 5 of the 7 named rows are covered by registered tests; each test's planted run is caught (5 of 5).
- **SC-002**: The 2 remaining rows stay open with a stated reason and a proposed split.
- **SC-003**: docs.user_flows and docs.failure_paths pass with the new rows.
- **SC-004**: 0 provider calls and 0 network connections during the tests; no dialog left on screen.

## Assumptions

- The window is built with temporary settings, journal, library and extension paths, `audioDevice=false` and
  `autosaveMs=0`, as the other window tests do.
- `mg_headless.h` (used by the test runners) sets the Windows error mode, which a child program inherits, so a missing
  DLL ends the child with a loader error instead of a dialog.
- The test programs are new files in tests/gui; no other agent's test is changed. The window tests use temporary
  folders only (never the person's settings store) and need no RUN_SERIAL. The W7-118 test starts the real program only
  with `--smoke-test`, as studio.startup does (it may read the platform settings store and never prompts); in two of
  its three cases the program ends before any settings are read. It keeps RESOURCE_LOCK qt-offscreen like
  studio.startup_workspace, so it never runs beside another real-program start.
