# MG-305 Usability heuristics: review of the current studio

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`python -I scripts/round3_research_check.py --feature MG-305` (CTest `research.round3_mg305`).

## Scope and non-goals

Scope: the main window (menus, actions, docks, status bar, close and recovery dialogs), the arrangement timeline and
piano roll, and the composer session and composer workbench docks, as implemented in `src/gui/` on main. Provider
configuration panels are considered only where they affect these journeys. A panel-by-panel inventory with real
screenshots belongs to MG-302; information architecture belongs to MG-309.

Non-goals: no code changes; no screenshots (none are claimed here); no usability test with participants (owner
decision); no claim that fixing these findings makes the studio usable for any particular person.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S313 | Nielsen, 10 Usability Heuristics for User Interface Design (NN/g) | official page | H1-H10 |
| S314 | Kaplan, 10 Usability Heuristics Applied to Complex Applications (NN/g, 2021) | official page | complex-application reading of H1-H10 |
| S315 | Kaplan, 8 Design Guidelines for Complex Applications (NN/g, 2020) | official page | C1-C8 |
| S316 | Nielsen, Severity Ratings for Usability Problems (NN/g) | official page | 0-4 scale, factors, reliability caveat |
| S317 | Moran and Gordon, How to Conduct a Heuristic Evaluation (NN/g, 2023) | official page | method and its limits |

Heuristic IDs: H1 visibility of system status; H2 match with the real world; H3 user control and freedom; H4
consistency and standards; H5 error prevention; H6 recognition rather than recall; H7 flexibility and efficiency;
H8 aesthetic and minimalist design; H9 recognize, diagnose and recover from errors; H10 help and documentation.
C1 learning by doing; C2 help adopt more efficient methods; C3 flexible pathways; C4 track actions and thought
processes; C5 coordinate tools and workspaces; C6 reduce clutter without reducing capability; C7 ease transitions
between primary and secondary information; C8 make important information salient.

## Method

One evaluator (this agent) inspected the source of the reviewed revision e637254 (src/gui unchanged at the commit
that adds this note) against H1-H10 (S313, read with S314) and C1-C8 (S315). Inspection mode: reading the Qt Widgets
code paths that build menus, docks, dialogs and editors and reasoning about their behaviour, including Qt default
behaviour where stated. No interactive session was run and no screenshot was taken. Every finding cites the file and
line that causes it and quotes identifiers that the checker verifies exist in those files. Reproduction steps are
derived from the code paths and are written so the owner can follow them in the running studio.

Severity follows the NN/g scale (S316): 1 cosmetic, 2 minor, 3 major, 4 catastrophe; frequency, impact and persistence
are stated per finding. NN/g recommends 3-5 independent evaluators (S317) and averaging about three raters (S316); with
one evaluator the ratings are less reliable and the owner may re-rate them. Contrast figures in F15 are computed from
the palette values in the code with the WCAG relative-luminance formula, assuming Qt blends the note colour with the
background in gamma-encoded sRGB; they are calculations, not measurements of a screen.

## Heuristic coverage

| ID | Heuristic | Findings | Assessment |
|---|---|---|---|
| H1 | Visibility of system status | F02, F03, F04, F13, F14, F15, F17 | Save state, edit refusals, active track and drag progress are weakly or not visible. |
| H2 | Match between system and real world | F12 | Provider settings live in a dock named after models; otherwise musical terms are used. |
| H3 | User control and freedom | F01, F06, F07, F09, F10 | Undo/redo exist, but recovery decline, closed docks and whole-song replacement limit control. |
| H4 | Consistency and standards | F06, F07, F12 | AI entry points differ in approval semantics; preferences saved but not reapplied. |
| H5 | Error prevention | F01, F10 | Destructive defaults without explanation (recovery decline, New). |
| H6 | Recognition rather than recall | F04, F09 | Active track and hidden docks must be remembered. |
| H7 | Flexibility and efficiency of use | F05 | Expert shortcuts exist for menus, but note creation/selection has no keyboard path. |
| H8 | Aesthetic and minimalist design | F08 | Fourteen docks compete in two tab groups. |
| H9 | Recognize, diagnose and recover from errors | F01, F02, F03, F16 | Some refusals are silent; engine messages are shown unchanged and transiently. |
| H10 | Help and documentation | F11 | Help menu offers only About. |
| C1 | Promote learning by doing | F01 | Safe trial is undermined when recovery can be discarded with one answer. |
| C2 | Help users adopt more efficient methods | F11 | No in-app shortcut reference or hints. |
| C3 | Provide flexible and fluid pathways | none | Wizard, docks and menus already offer several independent paths; no rigid linear flow found in scope. |
| C4 | Help users track actions and thought processes | F01 | Interrupted work depends on a journal that one dialog answer deletes; no visible history. |
| C5 | Coordinate transitions among tools and workspaces | F07 | Four AI surfaces with different apply rules. |
| C6 | Reduce clutter without reducing capability | F08 | Capabilities are all exposed at once instead of staged. |
| C7 | Ease transitions between primary and secondary information | F04 | Context tracks cannot be seen while editing one track. |
| C8 | Make important information visually salient | F08, F14, F15 | Lock state and low-velocity notes rely on weak colour differences. |

