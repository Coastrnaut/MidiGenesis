# Studio 2.0 wireframes (MG-311)

**Conceptual wireframe — not built UI.** These drawings show the planned layout of the five workspaces, first run
and recovery at 1280x720 and 1920x1080. They are not screenshots, not evidence of usability and not a claim that
anything shown exists today. All shapes are original; no third-party artwork, templates or screenshots are used.

Source of truth: the hand-written layout specifications in [wireframes/screens.json](wireframes/screens.json).
`python -I scripts/ux_wireframes.py render` draws them; `python -I scripts/ux_wireframes.py check` (CTest
`ux.wireframes`) validates size, the conceptual label, header elements, callout/annotation matching, capability
references against [capability-map.md](capability-map.md), required keywords, minimum 12 px text, neutral greys and
that every SVG equals a fresh render (no hand-edited drift). Labels follow the MG-310 glossary.

## Responsive rules

| Region | 1920x1080 | 1280x720 |
|---|---|---|
| Header (song and version, revision, save state, draft or accepted, task status, transport, tempo/key/meter) | always visible | always visible |
| Workspace tabs (Ctrl+1..Ctrl+5), command search (Ctrl+K), level switch (Ctrl+Shift+L) | always visible | always visible |
| Left (tracks) | 240 px | 200 px |
| Right (inspector, review) | 400 px, all panels stacked | 320 px; panels marked collapsible become tabs at the top |
| Bottom (alternatives, session, sound) | 220 px, panels side by side | 36 px tab strip; a tab opens the panel |
| Annotation legend | overlay, bottom right | overlay, bottom right |

## Visual conventions

- Draft or accepted: filled square = Accepted, dashed square = Draft, always with the word.
- Save state: check mark plus the word Saved; other states are words (Saving, Not saved, Save failed).
- Active track notes solid; other tracks ghosted with dashed outlines (shape, not colour).
- Warning banner: thick border and a triangle outline plus text; never colour alone.
- Numbered black circles are callouts; the legend explains action, result and the capability (MG-309 object name
  or `new:` for Studio 2.0 elements that do not exist yet).

## Screens and annotations

<!-- wireframes:begin -->

| Screen | 1280x720 | 1920x1080 | Callouts |
|---|---|---|---|
| Compose workspace | [compose-1280x720.svg](wireframes/compose-1280x720.svg) | [compose-1920x1080.svg](wireframes/compose-1920x1080.svg) | 8 |
| Edit workspace | [edit-1280x720.svg](wireframes/edit-1280x720.svg) | [edit-1920x1080.svg](wireframes/edit-1920x1080.svg) | 7 |
| Arrange workspace | [arrange-1280x720.svg](wireframes/arrange-1280x720.svg) | [arrange-1920x1080.svg](wireframes/arrange-1920x1080.svg) | 6 |
| Analyze workspace | [analyze-1280x720.svg](wireframes/analyze-1280x720.svg) | [analyze-1920x1080.svg](wireframes/analyze-1920x1080.svg) | 6 |
| History workspace | [history-1280x720.svg](wireframes/history-1280x720.svg) | [history-1920x1080.svg](wireframes/history-1920x1080.svg) | 6 |
| First run | [first-run-1280x720.svg](wireframes/first-run-1280x720.svg) | [first-run-1920x1080.svg](wireframes/first-run-1920x1080.svg) | 5 |
| Recovery | [recovery-1280x720.svg](wireframes/recovery-1280x720.svg) | [recovery-1920x1080.svg](wireframes/recovery-1920x1080.svg) | 6 |

### Compose workspace

Describe the song, preview the plan, follow real task states and review proposals.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Type a brief and choose settings (Ctrl+G opens Create song) | Nothing runs until Start; offline is the default provider | `compositionWizard` |
| 2 | Press Start session | Tasks are saved before any request; the header shows real task counts | `sessionStartBrief` |
| 3 | Select a proposal | Its tracks and bars are listed; nothing changes in the song yet | `wbProposals` |
| 4 | Accept, reject, revise or listen A/B | Accept makes one new revision (one undo step); locks are respected | `wbApprove` |
| 5 | Watch the save state | Saving, then Saved only after the change is on disk | `new:save-state` |
| 6 | Space plays, period stops | Same transport in every workspace | `actionPlay` |
| 7 | Open task status | Task list with queued, running, waiting for review, failed, interrupted, uncertain | `dockJobs` |
| 8 | Switch workspace with Ctrl+1..Ctrl+5 | Same song, selection and transport position | `new:workspace-tabs` |

