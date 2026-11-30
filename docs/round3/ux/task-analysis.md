# MG-303 Task analysis: six core journeys on the current studio

**Method.** This is a hierarchical task analysis after S303
([research note](../research/mg-303-task-analysis.md)). The analyst walked through the real control
inventory from MG-302 ([inventory.md](inventory.md), [baseline review](baseline-review.md)) and
confirmed in the source code what each control does. **No participants took part and nothing was
timed.** Step counts describe the UI as built. They are not observed user behaviour. The check
`python -I scripts/task_analysis_check.py` (CTest `ux.task_analysis`) confirms that every step and
failure point names a real inventory id and that every count below matches the tables.

**User levels.** A *novice* knows music but has never used MidiGenesis. They find features through menus and
visible panels and use no shortcuts. An *experienced* user knows the panel layout and the shortcuts listed in
the inventory.

**Conventions.** Steps `N1..` (novice) and `E1..` (experienced) are counted. Failure points are `F1..`.
Diagram nodes use the same ids, and `C` nodes are context such as a crash or restart, which are not counted.
A *primary* step is a deliberate command, confirmation or choice. Typing text, looking and waiting are
counted steps but not primary ones. "Addressed by" names the Round 3 features expected to remove the
failure point.

## J1 First song

**Goal:** Go from an empty studio to a composed, heard and saved song.

**Preconditions:** Studio open with a new, empty song. Offline, so no provider is configured.

**Completable today:** yes

```mermaid
flowchart TD
    N1[Open the Generate menu]
    N2[Choose Compose]
    N3[Type a description of the music]
    N4[Apply prompt to fill the fields]
    N5[Review genre, tempo, duration]
    N6[Press OK]
    N7[Watch the job in the Jobs dock]
    N8[See the song in timeline and piano roll]
    N9[Transport menu, Play]
    N10[File menu, Save]
    N11[Name the file in the save dialog]
    E1[Ctrl+G]
    E2[Type a description]
    E3[Enter for OK]
    E4[Space to play]
    E5[Ctrl+S]
    E6[Name the file]
    F1{Plan with local LLM box uses Claude when Claude is selected}
    F2{Consent declined: no automatic offline path}
    F3{Job failure only visible in Jobs and status bar}
    F4{Plays with the oscillator unless a SoundFont is set up}
    F5{Save dialog cancelled: song stays unsaved}
    N1 --> N2 --> N3 --> N4 --> N5 --> N6 --> N7 --> N8 --> N9 --> N10 --> N11
    E1 --> E2 --> E3 --> E4 --> E5 --> E6
    N5 -.-> F1
    F1 -.-> F2
    N7 -.-> F3
    E3 -.-> F3
    N9 -.-> F4
    E4 -.-> F4
    N11 -.-> F5
    E6 -.-> F5
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | Open the Generate menu | `menu:Generate` | menu | no |
| N2 | Choose Compose... | `action:actionCompose` | menu | yes |
| N3 | Describe the music in the prompt box | `control:CompositionWizard/QPlainTextEdit:Describe the music, e.g. 'dark progressi` | typing | no |
| N4 | Press Apply prompt to see the fields it sets | `control:CompositionWizard/QPushButton:Apply prompt` | button | yes |
| N5 | Review genre, tempo and duration | `control:CompositionWizard/QComboBox:Genre` `control:CompositionWizard/QSpinBox:Tempo (BPM)` `control:CompositionWizard/QSpinBox:Duration (seconds)` | view | no |
| N6 | Press OK | `control:CompositionWizard/QPushButton:OK` | button | yes |
| N7 | Wait for the job to finish | `dock:dockJobs` `control:dockJobs/QTableWidget:Jobs` | view | no |
| N8 | Look at the result | `control:central/timeline` `control:central/pianoRoll` | view | no |
| N9 | Transport menu, Play/Pause | `menu:Transport` `action:actionPlay` | menu | yes |
| N10 | File menu, Save | `menu:File` `action:actionSave` | menu | yes |
| N11 | Choose a name and folder | `dialog:QFileDialog:Save project` | dialog | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Ctrl+G opens the wizard | `action:actionCompose` | shortcut | yes |
| E2 | Type the description | `control:CompositionWizard/QPlainTextEdit:Describe the music, e.g. 'dark progressi` | typing | no |
| E3 | Accept with OK | `control:CompositionWizard/QPushButton:OK` | button | yes |
| E4 | Space to listen | `action:actionPlay` | shortcut | yes |
| E5 | Ctrl+S to save | `action:actionSave` | shortcut | yes |
| E6 | Name the file | `dialog:QFileDialog:Save project` | dialog | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `control:CompositionWizard/planWithLocalLlm` | The box is labelled `Plan with local LLM`. When Claude is the selected provider in `dock:dockModels`, the plan is requested from Claude instead (MainWindow::composeWithProvider). | novice | The consent prompt `dialog:ConsentDialog` appears before any request is sent. Choose "Do not allow". | MG-461, MG-486 |
| F2 | `dialog:ConsentDialog` | Declining consent abandons the compose. The user is not offered the offline algorithmic plan. | both | Untick the box and compose again | MG-462, MG-313 |
| F3 | `dock:dockJobs` | Progress and errors appear only as a job row and in the status bar. Nothing shows the stage or offers a retry. | both | Read the Jobs table and repeat the compose | MG-400, MG-469 |
| F4 | `action:actionPlay` | Without an approved SoundFont, playback uses the built-in oscillator. Instrument setup sits in a background tab, `dock:instrumentPreviewDock`. | novice | View menu, Instrument preview | MG-514, MG-515 |
| F5 | `dialog:QFileDialog:Save project` | Cancelling the save dialog leaves the song unsaved. The only sign is the title asterisk, and the recovery journal is written every 60 seconds at most. | both | Save again | MG-342, MG-397 |