## Findings

| ID | Severity | Heuristics | Location | Evidence | Reproduction steps | Frequency, impact, persistence | Recommendation | Features |
|---|---|---|---|---|---|---|---|---|
| F01 | 3 | H3, H5, H9, C1, C4 | Startup recovery dialog titled Recover; MainWindow checkRecovery | `src/gui/mainwindow.cpp:196` `src/gui/mainwindow.cpp:367` `src/gui/mainwindow.cpp:370` `recoveryDecider_` `checkRecovery` `clearJournal` | 1. Edit a song and wait at least 60 s so the autosave timer writes the recovery journal. 2. End the process without closing (e.g. Task Manager). 3. Start the studio; the Recover question appears. 4. Answer No: the journal is cleared and the autosaved work cannot be recovered later. | Rare (after a crash) but high impact (loss of unsaved work); one-time per incident. | Never delete recovery data on decline; offer inspect, restore as new project or keep for later, and say what each choice does. | MG-346, MG-343 |
| F02 | 3 | H1, H9 | Main window title and autosave timer | `src/gui/mainwindow.cpp:185` `src/gui/mainwindow.cpp:190` `autosave` `dirty` `setWindowTitle` | 1. Edit any note. 2. The only save cue is an asterisk appended to the window title; no saved, saving or failed state is shown. 3. If autosave fails (e.g. journal folder not writable) the returned status is ignored by the timer lambda, so nothing is reported. | Frequent (every edit) and potentially high impact on failure; persistent. | Show a persistent saved/saving/failed indicator and make save failures sticky and actionable. | MG-342, MG-397, MG-350 |
| F03 | 3 | H1, H9 | Piano roll (objectName pianoRoll) edits | `src/gui/editors.cpp:89` `src/gui/editors.cpp:91` `src/gui/document.cpp:17` `applyEdit` `lastError_` | 1. In the Tracks dock tick Lock for a track and activate that track. 2. In the piano roll drag one of its notes or press Delete with it selected. 3. The engine refuses the edit; the note snaps back and no message explains why. | Frequent whenever locks are used; medium impact (confusion, repeated attempts); persistent. | Report refusals in place (status near the roll and an accessible alert) naming the lock or rule. | MG-421, MG-443, MG-537 |
| F04 | 3 | H1, H6, C7 | Piano roll painting and hit testing | `src/gui/editors.cpp:93` `src/gui/editors.cpp:101` `src/gui/editors.cpp:81` `paintEvent` `track_` | 1. Open a song with several tracks. 2. Activate one track in the Tracks dock. 3. The roll shows only that track's notes, with no track name, piano keys, pitch labels or bar numbers, so context and position must be remembered. | Constant; medium-high impact on orientation; persistent. | Layered roll with active track foreground, ghosted context tracks, track header, piano keys and bar ruler. | MG-411, MG-412, MG-416, MG-432 |
| F05 | 3 | H7 | Piano roll keyboard handling | `src/gui/editors.cpp:153` `src/gui/editors.cpp:154` `src/gui/editors.cpp:138` `keyPressEvent` `mouseDoubleClickEvent` `selected_` | 1. Tab to the piano roll so it has focus. 2. Press arrow keys: nothing happens because no note is selected and keys are passed on. 3. There is no key to select a note or create one; creation needs a double-click. | Constant for keyboard-only users; high impact (task impossible); persistent. | Keyboard note cursor, select next/previous note, insert at cursor, and an accessible note list equivalent. | MG-527, MG-530 |
| F06 | 3 | H3, H4 | View menu themes and layout persistence | `src/gui/mainwindow.cpp:322` `src/gui/mainwindow.cpp:331` `src/gui/mainwindow.cpp:690` `saveLayout` `restoreLayout` `closeEvent` | 1. Choose View > High contrast (or rearrange docks). 2. Close the studio; the layout and theme are written on close. 3. Start it again: the light theme and default layout return because nothing in src/gui calls the restore function. | Every launch for users who change theme; high impact for users needing contrast; persistent. | Restore saved layout, theme and reduced-motion preference at startup, with a reset option. | MG-404, MG-403 |
| F07 | 3 | H3, H4, C5 | Generate > Compose (actionCompose) versus Composer session and Composer workbench | `src/gui/mainwindow.cpp:236` `src/gui/mainwindow.cpp:395` `src/gui/composer_session.cpp:127` `src/gui/composer_workbench.cpp:123` `actionCompose` `setComposition` `sessionApprove` `wbApprove` | 1. Run Generate > Compose with model planning enabled. 2. When the job finishes the whole composition is replaced (undoable) without a proposal to review. 3. Run the Composer session or workbench: changes are staged and need Approve. | Frequent for AI users; medium-high impact (unexpected replacement, inconsistent mental model); persistent. | One approval pipeline for every AI entry point: results become candidates that the user previews and approves. | MG-447, MG-454, MG-482 |
| F08 | 2 | H8, C6, C8 | Dock layout in the main window | `src/gui/mainwindow.cpp:101` `src/gui/mainwindow.cpp:150` `src/gui/mainwindow.cpp:154` `tabifyDockWidget` `dockModels` `dockProviderStudio` | 1. Start the studio. 2. Count the right-hand tab group (Models, Library, MGL plan, Generators, Composer session, Provider studio, Composer workbench) and the bottom group (Quality, Variations, Jobs, Evaluation, Instrument preview). 3. Most capabilities are hidden behind tabs with equal weight. | Constant; medium impact on discoverability; persistent. | Task-oriented workspaces (Compose, Edit, Arrange, Analyze, History) with advanced panels behind progressive disclosure. | MG-393, MG-399 |
| F09 | 2 | H3, H6 | Closing docks; View menu | `src/gui/mainwindow.cpp:287` `src/gui/mainwindow.cpp:290` `actionInstrumentPreview` `actionComposerWorkbench` | 1. Close the Tracks dock with its title-bar close button. 2. Open the View menu: only Instrument preview and Composer workbench can be reopened there. 3. Other docks can be restored only through the framework's context menu on the menu or dock area, which is not advertised. | Occasional; medium impact (a panel seems lost); persistent until found. | List every panel in a View > Panels submenu and offer Reset layout. | MG-399 |
| F10 | 2 | H3, H5 | File > New (actionNew) | `src/gui/mainwindow.cpp:209` `actionNew` `detachPath` | 1. Open or edit a saved project. 2. Choose File > New: the song is replaced immediately with no unsaved-changes question. 3. Undo brings the notes back but the project path has been detached, so the next Save asks for a new file. | Occasional; medium impact; one-time per incident. | Ask before discarding unsaved work, or open the new song as a separate workspace or branch. | MG-342, MG-380 |
| F11 | 2 | H10, C2 | Help menu | `src/gui/mainwindow.cpp:295` `actionAbout` | 1. Open the Help menu. 2. Only About is available; there is no shortcut reference, guide link or context help. | Occasional; medium impact for new users; persistent. | Add a shortcut reference, a local guide entry and short in-context help. | MG-538, MG-573 |
| F12 | 2 | H2, H4 | Provider configuration split between docks | `src/gui/mainwindow.cpp:101` `src/gui/mainwindow.cpp:154` `dockModels` `dockProviderStudio` `providerSettings` | 1. Look for where to choose Claude or a local model: the provider choice is read from the Models dock. 2. A separate Provider studio dock also concerns providers. 3. The user must learn which of the two controls what. | Occasional; low-medium impact; persistent. | One provider settings surface with per-role routing, named in the user's terms. | MG-479, MG-483 |
| F13 | 2 | H1 | Piano roll drag feedback | `src/gui/editors.cpp:120` `mouseMoveEvent` | 1. Press on a note in the piano roll and drag. 2. The note does not follow the pointer; the result appears only on release. | Frequent; low-medium impact (imprecise placement); persistent. | Live drag preview with snapped position readout; commit once on release. | MG-421 |
| F14 | 2 | H1, C8 | Locked-note rendering | `src/gui/editors.cpp:104` `locked` `palette().mid()` | 1. Lock one note or a track. 2. In the roll the locked notes differ from editable notes only by colour (mid versus highlight); there is no icon, outline or pattern. | Frequent when locks are used; medium impact for low-vision and colour-blind users; persistent. | Add a noncolour cue (lock glyph, hatch or outline) and expose lock state to assistive technology. | MG-532 |
| F15 | 2 | H1, C8 | Dark theme note contrast | `src/gui/mainwindow.cpp:343` `src/gui/mainwindow.cpp:345` `src/gui/editors.cpp:105` `setAlpha` `Highlight` | 1. Choose View > Dark theme. 2. Notes are drawn in the highlight colour with opacity 80+velocity over the dark base. 3. By calculation a velocity-96 note is about 2.68:1 against the base and a velocity-1 note about 1.51:1, below the 3:1 target for graphics. | Constant in dark theme; medium impact; persistent. | Keep note fill contrast at or above 3:1 at every velocity and show velocity by a separate cue. | MG-410, MG-533 |
| F16 | 1 | H9 | Status bar error text | `src/gui/mainwindow.cpp:252` `src/gui/mainwindow.cpp:662` `select a bar range in the timeline first` `st.error().message` | 1. Choose Generate > Regenerate selection without a timeline bar range. 2. The status bar shows the guard text (here a helpful one: select a bar range in the timeline first), but refusals from the regeneration engine itself are passed through unchanged, and every message disappears with the next one. | Occasional; low impact; transient. | Map engine error codes to user-facing text with a next step, and keep a viewable message history. | MG-313 |
| F17 | 1 | H1 | Compose job progress | `src/gui/mainwindow.cpp:385` `src/gui/mainwindow.cpp:477` `progress->store(5)` `progress->store(40)` | 1. Start Generate > Compose with model planning. 2. The Jobs dock shows fixed stage values (5, 40, 100) as percentages that do not reflect remaining work. | Frequent for compose jobs; low impact; transient. | Show named task states (queued, running, waiting review) instead of synthetic percentages. | MG-400, MG-469 |

## Positive observations

- Undo and Redo use the platform standard shortcuts (`actionUndo`, `actionRedo` in `src/gui/mainwindow.cpp`) and document edits are single undo steps.
- The composer session explains cancellation clearly: staged changes remain pending until approved or rejected (`src/gui/composer_session.cpp`).
- The workbench applies an approval as one undo step and says so in its status (`src/gui/composer_workbench.cpp`).
- Widgets carry accessible names and the piano roll has an accessible description of its mouse and key gestures (`src/gui/editors.cpp`).
- Network use is opt-in with a consent step before any provider request (`src/gui/consentdialog.cpp`).

## Limitations

- One evaluator, source inspection only; NN/g recommends 3-5 evaluators, so problems are likely missed and severities
  are single-rater judgements (S316, S317).
- Reproduction steps are derived from code paths and were not executed in a running studio in this pass.
- Heuristic violations are probable issues, not proven difficulties (S317).
- Panels outside the stated scope (library, generators, evaluation, extensions) were not reviewed in depth.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Findings are inspection results tied to source
lines; contrast values are calculations from code constants. Confirmation belongs to automated task tests
(MG-552..MG-557) and an optional owner walkthrough (MG-569), reported separately.