### Edit workspace

Edit notes on the active track with other tracks ghosted; chords and controller lanes for experienced users.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Click a track or press Up/Down | It becomes the active track; edits apply only to it | `dockTracks` |
| 2 | Lock a track | Locked tracks show a lock icon and text; no edit, task or proposal can change them | `trackPanel` |
| 3 | Drag to move or resize notes | One gesture is one undo step; saved after the gesture ends | `pianoRoll` |
| 4 | Draw velocity or controller values | Shown only in the Professional level | `new:controller-lanes` |
| 5 | Watch Not saved during a drag | Changes to Saving and Saved after commit | `actionSave` |
| 6 | Space plays from the playhead | Playback follows the active track view | `actionPlay` |
| 7 | Ctrl+Shift+L switches level | AI-first hides lanes and inspector; nothing is removed | `new:level-switch` |

### Arrange workspace

Shape sections on the timeline above the roll; choose instruments and preview sound.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Drag section edges or press Ctrl+D to duplicate a section | One undo step; locked tracks stay unchanged | `timeline` |
| 2 | Edit tempo, key or meter of the section | Header tempo, key and meter follow the playhead | `new:section-inspector` |
| 3 | Choose a General MIDI program and preview | Preview never changes the song until Apply | `instrumentPreviewDock` |
| 4 | Set the optional SoundFont backend | Needs a recorded approval; nothing is downloaded | `soundFontApprove` |
| 5 | Check the save state | Saved appears only after commit | `actionSave` |
| 6 | Loop the selected section | Loop region shown on the timeline | `actionPlay` |

### Analyze workspace

Symbolic quality metrics and findings linked to bars; evaluation plots for experienced users.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Read metric values and targets | Explained estimates, reported separately from listening | `dockQuality` |
| 2 | Click a finding or press Enter | Edit workspace opens at the bar with the note selected | `new:findings-link` |
| 3 | Open plots and export JSON or CSV | Available in the Professional level or from the View menu | `dockEvaluation` |
| 4 | Browse musical tools and the 20 role profiles | Read-only reference | `wbRoles` |
| 5 | Check the save state | Analysis never changes the song | `actionSave` |
| 6 | Play from a finding with Ctrl+Space | Playback starts at the finding's bar | `actionPlay` |

### History workspace

Undo steps, versions, branches and the song library; restore always creates a new revision.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Select a revision or version | Read-only preview; the current song is unchanged | `new:revision-graph` |
| 2 | Restore as new revision | History is never rewritten; undo returns to the previous revision | `new:restore` |
| 3 | Ctrl+Z and Ctrl+Y step through undo | Same undo stack in every workspace | `actionUndo` |
| 4 | Open another song | The current song is saved first or you are asked | `libraryOpen` |
| 5 | Check the save state | Restoring shows Saving, then Saved | `actionSave` |
| 6 | Listen to a selected revision | Plays the preview, not the current song | `actionPlay` |

### First run

Choose a level and start a song offline; provider setup is optional and sends nothing until consent.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Choose AI-first or Professional | Changeable any time with Ctrl+Shift+L; no feature is removed | `new:level-switch` |
| 2 | Create song | Works offline with no provider configured | `actionNew` |
| 3 | Open a song or import a .mgproj file | The original file is never overwritten | `actionOpen` |
| 4 | Set up a provider (optional) | Consent is asked before the first request; offline stays the default | `dockProviderStudio` |
| 5 | See the save state from the start | Always visible, also on first run | `new:save-state` |

### Recovery

After a crash: last saved revision, interrupted and uncertain tasks, safe choices; nothing is sent automatically.

| # | Action | Result | Capability |
|---|---|---|---|
| 1 | Read what is safe and what is not saved | Nothing is sent automatically on reopen | `dialog:recovery` |
| 2 | Inspect each unfinished task | Interrupted tasks can resume; uncertain tasks need your choice | `new:recovery-browser` |
| 3 | Choose retry or discard for the uncertain task | Retry asks for consent again and may cost again; discard keeps everything else | `new:uncertain-choice` |
| 4 | Restore as new song or export | Creates a new revision or a new song folder; the original is never overwritten; no destructive default | `new:restore` |
| 5 | Open an earlier saved revision | Read-only preview | `new:revision-graph` |
| 6 | Check the save state after recovery | Saved refers to revision 41 | `actionSave` |

<!-- wireframes:end -->

## Limits

- Conceptual only. Implementation features build and test the real UI; usability is not claimed.
- Cross-check against the MG-303 task flows when merged (concurrent divergence).