## J2 Edit

**Goal:** Change notes and chords of an existing song and hear the result.

**Preconditions:** A song with several tracks is open.

**Completable today:** yes

```mermaid
flowchart TD
    N1[Find the Tracks dock]
    N2[Select the track to edit]
    N3[Edit notes in the piano roll]
    N4[Edit chords in the Chords dock]
    N5[Transport menu, Play]
    N6[Edit menu, Undo a mistake]
    E1[Select track]
    E2[Edit notes]
    E3[Space to listen]
    E4[Ctrl+Z]
    F1{Only the active track is visible}
    F2{Undo history starts empty after opening a project}
    F3{A closed dock has no menu entry}
    N1 --> N2 --> N3 --> N4 --> N5 --> N6
    E1 --> E2 --> E3 --> E4
    N3 -.-> F1
    E2 -.-> F1
    E4 -.-> F2
    N1 -.-> F3
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | Find the track list on the left | `dock:dockTracks` | view | no |
| N2 | Select the track to edit | `control:dockTracks/trackPanel` | selection | yes |
| N3 | Add, move or delete notes | `control:central/pianoRoll` | selection | yes |
| N4 | Change chords | `control:dockChords/chordEditor` | selection | yes |
| N5 | Transport menu, Play/Pause | `menu:Transport` `action:actionPlay` | menu | yes |
| N6 | Edit menu, Undo | `menu:Edit` `action:actionUndo` | menu | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Select the track | `control:dockTracks/trackPanel` | selection | yes |
| E2 | Edit notes | `control:central/pianoRoll` | selection | yes |
| E3 | Space to audition | `action:actionPlay` | shortcut | yes |
| E4 | Ctrl+Z if needed | `action:actionUndo` | shortcut | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `control:central/pianoRoll` | The roll draws and edits only the active track, so the other parts cannot be seen while editing. | both | Switch tracks repeatedly in `control:dockTracks/trackPanel` | MG-409, MG-411, MG-412 |
| F2 | `action:actionUndo` | Undo history is reset when a project is loaded, so earlier edits cannot be undone after reopening. | experienced | Reopen an older saved copy | MG-379 |
| F3 | `dock:dockTracks` | A dock closed by mistake has no View menu entry (MG-302 gap G1). The saved layout is not restored at startup, so the dock returns only after a restart. | novice | Restart the studio | MG-399, MG-404 |

## J3 Revise

**Goal:** Ask for an alternative of part of the song, compare it, listen, adjust and accept or decline it.

**Preconditions:** A song is open. The novice route uses the composer workbench, which needs an MGL plan.

**Completable today:** yes

```mermaid
flowchart TD
    N1[View menu, Composer workbench]
    N2[Paste an MGL plan]
    N3[Load plan]
    N4[Switch to the Proposals tab]
    N5[Generate proposals]
    N6[Select a proposal]
    N7[Compare with the piece]
    N8[Audition the candidate]
    N9[Edit revision fields]
    N10[Apply revision]
    N11[Compare again]
    N12[Approve]
    E1[Raise the workbench tab]
    E2[Generate proposals]
    E3[Select a proposal]
    E4[Compare]
    E5[Audition candidate]
    E6[Approve]
    F1{No plan stored with a wizard song}
    F2{Two approval loops: session and workbench}
    F3{Edits after compare invalidate the preview}
    F4{Ctrl+R regenerates without a preview}
    F5{No reject in the workbench}
    N1 --> N2 --> N3 --> N4 --> N5 --> N6 --> N7 --> N8 --> N9 --> N10 --> N11 --> N12
    E1 --> E2 --> E3 --> E4 --> E5 --> E6
    N2 -.-> F1
    N12 -.-> F2
    E6 -.-> F3
    E1 -.-> F4
    E3 -.-> F5
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | View menu, Composer workbench | `menu:View` `action:actionComposerWorkbench` | menu | yes |
| N2 | Paste MGL plan text | `control:dockComposerWorkbench/wbPlanInput` | typing | no |
| N3 | Load plan | `control:dockComposerWorkbench/wbLoadPlan` | button | yes |
| N4 | Open the Proposals tab | `control:dockComposerWorkbench/wbTabs` | selection | yes |
| N5 | Generate proposals | `control:dockComposerWorkbench/wbGenerate` | button | yes |
| N6 | Select a proposal | `control:dockComposerWorkbench/wbProposals` | selection | yes |
| N7 | Compare with the current piece | `control:dockComposerWorkbench/wbCompare` | button | yes |
| N8 | Audition the candidate | `control:dockComposerWorkbench/wbAuditionCandidate` | button | yes |
| N9 | Edit the revision fields | `control:dockComposerWorkbench/wbReviseOp` `control:dockComposerWorkbench/wbReviseChords` | typing | no |
| N10 | Apply revision | `control:dockComposerWorkbench/wbRevise` | button | yes |
| N11 | Compare again | `control:dockComposerWorkbench/wbCompare` | button | yes |
| N12 | Approve | `control:dockComposerWorkbench/wbApprove` | button | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Raise the workbench tab in the right-hand stack | `dock:dockComposerWorkbench` | selection | yes |
| E2 | Generate proposals from the stored plan | `control:dockComposerWorkbench/wbGenerate` | button | yes |
| E3 | Select a proposal | `control:dockComposerWorkbench/wbProposals` | selection | yes |
| E4 | Compare | `control:dockComposerWorkbench/wbCompare` | button | yes |
| E5 | Audition the candidate | `control:dockComposerWorkbench/wbAuditionCandidate` | button | yes |
| E6 | Approve (one undo step) | `control:dockComposerWorkbench/wbApprove` | button | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `control:dockComposerWorkbench/wbLoadPlan` | A song made with the wizard has no stored plan (`No plan is stored with this piece`). A novice must write MGL before any proposal can be made. | novice | Write a plan in `dock:dockMgl` or use `action:actionRegenerate` | MG-448, MG-451, MG-464 |
| F2 | `control:dockComposerSession/sessionApprove` | The composer session and the workbench (`control:dockComposerWorkbench/wbApprove`) have separate proposal state and separate approve buttons. Nothing shows which one is the current revision. | both | Work in one panel at a time | MG-329, MG-330, MG-454 |
| F3 | `control:dockComposerWorkbench/wbCompare` | A comparison goes stale when the piece changes, and approval then needs a fresh compare. Approve sits on the second tab. | experienced | Compare again before approving | MG-455, MG-498 |
| F4 | `action:actionRegenerate` | Ctrl+R replaces the selection straight away, with no preview or A/B choice. | experienced | Ctrl+Z (`action:actionUndo`) | MG-457, MG-497 |
| F5 | `control:dockComposerWorkbench/wbProposals` | The workbench has no Reject. A declined proposal stays in the list and no decision is recorded; the only removal is per operation (`control:dockComposerWorkbench/wbRemoveOp`). | both | Leave it unapproved | MG-454, MG-509 |

## J4 Pause and resume

**Goal:** Pause an AI composer session and continue it later, including after closing the studio.

**Preconditions:** A composer session is running in `dock:dockComposerSession`.

**Completable today:** no

```mermaid
flowchart TD
    N1[Start session from brief]
    N2[Press Cancel to stop]
    N3[Review staged changes]
    N4[Approve or reject staged changes]
    N5[Start a new session to continue]
    E1[Cancel]
    E2[Start again from the MGL plan]
    C1[Close and reopen the studio]
    F1{No pause: Cancel ends the run}
    F2{Session state is not saved with the project}
    F3{Interrupted jobs are only marked, not resumable}
    N1 --> N2 --> N3 --> N4 --> N5
    E1 --> E2
    N2 -.-> F1
    E1 -.-> F1
    N5 --> C1
    C1 -.-> F2
    C1 -.-> F3
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | Start a session from the brief | `control:dockComposerSession/sessionStartBrief` | button | yes |
| N2 | Press Cancel (there is no pause) | `control:dockComposerSession/sessionCancel` | button | yes |
| N3 | Review the staged changes | `control:dockComposerSession/sessionProposals` | view | no |
| N4 | Approve or reject each staged change | `control:dockComposerSession/sessionApprove` `control:dockComposerSession/sessionReject` | button | yes |
| N5 | Start a new session to continue | `control:dockComposerSession/sessionStartBrief` | button | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Cancel the running session | `control:dockComposerSession/sessionCancel` | button | yes |
| E2 | Start again from the MGL plan | `control:dockComposerSession/sessionStartPlan` | button | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `control:dockComposerSession/sessionCancel` | There is no pause. Cancel stops further role runs and leaves staged changes pending. A new start runs the roles again from scratch. | both | Approve or reject the staged changes, then start again | MG-370, MG-371, MG-459 |
| F2 | `dock:dockComposerSession` | Session state (tasks, staged proposals, findings) lives only in the panel. The project saves the score only, so closing the studio loses it. | both | None. Run the session again. | MG-359, MG-363, MG-376 |
| F3 | `dock:dockJobs` | Jobs running at close are marked interrupted in the library index at the next start, but cannot be resumed. | experienced | Start the job again | MG-357, MG-372, MG-494 |

## J5 Recover

**Goal:** Get work back after the studio stopped unexpectedly.

**Preconditions:** The studio crashed with unsaved edits, and a recovery journal was written by the 60-second autosave.

**Completable today:** yes

```mermaid
flowchart TD
    C1[Studio stops unexpectedly]
    C2[User starts the studio again]
    N1[Answer Yes to Recover]
    N2[Check the restored song]
    N3[File menu, Save]
    N4[Name the file]
    E1[Yes to Recover]
    E2[Ctrl+S]
    E3[Name the file]
    F1{No permanently deletes the journal}
    F2{Up to 60 seconds of edits are lost}
    F3{The prompt does not say what will be restored}
    F4{No way to recover later from a menu}
    C1 --> C2 --> N1 --> N2 --> N3 --> N4
    C2 --> E1 --> E2 --> E3
    N1 -.-> F1
    E1 -.-> F1
    C1 -.-> F2
    N1 -.-> F3
    N1 -.-> F4
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | Answer Yes to "Restore the last autosaved state?" | `dialog:QMessageBox:Recover` | dialog | yes |
| N2 | Check the restored song | `control:central/timeline` `control:central/pianoRoll` | view | no |
| N3 | File menu, Save | `menu:File` `action:actionSave` | menu | yes |
| N4 | Choose a name and folder | `dialog:QFileDialog:Save project` | dialog | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Yes at the recovery prompt | `dialog:QMessageBox:Recover` | dialog | yes |
| E2 | Ctrl+S | `action:actionSave` | shortcut | yes |
| E3 | Name the file | `dialog:QFileDialog:Save project` | dialog | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `dialog:QMessageBox:Recover` | Answering No clears the journal at once, with no confirmation and no copy kept (MainWindow::checkRecovery). | both | None | MG-346, MG-313 |
| F2 | `dialog:QMessageBox:Recover` | The journal is written only every 60 seconds while dirty, so the most recent edits can be lost. AI session state is not journaled. | both | Redo the lost edits | MG-342, MG-343 |
| F3 | `dialog:QMessageBox:Recover` | The prompt text is fixed. It shows no time, title or size of the autosave, so the user cannot tell what will be restored. | novice | Restore, inspect, then decide | MG-346, MG-313 |
| F4 | `menu:File` | Recovery is offered only at startup. No menu command reopens the journal and there is no recovery browser. | both | None | MG-346, MG-349 |

## J6 Export

**Goal:** Produce MIDI files for a DAW.

**Preconditions:** A song is open. Saving it first is not required.

**Completable today:** yes

```mermaid
flowchart TD
    N1[Open the File menu]
    N2[Export production MIDI]
    N3[Choose an output folder]
    E1[Alt+F then M]
    E2[Choose the folder]
    F1{No export options in the GUI}
    F2{Two export commands, no plain single MIDI file}
    F3{Output name not shown or editable}
    N1 --> N2 --> N3
    E1 --> E2
    N2 -.-> F2
    E1 -.-> F1
    N3 -.-> F3
    E2 -.-> F3
```

### Novice plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| N1 | Open the File menu | `menu:File` | menu | no |
| N2 | Choose Export production MIDI... | `action:actionExportProductionMidi` | menu | yes |
| N3 | Choose the output folder | `dialog:QFileDialog:Export production MIDI into` | dialog | yes |

### Experienced plan

| Step | Action | References | Method | Primary |
|---|---|---|---|---|
| E1 | Alt+F, M (menu mnemonics) | `menu:File` `action:actionExportProductionMidi` | shortcut | yes |
| E2 | Choose the folder | `dialog:QFileDialog:Export production MIDI into` | dialog | yes |

### Failure points

| Id | Reference | Failure | Who | Current recovery | Addressed by |
|---|---|---|---|---|---|
| F1 | `action:actionExportProductionMidi` | The menu always uses the default options, so there is no choice of tracks, range or stem layout. | experienced | Use the command-line tool | MG-524 |
| F2 | `action:actionExportBundle` | Two export commands (bundle and production MIDI) with no explanation in the menu. There is no plain single-file MIDI export. | novice | Read the status tip | MG-524, MG-573 |
| F3 | `dialog:QFileDialog:Export production MIDI into` | The output name comes from the song title and cannot be seen or changed in the dialog. | both | Rename the song first | MG-524 |

## Summary

| Journey | Novice steps | Experienced steps | Novice primary | Experienced primary | Failure points |
|---|---|---|---|---|---|
| J1 | 11 | 6 | 6 | 5 | 5 |
| J2 | 6 | 4 | 5 | 4 | 3 |
| J3 | 12 | 6 | 10 | 6 | 5 |
| J4 | 5 | 2 | 4 | 2 | 3 |
| J5 | 4 | 3 | 3 | 3 | 4 |
| J6 | 3 | 2 | 2 | 2 | 3 |

## Round 3 targets

Targets come from AutoCreator section 7. They are measured on the experienced plan, restricted to the listed
steps where a target covers only part of a journey. "Not possible today" means the journey cannot be
completed in the current product.

| Target | Scope | Limit | Baseline | Verdict |
|---|---|---|---|---|
| First song in at most 3 primary actions after setup (compose only) | J1 E1 E2 E3 | 3 | 2 | met |
| Active track switch in at most 1 action | J2 E1 | 1 | 1 | met |
| Audition in at most 1 action | J2 E3 | 1 | 1 | met |
| Resume in at most 2 actions | J4 | 2 | 2 | not possible today |
| Restore in at most 3 actions | J5 | 3 | 3 | met |

Reject part of the "audition/reject" target: rejecting a staged change in the composer session takes 1 action (J4 N4, `control:dockComposerSession/sessionReject`), which meets the target. The composer workbench has no reject control (J3 F5), so the target is not met there. The checker cannot recompute this sentence; it is reviewed by hand.

Observations: the baseline already meets the compose-only and audition targets. The difficulty for a
novice is the step count (11 steps) and failure points F1 to F5, not the number of commands. Resuming an AI
session is not possible today. Restore needs exactly 3 actions, but F1 makes the recovery prompt a point of
irreversible loss.
